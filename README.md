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
| hal | `include/hal`, `src/hal` | `hal_gpio` (pin I/O), `hal_tick` (wrapping ms), `hal_signal` (active-level mapping) |
| support | `include/support`, `src/support` | Deterministic C89 building blocks: Q8/saturating `dsp_math`, bounded static `ring_queue` and `lifo_stack`, digital `filter` stages (EMA, moving average, median-of-3), anti-windup `integrator`, CRC-16 `parameter` store and PID/hysteresis `regulator` stages |
| port | `src/port/host`, `src/port/rp2040` | Link-time HAL implementations: host fake with fault injection, RP2040 SIO/IO_BANK0/PADS/TIMER registers |
| app | `include/app`, `src/app` | `heartbeat` (toggle LED) and `button` (debounce, mirror to LED); signals injected by `main` |
| sched | `include/sched`, `src/sched` | Static cooperative scheduler: constant task table, period/offset, wrap-safe, overrun counter |
| wiring | `board/wiring.toml` → `include/gen`, `src/gen` | Generated signal and task tables, `wiring_init()` |

Layering and the embedded subset (no heap, stdio, floating point, `goto`) are enforced by `arch.toml`; MISRA C:2012 via `cppcheck --addon=misra` with documented deviations in `.cppcheck-suppressions`.

## Support Library Modules

- **`dsp_math`**: Saturating 32-bit addition/subtraction/absolute value (`HAL_I32_MIN`..`HAL_I32_MAX` without signed overflow UB), range clamping, symmetric deadband, slew-rate limiting and Q8 linear interpolation.
- **`containers`**: Fixed-capacity static `ring_queue` (FIFO with wrap-around) and `lifo_stack` (LIFO) with explicit `HAL_ERR_FULL` and `HAL_ERR_EMPTY` status reporting.
- **`signal_filter`**: Q8 exponential moving average (`ema_filter`), bounded circular moving average (`moving_avg`) and median-of-three impulse rejection (`median3_filter`).
- **`integrator`**: Clamped discrete-time Q8 integrator (`integrator_state`) with anti-windup saturation limits.
- **`param_store`**: Bounded static parameter table with range checking, duplicate ID rejection and CRC-16-CCITT integrity verification (`HAL_ERR_CRC`).
- **`regulator`**: Q8 discrete PID controller (clamped integral anti-windup and derivative-on-measurement) and two-point hysteresis regulator.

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
make check            # gen-check, lint (cppcheck+MISRA, clang-tidy), host tests (ASan/UBSan), cross build
uv run harness check  # all policy checks from .policy/workflow.toml
```

Requires `gcc`, `cppcheck`, `clang-tidy`, `arm-none-eabi-gcc` and `uv`.

## Scope

`make cross` compiles and links `build/firmware.elf` for the RP2040. Flashing is out of scope: the boot2 second-stage loader (first 256 bytes of flash), clock setup (`clk_ref` is assumed to be 12 MHz XOSC) and UF2 conversion are not included.
