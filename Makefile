# Host tests, static analysis and RP2040 flash/SRAM cross builds for the C89 scaffold.
CC := gcc
COV_CC := clang
LLVM_PROFDATA := $(shell command -v llvm-profdata-18 || command -v llvm-profdata)
LLVM_COV := $(shell command -v llvm-cov-18 || command -v llvm-cov)
CROSS_CC := arm-none-eabi-gcc
BUILD := build
COV_DIR := $(BUILD)/cov
PYTHON := uv run python

WARN := -std=c89 -pedantic-errors -Wall -Wextra -Werror -Wconversion -Wsign-conversion \
        -Wshadow -Wstrict-prototypes -Wmissing-prototypes -Wcast-qual -Wundef \
        -Wdouble-promotion -Wswitch-default -Wswitch-enum -Wpointer-arith -Wwrite-strings
CFLAGS := $(WARN) -Iinclude -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all
COV_FLAGS := $(WARN) -Iinclude -g -O0 -fprofile-instr-generate -fcoverage-mapping -fcoverage-mcdc
CROSS_FLAGS := $(WARN) -Iinclude -mcpu=cortex-m0plus -mthumb -Os -ffreestanding \
               -ffunction-sections -fdata-sections
CROSS_LDFLAGS := -nostdlib -Wl,--gc-sections -lgcc
PORT_DIR := src/port/rp2040

SUPPORT_SRC := $(sort $(wildcard src/support/*.c))
LOGIC_SRC := src/hal/hal_signal.c src/sched/sched.c src/app/app_heartbeat.c \
             src/app/app_button.c src/wiring/wiring.c $(SUPPORT_SRC)
CORE_SRC := $(LOGIC_SRC) src/gen/wiring_gen.c
HOST_SRC := $(CORE_SRC) src/port/host/fake_port.c
COV_SRC := $(LOGIC_SRC) src/port/host/fake_port.c
TARGET_SRC := $(CORE_SRC) src/main.c $(PORT_DIR)/rp2040_port.c $(PORT_DIR)/startup.c
# boot2 (first 256 bytes of flash) is linked into the flash image only.
BOOT2_SRC := $(wildcard $(PORT_DIR)/rp2040_boot2.c)
IMAGES := $(BUILD)/rp2040/flash/firmware.elf $(BUILD)/rp2040/sram/firmware.elf
TEST_SRC := $(sort $(wildcard tests/test_*.c))
TESTS := $(patsubst tests/%.c,$(BUILD)/%,$(TEST_SRC))
COV_TESTS := $(patsubst tests/%.c,$(COV_DIR)/%,$(TEST_SRC))

.PHONY: all check gen gen-check test coverage test-all lint cross clean hw-check hw-load hw-smoke

all: check

check: gen-check lint test coverage cross

gen:
	$(PYTHON) tools/wiregen.py

gen-check:
	$(PYTHON) tools/wiregen.py --check

$(BUILD)/test_%: tests/test_%.c $(HOST_SRC) tests/min_test.h $(wildcard include/*/*.h)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -Itests -o $@ $< $(HOST_SRC)

test: $(TESTS)
	@for t in $(TESTS); do ./$$t || exit 1; done

$(COV_DIR)/test_%: tests/test_%.c $(HOST_SRC) tests/min_test.h $(wildcard include/*/*.h)
	@mkdir -p $(COV_DIR)
	$(COV_CC) $(COV_FLAGS) -Itests -o $@ $< $(HOST_SRC)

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
CPPCHECK := $(CPPCHECK_BASE) --addon=misra -Isrc/port/rp2040

# Host and target ports define the same HAL symbols, so they are analysed separately.
# C tests plus generator tests: the red-test stage expects this to fail.
test-all: test
	uv run pytest -q

lint:
	$(CPPCHECK) $(HOST_SRC)
	$(CPPCHECK) $(TARGET_SRC) $(BOOT2_SRC)
	$(CPPCHECK_BASE) -Itests $(TEST_SRC)
	clang-tidy --quiet $(HOST_SRC) -- -std=c89 -Iinclude
	clang-tidy --quiet $(TARGET_SRC) $(BOOT2_SRC) -- -std=c89 -target armv6m-none-eabi -Iinclude -Isrc/port/rp2040
	clang-tidy --quiet $(TEST_SRC) -- -std=c89 -Iinclude -Itests

cross: $(IMAGES)

TARGET_DEPENDENCIES := $(TARGET_SRC) $(wildcard include/*/*.h) $(wildcard $(PORT_DIR)/*.h)

$(BUILD)/rp2040/flash/firmware.elf: $(TARGET_DEPENDENCIES) $(BOOT2_SRC) $(PORT_DIR)/rp2040.ld
	@mkdir -p $(@D)
	$(CROSS_CC) $(CROSS_FLAGS) -o $@ $(TARGET_SRC) $(BOOT2_SRC) -T $(PORT_DIR)/rp2040.ld $(CROSS_LDFLAGS)

$(BUILD)/rp2040/sram/firmware.elf: $(TARGET_DEPENDENCIES) $(PORT_DIR)/rp2040_sram.ld
	@mkdir -p $(@D)
	$(CROSS_CC) $(CROSS_FLAGS) -o $@ $(TARGET_SRC) -T $(PORT_DIR)/rp2040_sram.ld $(CROSS_LDFLAGS)

# Lab hardware: needs sibling checkouts of hardware-loader and hardware-evaluator.
# Override per call, e.g. make hw-smoke HW_MEMORY=flash HW_BOARD=<board file>.
HW_BOARD ?= ../hardware-evaluator/boards/PROBE00000000002.toml
HW_HOST ?= lab-host-01
HW_MEMORY ?= sram
HW_SECONDS ?= 10
HW_IMAGE := $(BUILD)/rp2040/$(HW_MEMORY)/firmware.elf
HW_LOADER := uv run -q --project ../hardware-loader hw-load

hw-check: cross
	$(HW_LOADER) check --board $(HW_BOARD) --image $(HW_IMAGE) --memory $(HW_MEMORY)

hw-load: cross
	$(HW_LOADER) load --board $(HW_BOARD) --image $(HW_IMAGE) --memory $(HW_MEMORY) --host $(HW_HOST)

hw-smoke: hw-load
	$(PYTHON) tools/hw_smoke.py --board $(HW_BOARD) --host $(HW_HOST) --image $(HW_IMAGE) \
		--seconds $(HW_SECONDS)

clean:
	rm -rf $(BUILD)
