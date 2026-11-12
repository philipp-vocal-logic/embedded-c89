# Host tests, static analysis and RP2040/RP2350/ESP32-C6 cross builds for the C89 scaffold.
CC := gcc
COV_CC := clang
LLVM_PROFDATA := llvm-profdata
LLVM_COV := llvm-cov
CROSS_CC := arm-none-eabi-gcc
RISCV_CC := riscv64-unknown-elf-gcc
BUILD := build
COV_DIR := $(BUILD)/cov
PYTHON := uv run python

WARN := -std=c89 -pedantic-errors -Wall -Wextra -Werror -Wconversion -Wsign-conversion \
        -Wshadow -Wstrict-prototypes -Wmissing-prototypes -Wcast-qual -Wundef \
        -Wdouble-promotion -Wswitch-default -Wswitch-enum -Wpointer-arith -Wwrite-strings
CFLAGS := $(WARN) -Iinclude -MMD -MP -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all
COV_FLAGS := $(WARN) -Iinclude -MMD -MP -g -O0 -fprofile-instr-generate -fcoverage-mapping -fcoverage-mcdc
EMBED_FLAGS := $(WARN) -Iinclude -g -Os -ffreestanding -ffunction-sections -fdata-sections -Wstack-usage=256
RP2040_FLAGS := $(EMBED_FLAGS) -mcpu=cortex-m0plus -mthumb
RP2350_FLAGS := $(EMBED_FLAGS) -mcpu=cortex-m33 -mthumb
ESP32C6_FLAGS := $(EMBED_FLAGS) -march=rv32imac_zicsr -mabi=ilp32 -mno-relax
CROSS_LDFLAGS := -nostdlib -Wl,--gc-sections -lgcc
ESP32C6_LDFLAGS := $(CROSS_LDFLAGS) -Wl,--no-warn-rwx-segments

PORT_COMMON_DIR := src/port/common
RP2XXX_DIR := src/port/rp2xxx
RP2040_DIR := src/port/rp2040
RP2350_DIR := src/port/rp2350
ESP32C6_DIR := src/port/esp32c6
RP2XXX_INC := -I$(PORT_COMMON_DIR) -I$(RP2XXX_DIR)

SUPPORT_SRC := $(sort $(wildcard src/support/*.c))
CONTROL_SRC := $(sort $(wildcard src/control/*.c))
SERVICE_SRC := $(sort $(wildcard src/service/*.c))
LOGIC_SRC := src/hal/hal_signal.c src/hal/hal_tick.c src/scheduler/scheduler.c \
             src/app/app_heartbeat.c src/app/app_button.c src/wiring/wiring.c \
             $(SUPPORT_SRC) $(CONTROL_SRC) $(SERVICE_SRC)
CORE_SRC := $(LOGIC_SRC) src/gen/wiring_gen.c
HOST_SRC := $(CORE_SRC) src/port/host/fake_port.c
COV_SRC := $(LOGIC_SRC) src/port/host/fake_port.c
TARGET_BASE_SRC := $(LOGIC_SRC) src/main.c $(PORT_COMMON_DIR)/port_runtime.c
RP2XXX_BASE_SRC := $(TARGET_BASE_SRC) $(RP2XXX_DIR)/rp2xxx_port.c $(RP2XXX_DIR)/cortex_m_startup.c
RP2040_BASE_SRC := $(RP2XXX_BASE_SRC) $(RP2040_DIR)/rp2040_tick.c
RP2040_GEN := $(BUILD)/rp2040/src/gen/wiring_gen.c
BOOT2_SRC := $(RP2040_DIR)/rp2040_boot2.c
RP2040_SRC := $(RP2040_BASE_SRC) $(RP2040_GEN) $(BOOT2_SRC)
RP2350_BASE_SRC := $(RP2XXX_BASE_SRC) $(RP2350_DIR)/rp2350_tick.c
RP2350_GEN := $(BUILD)/rp2350/src/gen/wiring_gen.c
RP2350_BLOCK_SRC := $(RP2350_DIR)/rp2350_image_block.c
RP2350_SRC := $(RP2350_BASE_SRC) $(RP2350_GEN) $(RP2350_BLOCK_SRC)
ESP32C6_BASE_SRC := $(TARGET_BASE_SRC) $(ESP32C6_DIR)/esp32c6_port.c $(ESP32C6_DIR)/startup.c
ESP32C6_GEN := $(BUILD)/esp32c6/src/gen/wiring_gen.c
ESP32C6_SRC := $(ESP32C6_BASE_SRC) $(ESP32C6_GEN)

IMAGES := $(BUILD)/rp2040/flash/firmware.elf $(BUILD)/rp2040/sram/firmware.elf \
          $(BUILD)/rp2350/flash/firmware.elf $(BUILD)/rp2350/sram/firmware.elf \
          $(BUILD)/esp32c6/sram/firmware.elf

HOST_OBJ := $(patsubst %.c,$(BUILD)/obj/%.o,$(HOST_SRC))
COV_OBJ := $(patsubst %.c,$(COV_DIR)/obj/%.o,$(HOST_SRC))
TEST_SRC := $(sort $(wildcard tests/test_*.c))
TESTS := $(patsubst tests/%.c,$(BUILD)/tests/%,$(TEST_SRC))
COV_TESTS := $(patsubst tests/%.c,$(COV_DIR)/tests/%,$(TEST_SRC))
DEPS := $(HOST_OBJ:.o=.d) $(COV_OBJ:.o=.d) $(TESTS:=.d) $(COV_TESTS:=.d)

.PHONY: all check gen gen-check test coverage test-all lint cross clean \
        hw-check hw-load hw-smoke hw-trace hw-rpc

all: check

check: gen-check lint test coverage cross

gen:
	$(PYTHON) tools/wiregen.py

gen-check:
	$(PYTHON) tools/wiregen.py --check

$(BUILD)/obj/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/tests/test_%: tests/test_%.c $(HOST_OBJ)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -Itests -o $@ $< $(HOST_OBJ)

test: $(TESTS)
	@for t in $(TESTS); do ./$$t || exit 1; done

$(COV_DIR)/obj/%.o: %.c
	@mkdir -p $(@D)
	$(COV_CC) $(COV_FLAGS) -c -o $@ $<

$(COV_DIR)/tests/test_%: tests/test_%.c $(COV_OBJ)
	@mkdir -p $(@D)
	$(COV_CC) $(COV_FLAGS) -Itests -o $@ $< $(COV_OBJ)

coverage: $(COV_TESTS)
	@rm -f $(COV_DIR)/tests/*.profraw $(COV_DIR)/merged.profdata
	@for t in $(COV_TESTS); do LLVM_PROFILE_FILE="$$t.profraw" ./$$t || exit 1; done
	@$(LLVM_PROFDATA) merge -sparse $(COV_DIR)/tests/*.profraw -o $(COV_DIR)/merged.profdata
	@$(LLVM_COV) report --show-branch-summary --show-mcdc-summary \
		-instr-profile=$(COV_DIR)/merged.profdata \
		$(firstword $(COV_TESTS)) $(patsubst %,-object %,$(wordlist 2,$(words $(COV_TESTS)),$(COV_TESTS))) \
		-- $(abspath $(COV_SRC)) | tee $(COV_DIR)/report.txt
	@awk '/^TOTAL/ { if ($$3 != 0 || $$6 != 0 || $$9 != 0 || $$12 != 0 || $$15 != 0) exit 1 }' $(COV_DIR)/report.txt

CPPCHECK_BASE := cppcheck --quiet --error-exitcode=1 --std=c89 \
                 --enable=warning,style,performance,portability \
                 --suppressions-list=.cppcheck-suppressions
CPPCHECK := $(CPPCHECK_BASE) --addon=misra

# Host and target ports define the same HAL symbols, so they are analysed separately.
# C tests plus generator tests: the red-test stage expects this to fail.
test-all: test
	uv run pytest -q

lint: $(RP2040_GEN) $(RP2350_GEN) $(ESP32C6_GEN)
	$(CPPCHECK) -Iinclude $(HOST_SRC)
	$(CPPCHECK) -I$(BUILD)/rp2040/include -Iinclude $(RP2XXX_INC) -I$(RP2040_DIR) $(RP2040_SRC)
	$(CPPCHECK) -I$(BUILD)/rp2350/include -Iinclude $(RP2XXX_INC) -I$(RP2350_DIR) $(RP2350_SRC)
	$(CPPCHECK) -I$(BUILD)/esp32c6/include -Iinclude -I$(PORT_COMMON_DIR) -I$(ESP32C6_DIR) $(ESP32C6_SRC)
	$(CPPCHECK_BASE) -Iinclude -Itests $(TEST_SRC)
	clang-tidy --quiet $(HOST_SRC) -- -std=c89 -Iinclude
	clang-tidy --quiet $(RP2040_SRC) -- -std=c89 -target armv6m-none-eabi -I$(BUILD)/rp2040/include -Iinclude $(RP2XXX_INC) -I$(RP2040_DIR)
	clang-tidy --quiet $(RP2350_SRC) -- -std=c89 -target armv8m.main-none-eabi -I$(BUILD)/rp2350/include -Iinclude $(RP2XXX_INC) -I$(RP2350_DIR)
	clang-tidy --quiet $(ESP32C6_SRC) -- -std=c89 -target riscv32-unknown-elf -march=rv32imac_zicsr -mabi=ilp32 -I$(BUILD)/esp32c6/include -Iinclude -I$(PORT_COMMON_DIR) -I$(ESP32C6_DIR)
	clang-tidy --quiet $(TEST_SRC) -- -std=c89 -Iinclude -Itests

cross: $(IMAGES)

HEADERS := $(wildcard include/*/*.h) $(wildcard src/port/*/*.h)

# Lab hardware targets consuming embedded-control's OpenOCD configs and board discovery cache.
# Override per call, e.g. make hw-smoke HW_FAMILY=rp2350 HW_MEMORY=flash HW_VARIANT=esp32c6_fh4.
HW_CONTROL ?= ../embedded-control
HW_FAMILY ?= rp2040
BOARD_rp2040 ?= board/rp2040.toml
BOARD_rp2350 ?= board/rp2350.toml
BOARD_esp32c6 ?= board/esp32c6.toml
HW_BOARD ?= $(BOARD_$(HW_FAMILY))
BOARD_$(HW_FAMILY) := $(HW_BOARD)
HW_CACHE ?=
HW_VARIANT ?=
HW_HOST_OVERRIDE := $(if $(filter command line environment override,$(origin HW_HOST)),$(HW_HOST))
HW_SERIAL_OVERRIDE := $(if $(filter command line environment override,$(origin HW_SERIAL)),$(HW_SERIAL))
resolve_hw = $(shell $(PYTHON) -c 'import pathlib, sys, tomllib; \
b_path, c_file, c_dir, fam, var_ov, host_ov, ser_ov, key = sys.argv[1:9]; \
board = tomllib.loads(pathlib.Path(b_path).read_text())["board"] if pathlib.Path(b_path).is_file() else {}; \
want_fam = board.get("family", fam); \
want_var = var_ov or ("" if ser_ov else board.get("variant", "")); \
paths = [pathlib.Path(c_file)] if c_file else (sorted(pathlib.Path(c_dir).glob("*.toml")) if pathlib.Path(c_dir).is_dir() else []); \
rows = [tomllib.loads(p.read_text()).get("board", {}) for p in paths if p.is_file()]; \
hits = [r for r in rows if r.get("family") == want_fam and (not want_var or r.get("variant") == want_var) and (not host_ov or r.get("host") == host_ov) and (not ser_ov or r.get("probe_serial") == ser_ov)]; \
hits.sort(key=lambda r: r.get("measured_at", ""), reverse=True); \
fallback = {"host": host_ov, "probe_serial": ser_ov}; \
print(hits[0].get(key, "") if hits else fallback.get(key, ""))' \
"$(HW_BOARD)" "$(HW_CACHE)" "$(HW_CONTROL)/boards" "$(HW_FAMILY)" "$(HW_VARIANT)" "$(HW_HOST_OVERRIDE)" "$(HW_SERIAL_OVERRIDE)" "$(1)")
HW_HOST = $(or $(HW_HOST_OVERRIDE),$(call resolve_hw,host))
HW_SERIAL = $(or $(HW_SERIAL_OVERRIDE),$(call resolve_hw,probe_serial))
HW_MEMORY ?= sram
HW_SECONDS ?= 5
HW_SERVICE ?= switch-mode
HW_ARGS ?= 0
HW_IMAGE := $(BUILD)/$(HW_FAMILY)/$(HW_MEMORY)/firmware.elf
NM_rp2040 := arm-none-eabi-nm
NM_rp2350 := arm-none-eabi-nm
NM_esp32c6 := riscv64-unknown-elf-nm
NM ?= $(NM_$(HW_FAMILY))
sym_addr = $(shell addr=$$($(NM) "$(HW_IMAGE)" | awk '$$3 == "$(1)" {print $$1}'); test -n "$$addr" && echo "0x$$addr" || { echo "missing symbol $(1) in $(HW_IMAGE)" >&2; exit 1; })

FLOCK = flock -w 10 '/tmp/probe-$(HW_SERIAL).lock'
NO_PORTS = -c 'gdb_port disabled; tcl_port disabled; telnet_port disabled'
RP_ADAPTER = $(NO_PORTS) -c 'adapter serial $(HW_SERIAL)' -f interface/cmsis-dap.cfg -c 'transport select swd' -c 'set USE_CORE 0'
OPENOCD_rp2040 = $(FLOCK) openocd $(RP_ADAPTER) -c 'adapter speed 5000' -f target/rp2040.cfg
OPENOCD_rp2350 = $(FLOCK) openocd-rpi $(RP_ADAPTER) -f target/rp2350.cfg -c 'adapter speed 5000'
OPENOCD_esp32c6 = $(FLOCK) openocd-esp32 $(NO_PORTS) -c 'adapter serial $(HW_SERIAL)' -f board/esp32c6-builtin.cfg -c '$$(cat "$(HW_CONTROL)/openocd/esp32c6-quirks.cfg")'
HW_OPENOCD = $(OPENOCD_$(HW_FAMILY))

SRAM_BOOT_rp2040 = -c '$$(cat "$(HW_CONTROL)/openocd/cortex-m-sram.cfg")' -c 'init; sram_boot_cortex_m image.elf 0x20000000 0x4005b000; shutdown'
SRAM_BOOT_rp2350 = -c '$$(cat "$(HW_CONTROL)/openocd/cortex-m-sram.cfg")' -c 'init; sram_boot_cortex_m image.elf 0x20000000 0x400db000; shutdown'
SRAM_BOOT_esp32c6 = -c 'init; sram_boot_esp32c6 image.elf 0x40800000; shutdown'
LOAD_CMD_flash = -c 'program image.elf verify reset exit'
LOAD_CMD_sram = $(SRAM_BOOT_$(HW_FAMILY))

$(RP2040_GEN): tools/wiregen.py $(BOARD_rp2040)
	$(PYTHON) tools/wiregen.py --board "$(BOARD_rp2040)" --root $(BUILD)/rp2040

$(RP2350_GEN): tools/wiregen.py $(BOARD_rp2350)
	$(PYTHON) tools/wiregen.py --board "$(BOARD_rp2350)" --root $(BUILD)/rp2350

$(ESP32C6_GEN): tools/wiregen.py $(BOARD_esp32c6)
	$(PYTHON) tools/wiregen.py --board "$(BOARD_esp32c6)" --root $(BUILD)/esp32c6

$(BUILD)/rp2040/flash/firmware.elf: $(RP2040_BASE_SRC) $(RP2040_GEN) $(BOOT2_SRC) $(HEADERS) $(RP2040_DIR)/rp2040.ld
	@mkdir -p $(@D)
	$(CROSS_CC) -I$(BUILD)/rp2040/include $(RP2XXX_INC) -I$(RP2040_DIR) $(RP2040_FLAGS) -o $@ $(RP2040_BASE_SRC) $(RP2040_GEN) $(BOOT2_SRC) -T $(RP2040_DIR)/rp2040.ld $(CROSS_LDFLAGS)

$(BUILD)/rp2040/sram/firmware.elf: $(RP2040_BASE_SRC) $(RP2040_GEN) $(HEADERS) $(RP2040_DIR)/rp2040_sram.ld
	@mkdir -p $(@D)
	$(CROSS_CC) -I$(BUILD)/rp2040/include $(RP2XXX_INC) -I$(RP2040_DIR) $(RP2040_FLAGS) -o $@ $(RP2040_BASE_SRC) $(RP2040_GEN) -T $(RP2040_DIR)/rp2040_sram.ld $(CROSS_LDFLAGS)

$(BUILD)/rp2350/flash/firmware.elf: $(RP2350_BASE_SRC) $(RP2350_GEN) $(RP2350_BLOCK_SRC) $(HEADERS) $(RP2350_DIR)/rp2350.ld
	@mkdir -p $(@D)
	$(CROSS_CC) -I$(BUILD)/rp2350/include $(RP2XXX_INC) -I$(RP2350_DIR) $(RP2350_FLAGS) -o $@ $(RP2350_BASE_SRC) $(RP2350_GEN) $(RP2350_BLOCK_SRC) -T $(RP2350_DIR)/rp2350.ld $(CROSS_LDFLAGS)

$(BUILD)/rp2350/sram/firmware.elf: $(RP2350_BASE_SRC) $(RP2350_GEN) $(HEADERS) $(RP2350_DIR)/rp2350_sram.ld
	@mkdir -p $(@D)
	$(CROSS_CC) -I$(BUILD)/rp2350/include $(RP2XXX_INC) -I$(RP2350_DIR) $(RP2350_FLAGS) -o $@ $(RP2350_BASE_SRC) $(RP2350_GEN) -T $(RP2350_DIR)/rp2350_sram.ld $(CROSS_LDFLAGS)

$(BUILD)/esp32c6/sram/firmware.elf: $(ESP32C6_BASE_SRC) $(ESP32C6_GEN) $(HEADERS) $(ESP32C6_DIR)/esp32c6_sram.ld
	@mkdir -p $(@D)
	$(RISCV_CC) -I$(BUILD)/esp32c6/include -I$(PORT_COMMON_DIR) -I$(ESP32C6_DIR) $(ESP32C6_FLAGS) -o $@ $(ESP32C6_BASE_SRC) $(ESP32C6_GEN) -T $(ESP32C6_DIR)/esp32c6_sram.ld $(ESP32C6_LDFLAGS)

hw-check: cross
	$(PYTHON) tools/wiregen.py --board "$(HW_BOARD)" --root $(BUILD)/$(HW_FAMILY) --check
	uv run pytest -q tests/test_firmware_image.py

hw-load: cross
	@HOST="$(HW_HOST)"; SERIAL="$(HW_SERIAL)"; \
	test -n "$$HOST" && test -n "$$SERIAL" || { echo "missing cached board for $(HW_FAMILY); check $(HW_CONTROL)/boards" >&2; exit 1; }; \
	ssh "$$HOST" "d=\$$(mktemp -d) && trap 'rm -rf \"\$$d\"' EXIT && cd \"\$$d\" && cat > image.elf && $(HW_OPENOCD) $(LOAD_CMD_$(HW_MEMORY))" < $(HW_IMAGE)

hw-smoke: hw-load
	@ADDR=$(call sym_addr,tick_ms); test -n "$$ADDR"; \
	ssh "$(HW_HOST)" "$(HW_OPENOCD) -c init -c halt -c 'echo TICK0=[expr {[read_memory '$$ADDR' 32 1]}]' -c resume -c 'sleep $$(($(HW_SECONDS) * 1000))' -c halt -c 'echo TICK1=[expr {[read_memory '$$ADDR' 32 1]}]' -c resume -c shutdown" 2>&1 \
		| LC_ALL=C awk -F= '/^TICK0=/{t0=$$2} /^TICK1=/{t1=$$2} END{dt=(t1-t0)/($(HW_SECONDS)*1000.0); printf "rate=%.3fx (t0=%d, t1=%d)\n", dt, t0, t1; if (dt < 0.9 || dt > 1.1) exit 1}'

hw-trace: cross
	@HOST="$(HW_HOST)"; SERIAL="$(HW_SERIAL)"; \
	test -n "$$HOST" && test -n "$$SERIAL" || { echo "missing cached board for $(HW_FAMILY); check $(HW_CONTROL)/boards" >&2; exit 1; }; \
	ADDR=$(call sym_addr,trace_ringbuffer); test -n "$$ADDR"; \
	ssh "$$HOST" "$(HW_OPENOCD) -c init -c halt -c 'mdw '$$ADDR' 363' -c resume -c shutdown" 2>&1 \
		| $(PYTHON) tools/dlt_codec.py trace-sram --base "$$ADDR"

hw-rpc: cross
	@HOST="$(HW_HOST)"; SERIAL="$(HW_SERIAL)"; \
	test -n "$$HOST" && test -n "$$SERIAL" || { echo "missing cached board for $(HW_FAMILY); check $(HW_CONTROL)/boards" >&2; exit 1; }; \
	RPC_ADDR=$(call sym_addr,rpc_ringbuffer); TRC_ADDR=$(call sym_addr,trace_ringbuffer); \
	test -n "$$RPC_ADDR" && test -n "$$TRC_ADDR"; \
	SNAP=$$(ssh "$$HOST" "$(HW_OPENOCD) -c init -c halt -c 'mdw '$$RPC_ADDR' 11' -c 'mdw '$$TRC_ADDR' 2' -c shutdown" 2>&1); \
	PREV=$$(printf '%s\n' "$$SNAP" | PYTHONPATH=tools $(PYTHON) -c 'import dlt_codec, sys; print(dlt_codec.read_mdw_words(sys.stdin.read(), int(sys.argv[1], 0), 1)[0])' "$$TRC_ADDR"); \
	MWW=$$(printf '%s\n' "$$SNAP" | $(PYTHON) tools/dlt_codec.py plan-rpc --base "$$RPC_ADDR" --service "$(HW_SERVICE)" --args $(HW_ARGS)); \
	test -n "$$PREV" && test -n "$$MWW"; \
	ssh "$$HOST" "$(HW_OPENOCD) -c init -c halt -c '$$MWW' -c resume -c 'sleep 50' -c halt -c 'mdw '$$TRC_ADDR' 363' -c resume -c shutdown" 2>&1 \
		| $(PYTHON) tools/dlt_codec.py check-rpc --base "$$TRC_ADDR" --service "$(HW_SERVICE)" --after-writes "$$PREV"

clean:
	rm -rf $(BUILD)

-include $(DEPS)
