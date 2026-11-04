# embedded-c89

Strict ANSI C (C89) embedded scaffold for **RP2040** (Cortex-M0+), **RP2350** (Cortex-M33) and **ESP32-C6** (RISC-V `rv32imac`), governed by [`project-harness`](https://github.com/philipp-vocal-logic/project-harness).

## Architecture

```
main ──> wiring (generated) ──> app ──> hal <── port/host    (fake, tests)
  ├────> scheduler ───────────────────> hal <── port/rp2040  (registers)
  ├────> service ──> support ─────────> hal <── port/rp2350  (registers)
  └────> control ──> support ─────────> hal <── port/esp32c6 (registers)
```

| Layer | Path | Responsibility |
|---|---|---|
| hal | `include/hal`, `src/hal` | `hal_gpio` (pin I/O), `hal_tick` (wrapping ms), `hal_signal` (active-level mapping), `hal_output_fn` (byte sink), scaled SI constants (`HAL_MS_PER_SECOND`, `HAL_US_PER_MS`, `HAL_DLT_TICKS_PER_MS`) |
| support | `include/support`, `src/support` | Foundational stateless primitives and generic containers: Q8/saturating `dsp_math`, `crc16`, `ring_queue` and `lifo_stack` |
| control | `include/control`, `src/control` | Reusable signal-conditioning `filter` stages (`ema_filter`, `moving_average`, `median3_filter`), anti-windup `integrator` and closed-loop `regulator` stages (`pid_regulator`, `hysteresis_regulator`) |
| service | `include/service`, `src/service` | Cross-cutting runtime services: `parameter_store`, `dlt_logger`, `dlt_ringbuffer` and `dlt_rpc` |
| port | `src/port/host`, `src/port/rp2040`, `src/port/rp2350`, `src/port/esp32c6` | Link-time HAL implementations: host fake with fault injection, RP2040, RP2350 and ESP32-C6 bare-metal GPIO and tick ports |
| app | `include/app`, `src/app` | `heartbeat` (toggle LED) and `button` (millisecond-derived debounce, mirror to LED) with DLT internal state tracing and flag-latched RPC manual control; signals and logger injected by `main` |
| scheduler | `include/scheduler`, `src/scheduler` | Static cooperative scheduler: constant task table, millisecond period/offset, wrap-safe, overrun counter |
| wiring | `board/*.toml` → `include/gen`, `src/gen` (`build/<family>/*/gen` for cross builds) | Generated signal and task tables, `wiring_init()` |

Layering and the embedded subset (no heap, stdio, floating point, `goto`) are enforced by `arch.toml`; MISRA C:2012 via `cppcheck --addon=misra` with documented deviations in `.cppcheck-suppressions`.

## Support, Control and Service Modules

- **`dsp_math`**: Saturating 32-bit addition/subtraction/multiplication/absolute value and Q8 fixed-point multiplication (`HAL_I32_MIN`..`HAL_I32_MAX` without signed overflow UB), range clamping, symmetric deadband, slew-rate limiting and Q8 linear interpolation.
- **`ring_queue`**: Fixed-capacity static FIFO circular queue with wrap-around and explicit `HAL_ERR_FULL` / `HAL_ERR_EMPTY` reporting.
- **`lifo_stack`**: Fixed-capacity static LIFO stack with explicit `HAL_ERR_FULL` / `HAL_ERR_EMPTY` reporting.
- **`ema_filter`**: First-order Q8 exponential moving average low-pass digital filter.
- **`moving_average`**: Bounded circular windowed moving average digital filter with overflow-free quotient/remainder averaging and zero saturation drift.
- **`median3_filter`**: Median-of-three digital filter stage for single-sample impulse rejection.
- **`integrator`**: Clamped discrete-time Q8 integrator (`integrator_state`) over a millisecond time step (`dt_ms`, scaled by `HAL_MS_PER_SECOND`) with anti-windup saturation limits.
- **`crc16`**: Deterministic CRC-16-CCITT (`0x1021` polynomial, `0xFFFF` seed) over bytes and 32-bit word arrays.
- **`parameter_store`**: Bounded static parameter table with range checking, duplicate ID rejection and CRC-16-CCITT integrity verification (`HAL_ERR_CRC`).
- **`pid_regulator`**: Q8 discrete PID controller over a millisecond time step (`dt_ms`, scaled by `HAL_MS_PER_SECOND`) with clamped integral anti-windup and derivative on measurement.
- **`hysteresis_regulator`**: Two-point bang-bang hysteresis switching regulator with dead-zone state retention.
- **`dlt_logger`**: Automotive DLT v1 non-verbose diagnostic log and trace encoder with interface-independent multi-output HAL dispatch (`DLT_INTERFACE_UART` serial streaming with `DLS\x01` prefix, `DLT_INTERFACE_RINGBUFFER` SRAM message ringbuffer and `DLT_INTERFACE_INET` network endpoint streaming) and per-output severity filtering.
- **`dlt_ringbuffer`**: Overwrite-oldest SRAM packet ringbuffer (`DLT_RINGBUFFER_MAX_SLOTS`, 32-bit word-aligned slots) implementing `hal_output_fn` (`dlt_ringbuffer_write`) with monotonic write/overwrite counters and non-destructive indexed reads for periodic server retrieval.
- **`dlt_rpc`**: Flag-latched DLT remote procedure call handler with normal and manual execution modes (`DLT_MODE_NORMAL`, `DLT_MODE_MANUAL`), SRAM inbox ringbuffer polling and deferred task flag consumption (`dlt_rpc_take_flag`) preserving deterministic scheduling.

## Wiring generation

Default family board configurations live in `board/rp2040.toml` (`rp2040`), `board/rp2350.toml` (`rp2350`) and `board/esp32c6.toml` (`esp32c6`). Edit `board/rp2040.toml`, then:

```bash
make gen         # regenerate include/gen/wiring_gen.h and src/gen/wiring_gen.c
make gen-check   # fail if the committed generated files are stale
uv run python tools/wiregen.py --board board/esp32c6.toml --root build/esp32c6
```

`tools/wiregen.py` validates `[board]` (`name`, optional `family` in `rp2040`/`rp2350`/`esp32c6`, optional `probe_serial`), rejects duplicate names/pins, pins outside the family pin range (`GP0..GP29` on `rp2040`/`rp2350`, `GPIO0..GPIO30` on `esp32c6`), unknown keys, invalid `dir`/`active`/`pull`, pulls on outputs, `period_ms < 1`, `offset_ms >= period_ms` and more than 8 tasks. Each task `name` binds to `app_<name>_run`. Cross builds generate per-family wiring into `build/<family>/{include,src}/gen/` (overridable via `HW_BOARD`).

## Usage

```bash
git config core.hooksPath .githooks
uv sync
make check            # gen-check, lint (cppcheck+MISRA, clang-tidy), host tests (ASan/UBSan), flash and SRAM cross builds
uv run harness check  # all policy checks from .policy/workflow.toml
```

Requires `gcc`, `cppcheck`, `clang-tidy`, `arm-none-eabi-gcc`, `riscv32-esp-elf-gcc` and `uv`.

## Images and lab hardware

`make cross` links five firmware ELF images across the three lab families:

| Image | Linker script | Layout |
|---|---|---|
| `build/rp2040/flash/firmware.elf` | `src/port/rp2040/rp2040.ld` | boot2 (256 bytes, CRC32) at `0x10000000`, vector table at `0x10000100`, XIP |
| `build/rp2040/sram/firmware.elf` | `src/port/rp2040/rp2040_sram.ld` | everything in SRAM (`0x20000000`..`0x20042000`) |
| `build/rp2350/flash/firmware.elf` | `src/port/rp2350/rp2350.ld` | vector table at `0x10000000`, PICOBIN `IMAGE_DEF` block (`0xFFFFDED3`..`0xAB123579`), XIP |
| `build/rp2350/sram/firmware.elf` | `src/port/rp2350/rp2350_sram.ld` | everything in SRAM (`0x20000000`..`0x20082000`) |
| `build/esp32c6/sram/firmware.elf` | `src/port/esp32c6/esp32c6_sram.ld` | RISC-V entry at `0x40800000`, everything in HP SRAM (`0x40800000`..`0x4086E000`) |

boot2 (`src/port/rp2040/rp2040_boot2.c`) is pico-sdk's `boot2_generic_03h` (BSD-3-Clause), which works with any QSPI flash. On RP2040 and RP2350, `hal_tick_init` starts the 12 MHz crystal and runs `clk_ref` from it. On ESP32-C6, `hal_tick_init` disables the ROM boot watchdogs and clocks `tick_ms` from the 16 MHz `SYSTIMER` UNIT0 counter.

The lab targets drive the sibling checkouts `../hardware-loader` (`hw-load`) and `../hardware-evaluator` (`hw-eval`):

```bash
make hw-check                                           # precheck wiring + offline image check (default: rp2040 sram)
make hw-check HW_FAMILY=esp32c6 HW_BOARD=../hardware-evaluator/boards/02:00:00:00:00:02.toml
make hw-load HW_FAMILY=rp2350 HW_MEMORY=flash           # load and verify over SSH/OpenOCD
make hw-smoke                                           # load, then check the tick rate against wall time
make hw-smoke HW_FAMILY=rp2350 HW_BOARD=../hardware-evaluator/boards/PROBE00000000001.toml HW_MEMORY=flash
make hw-smoke HW_FAMILY=esp32c6 HW_BOARD=../hardware-evaluator/boards/02:00:00:00:00:02.toml HW_HOST=lab-host-02
```

`tools/hw_smoke.py` resolves `tick_ms` with `arm-none-eabi-nm` (or `riscv32-esp-elf-nm` for `esp32c6`), reads it twice with `hw-eval debug` and fails (exit 1, `[ERR_RATE]`) unless the tick advances at wall-clock rate within +/- 10 %. UF2 and ESP-IDF 2nd-stage flash images are out of scope.
