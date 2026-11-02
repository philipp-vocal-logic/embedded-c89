"""Good, edge and failure tests for tools/hw_smoke.py (offline: fake runner, clock, sleep)."""

from __future__ import annotations

import importlib
from pathlib import Path

import pytest
from trace_check import trace

# Imported by name so the import block sorts the same before and after tools/hw_smoke.py exists.
hw_smoke = importlib.import_module("hw_smoke")

BOARD = """[board]
name = "PROBE00000000002"
family = "rp2040"
probe_serial = "PROBE00000000002"
"""

NM_OUTPUT = """20000000 T rp2040_vector_table
200006d8 b tick_last_us
200006d0 b tick_ms
"""

SNAPSHOT = """[provenance]
execution_source = "REAL_HARDWARE"
host = "lab-host-01"
probe_serial = "PROBE00000000002"
family = "rp2040"

[registers]
pc = "0x20000188"
sp = "0x2003ffe0"

[[memory_words]]
address = "0x200006d0"
word = "0x{word:08x}"
"""


class FakeLab:
    """Answers nm and hw-eval debug commands; ticks and clock values are scripted."""

    def __init__(self, ticks: list[int], clock: list[float], nm_output: str = NM_OUTPUT):
        self.ticks = list(ticks)
        self.clock_values = list(clock)
        self.nm_output = nm_output
        self.commands: list[list[str]] = []
        self.sleeps: list[float] = []

    def run(self, argv: list[str]) -> str:
        self.commands.append(argv)
        if "hw-eval" in argv:
            return SNAPSHOT.format(word=self.ticks.pop(0))
        return self.nm_output

    def clock(self) -> float:
        return self.clock_values.pop(0)

    def sleep(self, seconds: float) -> None:
        self.sleeps.append(seconds)


def _board(tmp_path: Path, text: str = BOARD) -> Path:
    path = tmp_path / "board.toml"
    path.write_text(text, encoding="utf-8")
    return path


def _run(tmp_path: Path, lab: FakeLab, *extra: str, board: str = BOARD) -> int:
    argv = [
        "--board",
        str(_board(tmp_path, board)),
        "--host",
        "lab-host-01",
        "--image",
        "build/rp2040/sram/firmware.elf",
        "--seconds",
        "10",
        *extra,
    ]
    return hw_smoke.main(argv, runner=lab.run, clock=lab.clock, sleep=lab.sleep)


@trace("REQ-SMOKE")
def test_wall_clock_rate_passes_silently(tmp_path, capsys):
    # Samples at wall-clock midpoints 1.0 s and 12.0 s; the tick advanced 11000 ms.
    lab = FakeLab(ticks=[5000, 16000], clock=[0.5, 1.5, 11.5, 12.5])
    assert _run(tmp_path, lab) == 0
    assert capsys.readouterr().out == ""
    assert lab.sleeps == [10.0]
    debug = [command for command in lab.commands if "hw-eval" in command]
    assert len(debug) == 2
    assert debug[0][debug[0].index("--read-address") + 1] == "0x200006d0"
    assert debug[0][debug[0].index("--probe-serial") + 1] == "PROBE00000000002"
    assert debug[0][debug[0].index("--family") + 1] == "rp2040"
    assert debug[0][debug[0].index("--host") + 1] == "lab-host-01"


@trace("REQ-SMOKE")
def test_tick_wrap_between_samples_passes(tmp_path):
    lab = FakeLab(ticks=[0xFFFFFF00, 0x00000E10], clock=[0.0, 0.0, 4.0, 4.0])
    assert _run(tmp_path, lab) == 0


@trace("REQ-SMOKE")
def test_rate_inside_tolerance_passes(tmp_path):
    lab = FakeLab(ticks=[0, 10900], clock=[0.0, 0.0, 10.0, 10.0])
    assert _run(tmp_path, lab, "--tolerance", "0.1") == 0


@trace("REQ-SMOKE")
def test_slow_tick_fails_with_rate_violation(tmp_path, capsys):
    # Measured on the RP2040 running from the ring oscillator: 2149 ms in 4.85 s.
    lab = FakeLab(ticks=[2513, 4662], clock=[0.0, 0.0, 4.85, 4.85])
    assert _run(tmp_path, lab) == 1
    out = capsys.readouterr().out
    assert "[ERR_RATE]" in out
    assert "0.44" in out


@trace("REQ-SMOKE")
def test_stalled_tick_fails(tmp_path, capsys):
    lab = FakeLab(ticks=[700, 700], clock=[0.0, 0.0, 10.0, 10.0])
    assert _run(tmp_path, lab) == 1
    assert "[ERR_RATE]" in capsys.readouterr().out


@trace("REQ-SMOKE")
def test_missing_symbol_is_a_config_error(tmp_path, capsys):
    lab = FakeLab(ticks=[], clock=[], nm_output="20000000 T rp2040_vector_table\n")
    assert _run(tmp_path, lab) == 2
    assert "[ERR_CONFIG]" in capsys.readouterr().err


@trace("REQ-SMOKE")
def test_board_without_probe_serial_is_a_config_error(tmp_path, capsys):
    board = '[board]\nname = "x"\nfamily = "rp2040"\n'
    assert _run(tmp_path, FakeLab(ticks=[], clock=[]), board=board) == 2
    assert "[ERR_CONFIG]" in capsys.readouterr().err


@trace("REQ-SMOKE")
def test_failing_debug_read_is_a_probe_error(tmp_path, capsys):
    def failing(argv: list[str]) -> str:
        if "hw-eval" in argv:
            raise hw_smoke.ProbeError("remote command exited 2: no target")
        return NM_OUTPUT

    lab = FakeLab(ticks=[], clock=[0.0, 0.0])
    argv = ["--board", str(_board(tmp_path)), "--host", "lab-host-01", "--image", "x.elf"]
    code = hw_smoke.main(argv, runner=failing, clock=lab.clock, sleep=lab.sleep)
    assert code == 2
    assert "[ERR_PROBE]" in capsys.readouterr().err


@trace("REQ-SMOKE")
@pytest.mark.parametrize("seconds", ["0", "-1"])
def test_non_positive_interval_is_rejected(tmp_path, seconds):
    with pytest.raises(SystemExit):
        _run(tmp_path, FakeLab(ticks=[], clock=[]), "--seconds", seconds)


@trace("REQ-PORT")
def test_esp32c6_board_selects_riscv_nm_by_default(tmp_path):
    board = '[board]\nname = "c6"\nfamily = "esp32c6"\nprobe_serial = "02:00:00:00:00:02"\n'
    lab = FakeLab(ticks=[1000, 11000], clock=[0.0, 0.0, 10.0, 10.0])
    assert _run(tmp_path, lab, board=board) == 0
    assert "riscv32-esp-elf-nm" in lab.commands[0][0]
