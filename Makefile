# Host tests, static analysis and RP2040 cross build for the C89 scaffold.
CC := gcc
CROSS_CC := arm-none-eabi-gcc
BUILD := build
PYTHON := uv run python

WARN := -std=c89 -pedantic-errors -Wall -Wextra -Werror -Wconversion -Wsign-conversion \
        -Wshadow -Wstrict-prototypes -Wmissing-prototypes -Wcast-qual -Wundef \
        -Wdouble-promotion -Wswitch-default -Wswitch-enum -Wpointer-arith -Wwrite-strings
CFLAGS := $(WARN) -Iinclude -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all
CROSS_FLAGS := $(WARN) -Iinclude -mcpu=cortex-m0plus -mthumb -Os -ffreestanding \
               -ffunction-sections -fdata-sections
CROSS_LDFLAGS := -nostdlib -T src/port/rp2040/rp2040.ld -Wl,--gc-sections -lgcc

SUPPORT_SRC := src/support/dsp_math.c src/support/ring_queue.c src/support/lifo_stack.c \
               src/support/signal_filter.c src/support/integrator.c \
               src/support/param_store.c src/support/regulator.c
CORE_SRC := src/hal/hal_signal.c src/sched/sched.c src/app/app_heartbeat.c \
            src/app/app_button.c src/wiring/wiring.c src/gen/wiring_gen.c \
            $(SUPPORT_SRC)
HOST_SRC := $(CORE_SRC) src/port/host/fake_port.c
TARGET_SRC := $(CORE_SRC) src/main.c src/port/rp2040/rp2040_port.c src/port/rp2040/startup.c
TESTS := $(patsubst tests/%.c,$(BUILD)/%,$(wildcard tests/test_*.c))

.PHONY: all check gen gen-check test test-all lint cross clean

all: check

check: gen-check lint test cross

gen:
	$(PYTHON) tools/wiregen.py

gen-check:
	$(PYTHON) tools/wiregen.py --check

$(BUILD)/test_%: tests/test_%.c $(HOST_SRC) tests/min_test.h $(wildcard include/*/*.h)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -Itests -o $@ $< $(HOST_SRC)

test: $(TESTS)
	@for t in $(TESTS); do ./$$t || exit 1; done

CPPCHECK := cppcheck --quiet --error-exitcode=1 --std=c89 --addon=misra \
            --enable=warning,style,performance,portability --suppressions-list=.cppcheck-suppressions \
            -Iinclude -Isrc/port/rp2040

# Host and target ports define the same HAL symbols, so they are analysed separately.
# C tests plus generator tests: the red-test stage expects this to fail.
test-all: test
	uv run pytest -q

lint:
	$(CPPCHECK) $(HOST_SRC)
	$(CPPCHECK) $(TARGET_SRC)
	clang-tidy --quiet $(HOST_SRC) -- -std=c89 -Iinclude

cross: $(BUILD)/firmware.elf

$(BUILD)/firmware.elf: $(TARGET_SRC) src/port/rp2040/rp2040.ld $(wildcard include/*/*.h)
	@mkdir -p $(BUILD)
	$(CROSS_CC) $(CROSS_FLAGS) -o $@ $(TARGET_SRC) $(CROSS_LDFLAGS)

clean:
	rm -rf $(BUILD)
