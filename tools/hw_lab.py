"""Lab board discovery, OpenOCD loading, tick smoke check and SRAM DLT orchestration."""

from __future__ import annotations

import argparse
import re
import subprocess
import sys
import tomllib
from dataclasses import dataclass
from pathlib import Path

import dlt_codec

NM_TOOLS = {
    "rp2040": "arm-none-eabi-nm",
    "rp2350": "arm-none-eabi-nm",
    "esp32c6": "riscv64-unknown-elf-nm",
}
NO_PORTS = "-c 'gdb_port disabled; tcl_port disabled; telnet_port disabled'"
SRAM_WATCHDOG = {"rp2040": "0x4005b000", "rp2350": "0x400db000"}
TICK_LINE = re.compile(r"^TICK([01])=(-?\d+)\s*$", re.MULTILINE)
EMPTY_FLAGS = ("--board", "--cache", "--variant", "--host", "--serial", "--nm")
DEFAULT_FLAGS = {
    "--control": "../embedded-control",
    "--family": "rp2040",
    "--memory": "sram",
    "--build": "build",
}


@dataclass(frozen=True)
class LabTarget:
    family: str
    memory: str
    control_dir: Path
    image_path: Path
    host: str
    serial: str
    nm_tool: str


def _load_board(path: Path) -> dict:
    raw = path.read_text(encoding="utf-8") if path.is_file() else ""
    return tomllib.loads(raw).get("board", {}) if raw else {}


def _matches_board(row: dict, family: str, filters: tuple[tuple[str, str], ...]) -> bool:
    return row.get("family") == family and all(
        not want or row.get(k) == want for k, want in filters
    )


def resolve_host_and_serial(
    board_path: Path,
    control_dir: Path,
    family: str,
    cache_file: str = "",
    variant: str = "",
    host: str = "",
    serial: str = "",
) -> tuple[str, str]:
    """Resolve target SSH host and debug probe serial from cache or overrides."""
    board = _load_board(board_path)
    want_family = str(board.get("family", family))
    want_variant = variant or ("" if serial else str(board.get("variant", "")))
    paths = [Path(cache_file)] if cache_file else sorted(control_dir.glob("boards/*.toml"))
    filters = (("variant", want_variant), ("host", host), ("probe_serial", serial))
    hits = [r for p in paths if _matches_board(r := _load_board(p), want_family, filters)]
    hits.sort(key=lambda row: str(row.get("measured_at", "")), reverse=True)
    picked = hits[0] if hits else {}
    resolved_host = str(picked.get("host", "")) or host
    resolved_serial = str(picked.get("probe_serial", "")) or serial
    if not (resolved_host and resolved_serial):
        raise ValueError(f"missing cached board for {family}; check {control_dir}/boards")
    return resolved_host, resolved_serial


def find_symbol_address(nm_tool: str, image_path: Path, symbol_name: str) -> int:
    """Look up a symbol's hexadecimal address in image_path via cross nm."""
    run = subprocess.run([nm_tool, str(image_path)], capture_output=True, text=True, check=False)
    if run.returncode != 0:
        raise ValueError(f"{nm_tool} failed on {image_path}: {run.stderr.strip()}")
    for line in run.stdout.splitlines():
        parts = line.split()
        if len(parts) >= 3 and parts[2] == symbol_name:
            return int(parts[0], 16)
    raise ValueError(f"missing symbol {symbol_name} in {image_path}")


def openocd_command(target: LabTarget) -> str:
    """Build the flock-wrapped OpenOCD base command for target."""
    flock = f"flock -w 10 '/tmp/probe-{target.serial}.lock'"
    rp = (
        f"{NO_PORTS} -c 'adapter serial {target.serial}' -f interface/cmsis-dap.cfg "
        "-c 'transport select swd' -c 'set USE_CORE 0'"
    )
    quirks = f"{target.control_dir}/openocd/esp32c6-quirks.cfg"
    commands = {
        "rp2040": f"{flock} openocd {rp} -c 'adapter speed 5000' -f target/rp2040.cfg",
        "rp2350": f"{flock} openocd-rpi {rp} -f target/rp2350.cfg -c 'adapter speed 5000'",
        "esp32c6": (
            f"{flock} openocd-esp32 {NO_PORTS} -c 'adapter serial {target.serial}' "
            f'-f board/esp32c6-builtin.cfg -c "$(cat "{quirks}")"'
        ),
    }
    if target.family not in commands:
        raise ValueError(f"unsupported family '{target.family}'")
    return commands[target.family]


def load_arguments(target: LabTarget) -> str:
    """Build OpenOCD flash or SRAM boot arguments for target."""
    if target.memory == "sram" and target.family == "esp32c6":
        return "-c 'init; sram_boot_esp32c6 image.elf 0x40800000; shutdown'"
    if target.memory == "sram" and target.family in SRAM_WATCHDOG:
        boot_config = f"{target.control_dir}/openocd/cortex-m-sram.cfg"
        watchdog = SRAM_WATCHDOG[target.family]
        return (
            f'-c "$(cat "{boot_config}")" '
            f"-c 'init; sram_boot_cortex_m image.elf 0x20000000 {watchdog}; shutdown'"
        )
    if target.memory == "flash" and target.family in SRAM_WATCHDOG:
        return "-c 'program image.elf verify reset exit'"
    raise ValueError(f"unsupported memory '{target.memory}' for family '{target.family}'")


def _run_ssh(host: str, remote_command: str, payload: bytes | None = None) -> str:
    run = subprocess.run(
        ["ssh", host, remote_command], input=payload, capture_output=True, check=False
    )
    output = (run.stdout + run.stderr).decode("utf-8", errors="replace")
    if run.returncode != 0:
        raise ValueError(f"ssh command failed ({run.returncode}): {output.strip()}")
    return output


def _openocd_session(target: LabTarget, *steps: str) -> str:
    framed = ("init", "halt", *steps, "shutdown")
    return _run_ssh(
        target.host, " ".join([openocd_command(target), *(f"-c '{s}'" for s in framed)])
    )


def check_smoke_output(openocd_output: str, seconds: int) -> tuple[float, int, int]:
    """Parse TICK0/TICK1 samples from OpenOCD output and compute tick rate."""
    samples = {int(slot): int(ticks) for slot, ticks in TICK_LINE.findall(openocd_output)}
    if 0 not in samples or 1 not in samples or seconds <= 0:
        raise ValueError("missing TICK0/TICK1 samples or invalid smoke duration")
    t0, t1 = samples[0], samples[1]
    return (t1 - t0) / (seconds * 1000.0), t0, t1


def run_load(target: LabTarget) -> int:
    remote = (
        'd=$(mktemp -d) && trap \'rm -rf "$d"\' EXIT && cd "$d" && cat > image.elf && '
        f"{openocd_command(target)} {load_arguments(target)}"
    )
    _run_ssh(target.host, remote, payload=target.image_path.read_bytes())
    return 0


def run_smoke(target: LabTarget, seconds: int) -> int:
    addr = find_symbol_address(target.nm_tool, target.image_path, "tick_ms")
    expr = f"[expr {{[read_memory 0x{addr:08x} 32 1]}}]"
    script = f"echo TICK0={expr}; resume; sleep {seconds * 1000}; halt; echo TICK1={expr}; resume"
    rate, t0, t1 = check_smoke_output(_openocd_session(target, script), seconds)
    print(f"rate={rate:.3f}x (t0={t0}, t1={t1})")
    return 0 if 0.9 <= rate <= 1.1 else 1


def run_trace(target: LabTarget) -> int:
    base = find_symbol_address(target.nm_tool, target.image_path, "trace_ringbuffer")
    output = _openocd_session(target, f"mdw 0x{base:08x} {dlt_codec.RING_TOTAL_WORDS}", "resume")
    words = dlt_codec.read_mdw_words(output, base, dlt_codec.RING_TOTAL_WORDS)
    sys.stdout.write(
        dlt_codec.render_trace_toml(ring := dlt_codec.unpack_ringbuffer(words), ring.packets)
    )
    return 0


def run_rpc(target: LabTarget, service: str, arguments: tuple[int, ...]) -> int:
    rpc_base = find_symbol_address(target.nm_tool, target.image_path, "rpc_ringbuffer")
    trace_base = find_symbol_address(target.nm_tool, target.image_path, "trace_ringbuffer")
    snap = _openocd_session(
        target, f"mdw 0x{rpc_base:08x} {dlt_codec.RING_HEADER_WORDS}", f"mdw 0x{trace_base:08x} 2"
    )
    previous_writes = dlt_codec.read_mdw_words(snap, trace_base, 1)[0]
    header = dlt_codec.read_mdw_words(snap, rpc_base, dlt_codec.RING_HEADER_WORDS)
    service_id = dlt_codec.parse_service_id(service)
    writes = dlt_codec.plan_ringbuffer_push(
        header, dlt_codec.encode_packet(service_id, arguments), rpc_base
    )
    mww = "; ".join(f"mww 0x{addr:08x} 0x{word:08x}" for addr, word in writes)
    script = (
        f"{mww}; resume; sleep 50; halt; "
        f"mdw 0x{trace_base:08x} {dlt_codec.RING_TOTAL_WORDS}; resume"
    )
    after = dlt_codec.read_mdw_words(
        _openocd_session(target, script), trace_base, dlt_codec.RING_TOTAL_WORDS
    )
    return dlt_codec.check_rpc_ring(dlt_codec.unpack_ringbuffer(after), service_id, previous_writes)


def _build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="hw_lab", description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    for name in ("load", "smoke", "trace", "rpc"):
        entry = commands.add_parser(name)
        for flag, default_value in (*DEFAULT_FLAGS.items(), *((f, "") for f in EMPTY_FLAGS)):
            entry.add_argument(flag, default=default_value)
        if name == "smoke":
            entry.add_argument("--seconds", type=int, default=5)
        if name == "rpc":
            entry.add_argument("--service", default="switch-mode")
            entry.add_argument("--args", nargs="*", type=int, default=())
    return parser


def _build_target(args: argparse.Namespace) -> LabTarget:
    board_path, control_dir = Path(args.board or f"board/{args.family}.toml"), Path(args.control)
    host, serial = resolve_host_and_serial(
        board_path, control_dir, args.family, args.cache, args.variant, args.host, args.serial
    )
    if not (nm_tool := args.nm or NM_TOOLS.get(args.family, "")):
        raise ValueError(f"unsupported family '{args.family}'")
    image = Path(args.build) / args.family / args.memory / "firmware.elf"
    return LabTarget(args.family, args.memory, control_dir, image, host, serial, nm_tool)


def main(argv: list[str] | None = None) -> int:
    try:
        args = _build_parser().parse_args(argv)
        target = _build_target(args)
        if args.command == "load":
            return run_load(target)
        if args.command == "smoke":
            return run_smoke(target, args.seconds)
        if args.command == "trace":
            return run_trace(target)
        return run_rpc(target, args.service, tuple(args.args))
    except (OSError, ValueError) as error:
        print(f"[ERR_LAB] {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
