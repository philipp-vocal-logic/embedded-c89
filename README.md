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
| hal | `include/hal`, `src/hal` | `hal_gpio`, `hal_tick`, `hal_signal`, `hal_types` |
| support | `include/support`, `src/support` | `dsp_math`, `crc16`, `ring_queue`, `lifo_stack` |
| control | `include/control`, `src/control` | Filters (`debounce_filter`, `ema_filter`, `moving_average`, `median3_filter`), `integrator`, regulators (`pid_regulator`, `hysteresis_regulator`) |
| service | `include/service`, `src/service` | `parameter_store`, `dlt_logger`, `dlt_ringbuffer`, `dlt_rpc` |
| port | `src/port/{host,common,rp2xxx,rp2040,rp2350,esp32c6}` | Host fake (with fault injection), shared runtime/RP2xxx driver, and bare-metal target ports |
| app | `include/app`, `src/app` | `heartbeat` and `button` tasks with DLT logging and RPC manual control |
| scheduler | `include/scheduler`, `src/scheduler` | Static cooperative millisecond scheduler with overrun counter |
| wiring | `board/*.toml` → `include/gen`, `src/gen` | Generated signal and task tables (`wiring_init()`) |

Layering and the embedded C89 subset (no heap, stdio, floating point or `goto`) are enforced by `.policy/architecture.toml`, and MISRA C:2012 by `cppcheck`.

## Usage

```bash
sudo apt-get update && sudo apt-get install -y gcc clang llvm cppcheck clang-tidy gcc-arm-none-eabi gcc-riscv64-unknown-elf
git config core.hooksPath .githooks
uv sync
make check            # gen-check, lint, host tests, coverage, cross builds
make cross LOG_LEVEL=0 # production cross build with DLT/RPC diagnostics compiled out (0..6)
uv run harness check  # all policy checks from .policy/workflow.toml
```

## Wiring

Board configs in `board/<family>.toml` define compile-time target `family`/`variant` (`<family>_<slug>`), signals, and periodic tasks (each task `name` binds to `app_<name>_run`). Transient lab topology (`host`, `probe_serial`, `uart_device`, `recovery_uart_device`, `measured_at`) lives exclusively in [`../embedded-control/boards/*.toml`](../embedded-control/AGENTS.md).

```bash
make gen         # regenerate include/gen/wiring_gen.h and src/gen/wiring_gen.c
make gen-check   # verify committed generated files are up to date
```

## Hardware

`make cross` builds `build/{rp2040,rp2350}/{flash,sram}/firmware.elf` and `build/esp32c6/sram/firmware.elf` with full DWARF debug symbols (`-g`).

Lab targets consume `../embedded-control/openocd/*.cfg` and `../embedded-control/boards/*.toml`, driving `openocd`/`openocd-rpi`/`openocd-esp32` under `flock`, `nm`, and `tools/dlt_codec.py` over SSH (override `HW_CONTROL`, `HW_CACHE`, `HW_FAMILY`, `HW_VARIANT`, `HW_MEMORY`, `HW_BOARD`, `HW_HOST`, `HW_SERIAL`, `HW_SECONDS`, `HW_SERVICE`, `HW_ARGS`):

```bash
make hw-check    # validate board wiring and ELF image segments/entry/headers
make hw-load     # load image onto target via OpenOCD
make hw-smoke    # load image and verify tick rate against wall clock
make hw-trace    # read DLT ringbuffer frames from running target via OpenOCD + dlt_codec.py
make hw-rpc      # send a DLT RPC command and read the response via OpenOCD + dlt_codec.py
```

For lab board manifests (`boards/*.toml`), reusable OpenOCD quirk/boot configs (`openocd/*.cfg`), and direct `openocd`, `gdb-multiarch`, `readelf`, `nm`, and `stty` recipes across `lab-host-01` and `lab-host-02`, see [`../embedded-control/AGENTS.md`](../embedded-control/AGENTS.md).
