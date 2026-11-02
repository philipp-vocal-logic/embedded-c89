"""Hardware smoke test: the tick counter must advance at wall-clock rate on the board.

The image must already be running (make hw-smoke runs hw-load first). The tool
reads the tick symbol address from the image with nm, reads that word twice via
hardware-evaluator (hw-eval debug) and compares the tick delta with the
wall-clock delta between the two reads. A wrong reference clock shows up as a
rate far from 1.0; a stalled or crashed image shows up as rate 0.

Exit codes: 0 ok, 1 rate violation (stdout), 2 config or probe error (stderr).
"""

from __future__ import annotations

import argparse
import re
import subprocess
import sys
import time
import tomllib
from dataclasses import dataclass
from pathlib import Path

TICK_MODULUS = 1 << 32
REAL_HARDWARE = "REAL_HARDWARE"
NM_LINE = re.compile(r"^([0-9a-fA-F]{8})\s+[bBdD]\s+(\S+)$", re.MULTILINE)
TOKEN = re.compile(r"[A-Za-z0-9][A-Za-z0-9._:@-]*\Z")


class ProbeError(RuntimeError):
    """Raised when a lab command (nm, SSH, OpenOCD) fails or returns no reading."""


@dataclass(frozen=True)
class Board:
    family: str
    probe_serial: str


@dataclass(frozen=True)
class Sample:
    wall_seconds: float
    tick_ms: int


def run_command(argv: list[str]) -> str:
    """Run argv and return stdout, raising ProbeError on a start failure or non-zero exit."""
    try:
        completed = subprocess.run(argv, capture_output=True, text=True, check=False, timeout=60)
    except (OSError, subprocess.TimeoutExpired) as error:
        raise ProbeError(f"{argv[0]} failed to run: {error}") from error
    if completed.returncode != 0:
        lines = (completed.stderr or completed.stdout).strip().splitlines()
        detail = lines[-1] if lines else "no output"
        raise ProbeError(f"{argv[0]} exited {completed.returncode}: {detail}")
    return completed.stdout


def load_board(path: Path) -> Board:
    """Read [board].family and [board].probe_serial from a hardware-evaluator board file."""
    with path.open("rb") as handle:
        table = tomllib.load(handle).get("board")
    if not isinstance(table, dict):
        raise ValueError("missing [board] table")
    for key in ("family", "probe_serial"):
        field = table.get(key)
        if not isinstance(field, str) or TOKEN.match(field) is None:
            raise ValueError(f"[board].{key} must be a token string")
    return Board(table["family"], table["probe_serial"])


def symbol_address(nm_output: str, symbol: str) -> int:
    """Return the address of a data or bss symbol that occurs exactly once in nm output."""
    found = [int(address, 16) for address, name in NM_LINE.findall(nm_output) if name == symbol]
    if len(found) != 1:
        raise ValueError(f"symbol '{symbol}' found {len(found)} times in the image, expected 1")
    return found[0]


def parse_word(snapshot: str) -> int:
    """Return the first memory word of a REAL_HARDWARE hw-eval debug snapshot."""
    document = tomllib.loads(snapshot)
    source = document.get("provenance", {}).get("execution_source")
    if source != REAL_HARDWARE:
        raise ProbeError(f"debug snapshot execution_source is {source!r}, need {REAL_HARDWARE}")
    words = document.get("memory_words")
    if not isinstance(words, list) or not words:
        raise ProbeError("debug snapshot has no memory_words")
    return int(words[0]["word"], 16)


def read_sample(runner, clock, debug_command: list[str]) -> Sample:
    """Read the tick word once; the wall time is the midpoint of the debugger round trip."""
    before = clock()
    snapshot = runner(debug_command)
    after = clock()
    return Sample((before + after) / 2.0, parse_word(snapshot))


def tick_rate(first: Sample, second: Sample) -> float:
    """Return tick milliseconds per wall-clock millisecond, tolerating one counter wrap."""
    wall_seconds = second.wall_seconds - first.wall_seconds
    if wall_seconds <= 0.0:
        raise ValueError("wall clock did not advance between the two samples")
    ticks = (second.tick_ms - first.tick_ms) % TICK_MODULUS
    return ticks / (wall_seconds * 1000.0)


def _positive_float(text: str) -> float:
    number = float(text)
    if number <= 0.0:
        raise argparse.ArgumentTypeError(f"must be > 0: {text}")
    return number


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description="Check the board tick rate against wall time.")
    parser.add_argument("--board", required=True, type=Path, help="hardware-evaluator board TOML")
    parser.add_argument("--host", required=True, help="SSH host with the probe attached")
    parser.add_argument("--image", required=True, type=Path, help="running ELF image")
    parser.add_argument("--seconds", type=_positive_float, default=10.0, help="sample interval")
    parser.add_argument("--tolerance", type=_positive_float, default=0.1, help="allowed |rate-1|")
    parser.add_argument("--symbol", default="tick_ms", help="tick counter symbol in the image")
    parser.add_argument("--nm", default=None, help="nm for the image architecture")
    parser.add_argument("--evaluator", default="../hardware-evaluator", help="hw-eval project")
    return parser


def default_nm(family: str) -> str:
    """Return the default nm binary for the board family."""
    if family == "esp32c6":
        root = Path.home() / ".espressif" / "tools" / "riscv32-esp-elf"
        matches = sorted(root.glob("*/riscv32-esp-elf/bin/riscv32-esp-elf-nm"))
        return str(matches[-1]) if matches else "riscv32-esp-elf-nm"
    return "arm-none-eabi-nm"


def _debug_command(args: argparse.Namespace, board: Board, address: int) -> list[str]:
    return [
        *("uv", "run", "-q", "--project", args.evaluator, "hw-eval", "debug"),
        *("--host", args.host, "--probe-serial", board.probe_serial, "--family", board.family),
        *("--read-address", f"0x{address:08x}", "--word-count", "1"),
    ]


def _measure(args: argparse.Namespace, runner, clock, sleep) -> float:
    board = load_board(args.board)
    nm_binary = args.nm or default_nm(board.family)
    address = symbol_address(runner([nm_binary, str(args.image)]), args.symbol)
    command = _debug_command(args, board, address)
    first = read_sample(runner, clock, command)
    sleep(args.seconds)
    return tick_rate(first, read_sample(runner, clock, command))


def main(argv=None, runner=run_command, clock=time.monotonic, sleep=time.sleep) -> int:
    """Run the smoke test and return 0 (ok), 1 (rate violation) or 2 (config/probe error)."""
    args = build_parser().parse_args(argv)
    try:
        rate = _measure(args, runner, clock, sleep)
    except ProbeError as error:
        print(f"{args.board} [ERR_PROBE]: {error}", file=sys.stderr)
        return 2
    except (OSError, ValueError) as error:
        print(f"{args.board} [ERR_CONFIG]: {error}", file=sys.stderr)
        return 2
    if abs(rate - 1.0) > args.tolerance:
        allowed = f"1 +/- {args.tolerance}"
        print(f"{args.image} [ERR_RATE]: tick runs at {rate:.2f}x wall clock, allowed {allowed}")
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
