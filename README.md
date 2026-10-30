# embedded-c89

Strict ANSI C (C89) embedded scaffold for the **Raspberry Pi Pico (RP2040, Cortex-M0+)**, governed by [`project-harness`](https://github.com/philipp-vocal-logic/project-harness).

## Architecture

```
main ──> wiring (generated) ──> app ──> hal <── port/host   (fake, tests)
  └────> sched ───────────────────────> hal <── port/rp2040 (registers)
```

| Layer | Path | Responsibility |
|---|---|---|
| hal | `include/hal`, `src/hal` | `hal_gpio` (pin I/O), `hal_tick` (wrapping ms), `hal_signal` (active-level mapping) |
| port | `src/port/host`, `src/port/rp2040` | Link-time HAL implementations: host fake with fault injection, RP2040 SIO/IO_BANK0/PADS/TIMER registers |
| app | `include/app`, `src/app` | `heartbeat` (toggle LED) and `button` (debounce, mirror to LED); signals injected by `main` |
| sched | `include/sched`, `src/sched` | Static cooperative scheduler: constant task table, period/offset, wrap-safe, overrun counter |
| wiring | `board/wiring.toml` → `include/gen`, `src/gen` | Generated signal and task tables, `wiring_init()` |

Layering and the embedded subset (no heap, stdio, floating point, `goto`) are enforced by `arch.toml`; MISRA C:2012 via `cppcheck --addon=misra` with documented deviations in `.cppcheck-suppressions`.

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
