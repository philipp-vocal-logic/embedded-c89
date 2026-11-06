# Host tests, static analysis and RP2040/RP2350/ESP32-C6 cross builds for the C89 scaffold.
CC := gcc
COV_CC := clang
LLVM_PROFDATA := $(shell command -v llvm-profdata-18 || command -v llvm-profdata)
LLVM_COV := $(shell command -v llvm-cov-18 || command -v llvm-cov)
CROSS_CC := arm-none-eabi-gcc
RISCV_CC := $(shell command -v riscv32-esp-elf-gcc || find $(HOME)/.espressif/tools/riscv32-esp-elf -name riscv32-esp-elf-gcc 2>/dev/null | head -n 1)
BUILD := build
COV_DIR := $(BUILD)/cov
PYTHON := uv run python

WARN := -std=c89 -pedantic-errors -Wall -Wextra -Werror -Wconversion -Wsign-conversion \
        -Wshadow -Wstrict-prototypes -Wmissing-prototypes -Wcast-qual -Wundef \
        -Wdouble-promotion -Wswitch-default -Wswitch-enum -Wpointer-arith -Wwrite-strings
CFLAGS := $(WARN) -Iinclude -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all
COV_FLAGS := $(WARN) -Iinclude -g -O0 -fprofile-instr-generate -fcoverage-mapping -fcoverage-mcdc
EMBED_FLAGS := $(WARN) -Iinclude -g -Os -ffreestanding -ffunction-sections -fdata-sections -Wstack-usage=256
RP2040_FLAGS := $(EMBED_FLAGS) -mcpu=cortex-m0plus -mthumb
RP2350_FLAGS := $(EMBED_FLAGS) -mcpu=cortex-m33 -mthumb
ESP32C6_FLAGS := $(EMBED_FLAGS) -march=rv32imac_zicsr -mabi=ilp32 -mno-relax
CROSS_LDFLAGS := -nostdlib -Wl,--gc-sections -lgcc
ESP32C6_LDFLAGS := $(CROSS_LDFLAGS) -Wl,--no-warn-rwx-segments

RP2040_DIR := src/port/rp2040
RP2350_DIR := src/port/rp2350
ESP32C6_DIR := src/port/esp32c6

SUPPORT_SRC := $(sort $(wildcard src/support/*.c))
CONTROL_SRC := $(sort $(wildcard src/control/*.c))
SERVICE_SRC := $(sort $(wildcard src/service/*.c))
LOGIC_SRC := src/hal/hal_signal.c src/scheduler/scheduler.c src/app/app_heartbeat.c \
             src/app/app_button.c src/wiring/wiring.c \
             $(SUPPORT_SRC) $(CONTROL_SRC) $(SERVICE_SRC)
CORE_SRC := $(LOGIC_SRC) src/gen/wiring_gen.c
HOST_SRC := $(CORE_SRC) src/port/host/fake_port.c
COV_SRC := $(LOGIC_SRC) src/port/host/fake_port.c
RP2040_BASE_SRC := $(LOGIC_SRC) src/main.c $(RP2040_DIR)/rp2040_port.c $(RP2040_DIR)/startup.c
RP2040_SRC := $(RP2040_BASE_SRC) src/gen/wiring_gen.c
RP2040_GEN := $(BUILD)/rp2040/src/gen/wiring_gen.c
BOOT2_SRC := $(wildcard $(RP2040_DIR)/rp2040_boot2.c)
RP2350_PORT_SRC := $(sort $(wildcard $(RP2350_DIR)/*.c))
RP2350_BASE_SRC := $(LOGIC_SRC) src/main.c $(RP2350_DIR)/rp2350_port.c $(RP2350_DIR)/startup.c
RP2350_GEN := $(BUILD)/rp2350/src/gen/wiring_gen.c
RP2350_BLOCK_SRC := $(wildcard $(RP2350_DIR)/rp2350_image_block.c)
RP2350_SRC := $(RP2350_BASE_SRC) $(RP2350_GEN) $(RP2350_BLOCK_SRC)
ESP32C6_PORT_SRC := $(sort $(wildcard $(ESP32C6_DIR)/*.c))
ESP32C6_BASE_SRC := $(LOGIC_SRC) src/main.c $(ESP32C6_DIR)/esp32c6_port.c $(ESP32C6_DIR)/startup.c
ESP32C6_GEN := $(BUILD)/esp32c6/src/gen/wiring_gen.c
ESP32C6_SRC := $(ESP32C6_BASE_SRC) $(ESP32C6_GEN)

IMAGES := $(BUILD)/rp2040/flash/firmware.elf $(BUILD)/rp2040/sram/firmware.elf \
          $(if $(RP2350_PORT_SRC),$(BUILD)/rp2350/flash/firmware.elf $(BUILD)/rp2350/sram/firmware.elf) \
          $(if $(ESP32C6_PORT_SRC),$(BUILD)/esp32c6/sram/firmware.elf)

HOST_OBJ := $(patsubst %.c,$(BUILD)/obj/%.o,$(HOST_SRC))
COV_OBJ := $(patsubst %.c,$(COV_DIR)/obj/%.o,$(HOST_SRC))
TEST_SRC := $(sort $(wildcard tests/test_*.c))
TESTS := $(patsubst tests/%.c,$(BUILD)/%,$(TEST_SRC))
COV_TESTS := $(patsubst tests/%.c,$(COV_DIR)/%,$(TEST_SRC))

.PHONY: all check gen gen-check test coverage test-all lint cross clean \
        hw-check hw-load hw-smoke hw-trace hw-rpc \
        $(RP2040_GEN) $(RP2350_GEN) $(ESP32C6_GEN)

all: check

check: gen-check lint test coverage cross

gen:
	$(PYTHON) tools/wiregen.py

gen-check:
	$(PYTHON) tools/wiregen.py --check

$(BUILD)/obj/%.o: %.c $(wildcard include/*/*.h)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/test_%: tests/test_%.c $(HOST_OBJ) tests/min_test.h $(wildcard include/*/*.h)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -Itests -o $@ $< $(HOST_OBJ)

test: $(TESTS)
	@for t in $(TESTS); do ./$$t || exit 1; done

$(COV_DIR)/obj/%.o: %.c $(wildcard include/*/*.h)
	@mkdir -p $(@D)
	$(COV_CC) $(COV_FLAGS) -c -o $@ $<

$(COV_DIR)/test_%: tests/test_%.c $(COV_OBJ) tests/min_test.h $(wildcard include/*/*.h)
	@mkdir -p $(COV_DIR)
	$(COV_CC) $(COV_FLAGS) -Itests -o $@ $< $(COV_OBJ)

coverage: $(COV_TESTS)
	@rm -f $(COV_DIR)/*.profraw $(COV_DIR)/merged.profdata
	@for t in $(COV_TESTS); do LLVM_PROFILE_FILE="$$t.profraw" ./$$t || exit 1; done
	@$(LLVM_PROFDATA) merge -sparse $(COV_DIR)/*.profraw -o $(COV_DIR)/merged.profdata
	@$(LLVM_COV) report --show-branch-summary --show-mcdc-summary \
		-instr-profile=$(COV_DIR)/merged.profdata \
		$(firstword $(COV_TESTS)) $(patsubst %,-object %,$(wordlist 2,$(words $(COV_TESTS)),$(COV_TESTS))) \
		-- $(abspath $(COV_SRC)) | tee $(COV_DIR)/report.txt
	@awk '/^TOTAL/ { if ($$3 != 0 || $$6 != 0 || $$9 != 0 || $$12 != 0 || $$15 != 0) exit 1 }' $(COV_DIR)/report.txt

CPPCHECK_BASE := cppcheck --quiet --error-exitcode=1 --std=c89 \
                 --enable=warning,style,performance,portability \
                 --suppressions-list=.cppcheck-suppressions -Iinclude
CPPCHECK := $(CPPCHECK_BASE) --addon=misra

# Host and target ports define the same HAL symbols, so they are analysed separately.
# C tests plus generator tests: the red-test stage expects this to fail.
test-all: test
	uv run pytest -q

lint: $(RP2350_GEN) $(ESP32C6_GEN)
	$(CPPCHECK) $(HOST_SRC)
	$(CPPCHECK) -I$(RP2040_DIR) $(RP2040_SRC) $(BOOT2_SRC)
	$(if $(RP2350_PORT_SRC),$(CPPCHECK) -I$(BUILD)/rp2350/include -I$(RP2350_DIR) $(RP2350_SRC))
	$(if $(ESP32C6_PORT_SRC),$(CPPCHECK) -I$(BUILD)/esp32c6/include -I$(ESP32C6_DIR) $(ESP32C6_SRC))
	$(CPPCHECK_BASE) -Itests $(TEST_SRC)
	clang-tidy --quiet $(HOST_SRC) -- -std=c89 -Iinclude
	clang-tidy --quiet $(RP2040_SRC) $(BOOT2_SRC) -- -std=c89 -target armv6m-none-eabi -Iinclude -I$(RP2040_DIR)
	$(if $(RP2350_PORT_SRC),clang-tidy --quiet $(RP2350_SRC) -- -std=c89 -target armv8m.main-none-eabi -Iinclude -I$(BUILD)/rp2350/include -I$(RP2350_DIR))
	$(if $(ESP32C6_PORT_SRC),clang-tidy --quiet $(ESP32C6_SRC) -- -std=c89 -target riscv32-unknown-elf -march=rv32imac -mabi=ilp32 -Iinclude -I$(BUILD)/esp32c6/include -I$(ESP32C6_DIR))
	clang-tidy --quiet $(TEST_SRC) -- -std=c89 -Iinclude -Itests

cross: $(IMAGES)

HEADERS := $(wildcard include/*/*.h) $(wildcard src/port/*/*.h)

# Lab hardware targets using bundled OpenOCD/nm directly and tools/dlt_codec.py.
# Override per call, e.g. make hw-smoke HW_FAMILY=rp2350 HW_MEMORY=flash HW_BOARD=<board file>.
HW_FAMILY ?= rp2040
BOARD_rp2040 ?= board/rp2040.toml
BOARD_rp2350 ?= board/rp2350.toml
BOARD_esp32c6 ?= board/esp32c6.toml
HOST_rp2040 ?= lab-host-01
HOST_rp2350 ?= lab-host-01
HOST_esp32c6 ?= lab-host-02
HW_BOARD ?= $(BOARD_$(HW_FAMILY))
BOARD_$(HW_FAMILY) := $(HW_BOARD)
board_field = $(shell sed -n 's/^$(1) *= *"\(.*\)"/\1/p' "$(HW_BOARD)")
HW_HOST ?= $(or $(call board_field,host),$(HOST_$(HW_FAMILY)))
HW_SERIAL ?= $(call board_field,probe_serial)
HW_UART ?= $(call board_field,uart_device)
HW_MEMORY ?= sram
HW_SECONDS ?= 5
HW_SERVICE ?= switch-mode
HW_ARGS ?= 0
HW_IMAGE := $(BUILD)/$(HW_FAMILY)/$(HW_MEMORY)/firmware.elf
NM_rp2040 := arm-none-eabi-nm
NM_rp2350 := arm-none-eabi-nm
NM_esp32c6 := $(patsubst %-gcc,%-nm,$(RISCV_CC))
NM ?= $(NM_$(HW_FAMILY))
sym_addr = $(shell addr=$$($(NM) "$(HW_IMAGE)" | awk '$$3 == "$(1)" {print $$1}'); test -n "$$addr" && echo "0x$$addr" || { echo "missing symbol $(1) in $(HW_IMAGE)" >&2; exit 1; })

RP_ADAPTER = -c "adapter serial $(HW_SERIAL)" -f interface/cmsis-dap.cfg -c "transport select swd" -c "set USE_CORE 0"
OPENOCD_rp2040 = openocd $(RP_ADAPTER) -c "adapter speed 5000" -f target/rp2040.cfg
OPENOCD_rp2350 = openocd-rpi $(RP_ADAPTER) -f target/rp2350.cfg -c "adapter speed 5000"
ESP32C6_QUIRK_START = esp32c6 configure -event examine-start { irscan esp32c6.tap0 0x11; foreach v {0x4000000006 0x4200000006 0x5c0088402a 0x1000000001} { drscan esp32c6.tap0 41 [set v]; runtest 100 }; set ::_a0 [expr ((0x[drscan esp32c6.tap0 41 0]>>2)&0xffffffff)] }
ESP32C6_QUIRK_END = esp32c6 configure -event examine-end { riscv dmi_write 0x04 [set ::_a0]; riscv dmi_write 0x17 0x23100a }
OPENOCD_esp32c6 = openocd-esp32 -c "adapter serial $(HW_SERIAL)" -f board/esp32c6-builtin.cfg -c "$(ESP32C6_QUIRK_START)" -c "$(ESP32C6_QUIRK_END)"
HW_OPENOCD = $(OPENOCD_$(HW_FAMILY))

SRAM_BOOT_rp2040 = -c "mww 0x4005b000 0x40000000" -c "load_image image.elf" -c "verify_image image.elf" -c "mww 0xe000ed08 0x20000000" -c "reg sp [read_memory 0x20000000 32 1]" -c "reg pc [expr {[read_memory 0x20000004 32 1] & ~1}]"
SRAM_BOOT_rp2350 = -c "mww 0x400db000 0x40000000" -c "load_image image.elf" -c "verify_image image.elf" -c "mww 0xe000ed08 0x20000000" -c "reg sp [read_memory 0x20000000 32 1]" -c "reg pc [expr {[read_memory 0x20000004 32 1] & ~1}]"
SRAM_BOOT_esp32c6 = -c "load_image image.elf" -c "verify_image image.elf" -c "reg pc 0x40800000"
LOAD_CMD_flash = -c "program image.elf verify reset exit"
LOAD_CMD_sram = -c init -c "reset halt" $(SRAM_BOOT_$(HW_FAMILY)) -c resume -c shutdown

$(RP2040_GEN): tools/wiregen.py
	$(PYTHON) tools/wiregen.py --board "$(BOARD_rp2040)" --root $(BUILD)/rp2040

$(RP2350_GEN): tools/wiregen.py
	$(PYTHON) tools/wiregen.py --board "$(BOARD_rp2350)" --root $(BUILD)/rp2350

$(ESP32C6_GEN): tools/wiregen.py
	$(PYTHON) tools/wiregen.py --board "$(BOARD_esp32c6)" --root $(BUILD)/esp32c6

$(BUILD)/rp2040/flash/firmware.elf: $(RP2040_BASE_SRC) $(RP2040_GEN) $(BOOT2_SRC) $(HEADERS) $(RP2040_DIR)/rp2040.ld
	@mkdir -p $(@D)
	$(CROSS_CC) -I$(BUILD)/rp2040/include $(RP2040_FLAGS) -o $@ $(RP2040_BASE_SRC) $(RP2040_GEN) $(BOOT2_SRC) -T $(RP2040_DIR)/rp2040.ld $(CROSS_LDFLAGS)

$(BUILD)/rp2040/sram/firmware.elf: $(RP2040_BASE_SRC) $(RP2040_GEN) $(HEADERS) $(RP2040_DIR)/rp2040_sram.ld
	@mkdir -p $(@D)
	$(CROSS_CC) -I$(BUILD)/rp2040/include $(RP2040_FLAGS) -o $@ $(RP2040_BASE_SRC) $(RP2040_GEN) -T $(RP2040_DIR)/rp2040_sram.ld $(CROSS_LDFLAGS)

$(BUILD)/rp2350/flash/firmware.elf: $(RP2350_BASE_SRC) $(RP2350_GEN) $(RP2350_BLOCK_SRC) $(HEADERS) $(RP2350_DIR)/rp2350.ld
	@mkdir -p $(@D)
	$(CROSS_CC) -I$(BUILD)/rp2350/include $(RP2350_FLAGS) -o $@ $(RP2350_BASE_SRC) $(RP2350_GEN) $(RP2350_BLOCK_SRC) -T $(RP2350_DIR)/rp2350.ld $(CROSS_LDFLAGS)

$(BUILD)/rp2350/sram/firmware.elf: $(RP2350_BASE_SRC) $(RP2350_GEN) $(HEADERS) $(RP2350_DIR)/rp2350_sram.ld
	@mkdir -p $(@D)
	$(CROSS_CC) -I$(BUILD)/rp2350/include $(RP2350_FLAGS) -o $@ $(RP2350_BASE_SRC) $(RP2350_GEN) -T $(RP2350_DIR)/rp2350_sram.ld $(CROSS_LDFLAGS)

$(BUILD)/esp32c6/sram/firmware.elf: $(ESP32C6_BASE_SRC) $(ESP32C6_GEN) $(HEADERS) $(ESP32C6_DIR)/esp32c6_sram.ld
	@mkdir -p $(@D)
	$(RISCV_CC) -I$(BUILD)/esp32c6/include $(ESP32C6_FLAGS) -o $@ $(ESP32C6_BASE_SRC) $(ESP32C6_GEN) -T $(ESP32C6_DIR)/esp32c6_sram.ld $(ESP32C6_LDFLAGS)

hw-check: cross
	$(PYTHON) tools/wiregen.py --board "$(HW_BOARD)" --root $(BUILD)/$(HW_FAMILY) --check
	uv run pytest -q tests/test_firmware_image.py

hw-load: cross
	ssh $(HW_HOST) 'd=$$(mktemp -d) && trap "rm -rf \"$$d\"" EXIT && cd "$$d" && cat > image.elf && $(HW_OPENOCD) $(LOAD_CMD_$(HW_MEMORY))' < $(HW_IMAGE)

hw-smoke: hw-load
	@ADDR=$(call sym_addr,tick_ms); test -n "$$ADDR"; \
	ssh $(HW_HOST) '$(HW_OPENOCD) -c init -c halt -c "echo TICK0=[expr {[read_memory '$$ADDR' 32 1]}]" -c resume -c "sleep $$(($(HW_SECONDS) * 1000))" -c halt -c "echo TICK1=[expr {[read_memory '$$ADDR' 32 1]}]" -c resume -c shutdown' 2>&1 \
		| awk -F= '/^TICK0=/{t0=$$2} /^TICK1=/{t1=$$2} END{dt=(t1-t0)/($(HW_SECONDS)*1000.0); printf "rate=%.3fx (t0=%d, t1=%d)\n", dt, t0, t1; if (dt < 0.9 || dt > 1.1) exit 1}'

hw-trace: cross
	@ADDR=$(call sym_addr,trace_ringbuffer); test -n "$$ADDR"; \
	ssh $(HW_HOST) '$(HW_OPENOCD) -c init -c halt -c "mdw '$$ADDR' 363" -c resume -c shutdown' 2>&1 \
		| $(PYTHON) tools/dlt_codec.py trace-sram --base $$ADDR

hw-rpc: cross
	@RPC_ADDR=$(call sym_addr,rpc_ringbuffer); TRC_ADDR=$(call sym_addr,trace_ringbuffer); \
	test -n "$$RPC_ADDR" && test -n "$$TRC_ADDR"; \
	MWW=$$(ssh $(HW_HOST) '$(HW_OPENOCD) -c init -c halt -c "mdw '$$RPC_ADDR' 11" -c resume -c shutdown' 2>&1 \
		| $(PYTHON) tools/dlt_codec.py plan-rpc --base $$RPC_ADDR --service $(HW_SERVICE) --args $(HW_ARGS)); \
	ssh $(HW_HOST) '$(HW_OPENOCD) -c init -c halt -c "'"$$MWW"'" -c resume -c "sleep 50" -c halt -c "mdw '$$TRC_ADDR' 363" -c resume -c shutdown' 2>&1 \
		| $(PYTHON) tools/dlt_codec.py check-rpc --base $$TRC_ADDR --service $(HW_SERVICE)

clean:
	rm -rf $(BUILD)
