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

LOG_LEVEL ?=
ifneq ($(strip $(LOG_LEVEL)),)
ifeq ($(filter 0 1 2 3 4 5 6,$(LOG_LEVEL)),$(strip $(LOG_LEVEL)))
LOG_FLAGS := -DAPP_LOG_LEVEL=$(strip $(LOG_LEVEL))
else
$(error LOG_LEVEL must be an integer 0..6, got '$(LOG_LEVEL)')
endif
endif

WARN := -std=c89 -pedantic-errors -Wall -Wextra -Werror -Wconversion -Wsign-conversion \
        -Wshadow -Wstrict-prototypes -Wmissing-prototypes -Wcast-qual -Wundef \
        -Wdouble-promotion -Wswitch-default -Wswitch-enum -Wpointer-arith -Wwrite-strings
CFLAGS := $(WARN) $(LOG_FLAGS) -Iinclude -MMD -MP -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all
COV_FLAGS := $(WARN) $(LOG_FLAGS) -Iinclude -MMD -MP -g -O0 -fprofile-instr-generate -fcoverage-mapping -fcoverage-mcdc
EMBED_FLAGS := $(WARN) $(LOG_FLAGS) -Iinclude -g -Os -ffreestanding -ffunction-sections -fdata-sections -Wstack-usage=256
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

HAL_SRC := $(sort $(wildcard src/hal/*.c))
SCHEDULER_SRC := $(sort $(wildcard src/scheduler/*.c))
APP_SRC := $(sort $(wildcard src/app/*.c))
WIRING_SRC := $(sort $(wildcard src/wiring/*.c))
SUPPORT_SRC := $(sort $(wildcard src/support/*.c))
CONTROL_SRC := $(sort $(wildcard src/control/*.c))
SERVICE_SRC := $(sort $(wildcard src/service/*.c))
LOGIC_SRC := $(HAL_SRC) $(SCHEDULER_SRC) $(APP_SRC) $(WIRING_SRC) \
             $(SUPPORT_SRC) $(CONTROL_SRC) $(SERVICE_SRC)
CORE_SRC := $(LOGIC_SRC) src/gen/wiring_gen.c
HOST_PORT_SRC := $(sort $(wildcard src/port/host/*.c))
HOST_SRC := $(CORE_SRC) $(HOST_PORT_SRC)
COV_SRC := $(LOGIC_SRC) $(HOST_PORT_SRC)
TARGET_BASE_SRC := $(LOGIC_SRC) src/main.c $(sort $(wildcard $(PORT_COMMON_DIR)/*.c))
RP2XXX_BASE_SRC := $(TARGET_BASE_SRC) $(sort $(wildcard $(RP2XXX_DIR)/*.c))
BOOT2_SRC := $(RP2040_DIR)/rp2040_boot2.c
RP2040_BASE_SRC := $(RP2XXX_BASE_SRC) $(filter-out $(BOOT2_SRC),$(sort $(wildcard $(RP2040_DIR)/*.c)))
RP2040_GEN := $(BUILD)/rp2040/src/gen/wiring_gen.c
RP2040_SRC := $(RP2040_BASE_SRC) $(RP2040_GEN) $(BOOT2_SRC)
RP2350_BLOCK_SRC := $(RP2350_DIR)/rp2350_image_block.c
RP2350_BASE_SRC := $(RP2XXX_BASE_SRC) $(filter-out $(RP2350_BLOCK_SRC),$(sort $(wildcard $(RP2350_DIR)/*.c)))
RP2350_GEN := $(BUILD)/rp2350/src/gen/wiring_gen.c
RP2350_SRC := $(RP2350_BASE_SRC) $(RP2350_GEN) $(RP2350_BLOCK_SRC)
ESP32C6_BASE_SRC := $(TARGET_BASE_SRC) $(sort $(wildcard $(ESP32C6_DIR)/*.c))
ESP32C6_GEN := $(BUILD)/esp32c6/src/gen/wiring_gen.c
ESP32C6_SRC := $(ESP32C6_BASE_SRC) $(ESP32C6_GEN)

IMAGES := $(BUILD)/rp2040/flash/firmware.elf $(BUILD)/rp2040/sram/firmware.elf \
          $(BUILD)/rp2350/flash/firmware.elf $(BUILD)/rp2350/sram/firmware.elf \
          $(BUILD)/esp32c6/sram/firmware.elf

HOST_OBJ := $(patsubst %.c,$(BUILD)/obj/%.o,$(HOST_SRC))
COV_OBJ := $(patsubst %.c,$(COV_DIR)/obj/%.o,$(HOST_SRC))
TEST_SRC := $(sort $(wildcard tests/test_*.c))
TEST_SUPPORT_SRC := $(filter-out $(TEST_SRC),$(sort $(wildcard tests/*.c)))
TEST_ALL_SRC := $(TEST_SRC) $(TEST_SUPPORT_SRC)
TEST_SUPPORT_OBJ := $(patsubst %.c,$(BUILD)/obj/%.o,$(TEST_SUPPORT_SRC))
COV_TEST_SUPPORT_OBJ := $(patsubst %.c,$(COV_DIR)/obj/%.o,$(TEST_SUPPORT_SRC))
TESTS := $(patsubst tests/%.c,$(BUILD)/tests/%,$(TEST_SRC))
COV_TESTS := $(patsubst tests/%.c,$(COV_DIR)/tests/%,$(TEST_SRC))
DEPS := $(HOST_OBJ:.o=.d) $(COV_OBJ:.o=.d) $(TEST_SUPPORT_OBJ:.o=.d) $(COV_TEST_SUPPORT_OBJ:.o=.d) \
        $(TESTS:=.d) $(COV_TESTS:=.d)

.PHONY: all check gen gen-check test coverage test-all lint cross clean \
        hw-check hw-load hw-smoke hw-trace hw-rpc

all: check

check: gen-check lint test coverage cross

gen:
	$(PYTHON) tools/wiregen.py

gen-check:
	$(PYTHON) tools/wiregen.py --check

$(BUILD)/obj/tests/%.o: tests/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -Itests -c -o $@ $<

$(BUILD)/obj/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/tests/test_%: tests/test_%.c $(HOST_OBJ) $(TEST_SUPPORT_OBJ)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -Itests -o $@ $< $(HOST_OBJ) $(TEST_SUPPORT_OBJ)

test: $(TESTS)
	@for t in $(TESTS); do ./$$t || exit 1; done

$(COV_DIR)/obj/tests/%.o: tests/%.c
	@mkdir -p $(@D)
	$(COV_CC) $(COV_FLAGS) -Itests -c -o $@ $<

$(COV_DIR)/obj/%.o: %.c
	@mkdir -p $(@D)
	$(COV_CC) $(COV_FLAGS) -c -o $@ $<

$(COV_DIR)/tests/test_%: tests/test_%.c $(COV_OBJ) $(COV_TEST_SUPPORT_OBJ)
	@mkdir -p $(@D)
	$(COV_CC) $(COV_FLAGS) -Itests -o $@ $< $(COV_OBJ) $(COV_TEST_SUPPORT_OBJ)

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
	$(CPPCHECK) $(LOG_FLAGS) -Iinclude $(HOST_SRC)
	$(CPPCHECK) $(LOG_FLAGS) -I$(BUILD)/rp2040/include -Iinclude $(RP2XXX_INC) -I$(RP2040_DIR) $(RP2040_SRC)
	$(CPPCHECK) $(LOG_FLAGS) -I$(BUILD)/rp2350/include -Iinclude $(RP2XXX_INC) -I$(RP2350_DIR) $(RP2350_SRC)
	$(CPPCHECK) $(LOG_FLAGS) -I$(BUILD)/esp32c6/include -Iinclude -I$(PORT_COMMON_DIR) -I$(ESP32C6_DIR) $(ESP32C6_SRC)
	$(CPPCHECK_BASE) $(LOG_FLAGS) -Iinclude -Itests $(TEST_ALL_SRC)
	clang-tidy --quiet $(HOST_SRC) -- -std=c89 $(LOG_FLAGS) -Iinclude
	clang-tidy --quiet $(RP2040_SRC) -- -std=c89 $(LOG_FLAGS) -target armv6m-none-eabi -I$(BUILD)/rp2040/include -Iinclude $(RP2XXX_INC) -I$(RP2040_DIR)
	clang-tidy --quiet $(RP2350_SRC) -- -std=c89 $(LOG_FLAGS) -target armv8m.main-none-eabi -I$(BUILD)/rp2350/include -Iinclude $(RP2XXX_INC) -I$(RP2350_DIR)
	clang-tidy --quiet $(ESP32C6_SRC) -- -std=c89 $(LOG_FLAGS) -target riscv32-unknown-elf -march=rv32imac_zicsr -mabi=ilp32 -I$(BUILD)/esp32c6/include -Iinclude -I$(PORT_COMMON_DIR) -I$(ESP32C6_DIR)
	clang-tidy --quiet $(TEST_ALL_SRC) -- -std=c89 $(LOG_FLAGS) -Iinclude -Itests

cross: $(IMAGES)

HEADERS := $(wildcard include/*/*.h) $(wildcard src/*/*.h) $(wildcard src/port/*/*.h)

# Lab hardware targets delegate OpenOCD, SSH and DLT orchestration to tools/hw_lab.py.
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
HW_MEMORY ?= sram
HW_SECONDS ?= 5
HW_SERVICE ?= switch-mode
HW_ARGS ?= 0
NM ?=

HW_LAB_FLAGS = --control "$(HW_CONTROL)" --family "$(HW_FAMILY)" --memory "$(HW_MEMORY)" \
               --board "$(HW_BOARD)" --build "$(BUILD)" --cache "$(HW_CACHE)" \
               --variant "$(HW_VARIANT)" --host "$(HW_HOST_OVERRIDE)" \
               --serial "$(HW_SERIAL_OVERRIDE)" --nm "$(NM)"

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
	$(PYTHON) tools/hw_lab.py load $(HW_LAB_FLAGS)

hw-smoke: hw-load
	$(PYTHON) tools/hw_lab.py smoke $(HW_LAB_FLAGS) --seconds "$(HW_SECONDS)"

hw-trace: cross
	$(PYTHON) tools/hw_lab.py trace $(HW_LAB_FLAGS)

hw-rpc: cross
	$(PYTHON) tools/hw_lab.py rpc $(HW_LAB_FLAGS) --service "$(HW_SERVICE)" --args $(HW_ARGS)

clean:
	rm -rf $(BUILD)

-include $(DEPS)
