# embedded-c89

Strict ANSI C (C89) embedded scaffold for the **Raspberry Pi Pico (RP2040, Cortex-M0+)**, governed by [`project-harness`](https://github.com/philipp-vocal-logic/project-harness).

## Architecture

```
main ──> wiring (generated) ──> app ──> hal <── port/host   (fake, tests)
  ├────> sched ───────────────────────> hal <── port/rp2040 (registers)
  └────> support ─────────────────────> hal/hal_types.h
```

| Layer | Path | Responsibility |
|---|---|---|
| hal | `include/hal`, `src/hal` | `hal_gpio` (pin I/O), `hal_tick` (wrapping ms), `hal_signal` (active-level mapping), `hal_output_fn` (byte sink), scaled SI constants (`HAL_MS_PER_SECOND`, `HAL_US_PER_MS`, `HAL_DLT_TICKS_PER_MS`) |
| support | `include/support`, `src/support` | Single-concern deterministic C89 building blocks: Q8/saturating `dsp_math`, `ring_queue`, `lifo_stack`, digital `filter` stages (`ema_filter`, `moving_average`, `median3_filter`), anti-windup `integrator`, `crc16`, `parameter_store`, `dlt_logger` and `regulator` stages (`pid_regulator`, `hysteresis_regulator`) |
| port | `src/port/host`, `src/port/rp2040` | Link-time HAL implementations: host fake with fault injection, RP2040 SIO/IO_BANK0/PADS/TIMER registers |
| app | `include/app`, `src/app` | `heartbeat` (toggle LED) and `button` (millisecond-derived debounce, mirror to LED); signals injected by `main` |
| sched | `include/sched`, `src/sched` | Static cooperative scheduler: constant task table, millisecond period/offset, wrap-safe, overrun counter |
| wiring | `board/wiring.toml` → `include/gen`, `src/gen` | Generated signal and task tables, `wiring_init()` |

Layering and the embedded subset (no heap, stdio, floating point, `goto`) are enforced by `arch.toml`; MISRA C:2012 via `cppcheck --addon=misra` with documented deviations in `.cppcheck-suppressions`.

## Support Library Modules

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

## Wiring generation

Edit `board/wiring.toml`, then:

```bash
make gen         # regenerate include/gen/wiring_gen.h and src/gen/wiring_gen.c
make gen-check   # fail if the committed generated files are stale
uv run python tools/wiregen.py --board board/other.toml   # alternative board
```

`tools/wiregen.py` rejects duplicate names/pins, pins outside GP0..GP29, unknown keys, invalid `dir`/`active`/`pull`, pulls on outputs, `period_ms < 1`, `offset_ms >= period_ms` and more than 8 tasks. Each task `name` binds to `app_<name>_run`.

## Usage

```bash
git config core.hooksPath .githooks
uv sync
make check            # gen-check, lint (cppcheck+MISRA, clang-tidy), host tests (ASan/UBSan), flash and SRAM cross builds
uv run harness check  # all policy checks from .policy/workflow.toml
```

Requires `gcc`, `cppcheck`, `clang-tidy`, `arm-none-eabi-gcc` and `uv`.

## Images and lab hardware

`make cross` links two RP2040 images:

| Image | Linker script | Layout |
|---|---|---|
| `build/rp2040/flash/firmware.elf` | `src/port/rp2040/rp2040.ld` | boot2 (256 bytes, CRC32) at `0x10000000`, vector table at `0x10000100`, XIP |
| `build/rp2040/sram/firmware.elf` | `src/port/rp2040/rp2040_sram.ld` | everything in SRAM, vector table at `0x20000000` |

boot2 (`src/port/rp2040/rp2040_boot2.c`) is pico-sdk's `boot2_generic_03h` (BSD-3-Clause), which works with any QSPI flash. `hal_tick_init` starts the 12 MHz crystal and runs `clk_ref` from it.

The lab targets drive the sibling checkouts `../hardware-loader` (`hw-load`) and `../hardware-evaluator` (`hw-eval`):

```bash
make hw-check                     # offline image check (default: SRAM image)
make hw-load HW_MEMORY=flash      # load and verify over SSH/OpenOCD
make hw-smoke                     # load, then check the tick rate against wall time
make hw-smoke HW_BOARD=<board file> HW_HOST=<host> HW_MEMORY=flash HW_SECONDS=20
```

`tools/hw_smoke.py` reads the `tick_ms` address with `arm-none-eabi-nm`, reads it twice with `hw-eval debug` and fails (exit 1, `[ERR_RATE]`) unless the tick advances at wall-clock rate within +/- 10 %. UF2 conversion is out of scope.
