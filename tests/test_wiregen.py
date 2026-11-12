"""Good, edge and failure tests for tools/wiregen.py."""

from __future__ import annotations

import shutil
from pathlib import Path

import pytest

import wiregen

REPO = Path(__file__).resolve().parents[1]

MINIMAL = """[board]
name = "min"

[[signals]]
name = "LED"
pin = 29
dir = "out"
active = "low"

[[tasks]]
name = "heartbeat"
period_ms = 1
offset_ms = 0
"""


def _write_board(root: Path, text: str) -> None:
    (root / "board").mkdir(parents=True, exist_ok=True)
    (root / "board" / "rp2040.toml").write_text(text, encoding="utf-8")


def _run(root: Path, *extra: str) -> int:
    return wiregen.main(["--root", str(root), *extra])


def test_committed_outputs_match_board():
    assert _run(REPO, "--check") == 0


def test_generate_then_check_roundtrip(tmp_path):
    shutil.copytree(REPO / "board", tmp_path / "board")
    assert _run(tmp_path) == 0
    header = (tmp_path / wiregen.HEADER_PATH).read_text(encoding="utf-8")
    source = (tmp_path / wiregen.SOURCE_PATH).read_text(encoding="utf-8")
    assert "extern const hal_signal WIRING_LED_STATUS;" in header
    assert "{25U, HAL_DIR_OUT, HAL_PULL_NONE, HAL_TRUE}" in source
    assert "{10U, 1U, &app_button_run}" in source
    assert _run(tmp_path, "--check") == 0


def test_minimal_board_edge_values(tmp_path):
    _write_board(tmp_path, MINIMAL)
    assert _run(tmp_path) == 0
    source = (tmp_path / wiregen.SOURCE_PATH).read_text(encoding="utf-8")
    assert "{29U, HAL_DIR_OUT, HAL_PULL_NONE, HAL_FALSE}" in source
    assert "{1U, 0U, &app_heartbeat_run}" in source


def test_check_detects_drift(tmp_path, capsys):
    _write_board(tmp_path, MINIMAL)
    assert _run(tmp_path) == 0
    (tmp_path / wiregen.SOURCE_PATH).write_text("/* edited */\n", encoding="utf-8")
    assert _run(tmp_path, "--check") == 1
    assert f"{wiregen.SOURCE_PATH}: out of date" in capsys.readouterr().out


def test_esp32c6_pin_30_and_family_board_generation(tmp_path):
    board_text = MINIMAL.replace(
        'name = "min"',
        'name = "c6"\nfamily = "esp32c6"',
    ).replace("pin = 29", "pin = 30")
    _write_board(tmp_path, board_text)
    assert _run(tmp_path) == 0
    assert "{30U, HAL_DIR_OUT, HAL_PULL_NONE, HAL_FALSE}" in (
        tmp_path / wiregen.SOURCE_PATH
    ).read_text(encoding="utf-8")

    out_root = tmp_path / "build" / "esp32c6"
    assert _run(out_root, "--board", str(REPO / "board" / "esp32c6.toml")) == 0
    esp_source = (out_root / wiregen.SOURCE_PATH).read_text(encoding="utf-8")
    assert "{8U, HAL_DIR_OUT, HAL_PULL_NONE, HAL_TRUE}" in esp_source
    assert "{15U, HAL_DIR_OUT, HAL_PULL_NONE, HAL_TRUE}" in esp_source
    assert _run(tmp_path / "build" / "rp2350", "--board", str(REPO / "board" / "rp2350.toml")) == 0


@pytest.mark.parametrize(
    ("old", "new", "message"),
    [
        ("pin = 29", "pin = 30", "pin must be an integer 0..29"),
        (
            'name = "min"\n\n[[signals]]\nname = "LED"\npin = 29',
            'name = "min"\nfamily = "esp32c6"\n\n[[signals]]\nname = "LED"\npin = 31',
            "pin must be an integer 0..30",
        ),
        ("pin = 29", "pin = -1", "pin must be an integer 0..29"),
        ("pin = 29", "pin = true", "pin must be an integer 0..29"),
        ('dir = "out"', 'dir = "inout"', "dir must be one of"),
        ('active = "low"', 'active = "on"', "active must be one of"),
        ('active = "low"', 'active = "low"\npull = "up"', "output signal must use pull"),
        ('name = "LED"', 'name = "led"', "name must match"),
        ("pin = 29\n", "pin = 29\ncolour = 1\n", "unknown key 'colour'"),
        ('dir = "out"\n', "", "missing key 'dir'"),
        ("period_ms = 1", "period_ms = 0", "period_ms must be an integer >= 1"),
        ("offset_ms = 0", "offset_ms = 1", "offset_ms must be an integer 0..period_ms-1"),
        ('name = "heartbeat"', 'name = "Heart-beat"', "name must match"),
        ('name = "min"', 'name = ""', "board: name must be a non-empty string"),
        ('name = "min"', 'name = "min"\nfamily = "avr"', "board: family must be one of"),
        ('name = "min"', 'name = "min"\nvariant = "bad variant"', "board: variant"),
        (
            'name = "min"',
            'name = "min"\nfamily = "rp2040"\nvariant = "rp2350_pico2_w"',
            "board: variant 'rp2350_pico2_w' requires family 'rp2350'",
        ),
        (
            'name = "min"',
            'name = "min"\nvariant = "rp2040_pico"',
            "signals[0]: pin 29 is reserved on board variant",
        ),
        (
            'name = "min"\n\n[[signals]]\nname = "LED"\npin = 29',
            'name = "min"\nvariant = "rp2040_pico_w"\n\n[[signals]]\nname = "LED"\npin = 25',
            "signals[0]: pin 25 is reserved on board variant",
        ),
        (
            'name = "min"\n\n[[signals]]\nname = "LED"\npin = 29',
            (
                'name = "min"\nfamily = "esp32c6"\nvariant = "esp32c6_qfn40"\n\n'
                '[[signals]]\nname = "LED"\npin = 14'
            ),
            "signals[0]: pin 14 is reserved on board variant",
        ),
        (
            'name = "min"\n\n[[signals]]\nname = "LED"\npin = 29',
            (
                'name = "min"\nfamily = "esp32c6"\nvariant = "esp32c6_fh4"\n\n'
                '[[signals]]\nname = "LED"\npin = 10'
            ),
            "signals[0]: pin 10 is reserved on board variant",
        ),
        (
            'name = "min"\n\n[[signals]]\nname = "LED"\npin = 29',
            (
                'name = "min"\nfamily = "esp32c6"\nvariant = "esp32c6_qfn40"\n\n'
                '[[signals]]\nname = "LED"\npin = 30'
            ),
            "signals[0]: pin 30 is reserved on board variant",
        ),
        (
            'name = "min"',
            'name = "min"\nprobe_serial = "E665"',
            "board: unknown key 'probe_serial'",
        ),
        ('name = "min"', 'name = "min"\nhost = "lab-host-01"', "board: unknown key 'host'"),
        (
            'name = "min"',
            'name = "min"\nuart_device = "/dev/serial/by-id/x"',
            "board: unknown key 'uart_device'",
        ),
        ('name = "min"', 'name = "min"\nvendor = "x"', "board: unknown key 'vendor'"),
    ],
)
def test_rejects_invalid_fields(tmp_path, capsys, old, new, message):
    _write_board(tmp_path, MINIMAL.replace(old, new, 1))
    assert _run(tmp_path) == 1
    assert message in capsys.readouterr().out
    assert not (tmp_path / wiregen.SOURCE_PATH).exists()


def test_rejects_duplicates(tmp_path, capsys):
    signal = MINIMAL.split("[[signals]]")[1].split("[[tasks]]")[0]
    task = MINIMAL.split("[[tasks]]")[1]
    _write_board(tmp_path, MINIMAL + "[[signals]]" + signal + "[[tasks]]" + task)
    assert _run(tmp_path) == 1
    out = capsys.readouterr().out
    assert "signals[1]: duplicate name 'LED'" in out
    assert "signals[1]: duplicate pin 29" in out
    assert "tasks[1]: duplicate name 'heartbeat'" in out


def test_rejects_too_many_tasks_and_missing_sections(tmp_path, capsys):
    tasks = "".join(
        f'[[tasks]]\nname = "t{i}"\nperiod_ms = 10\noffset_ms = 0\n'
        for i in range(wiregen.MAX_TASKS + 1)
    )
    _write_board(tmp_path, '[board]\nname = "x"\n' + tasks)
    assert _run(tmp_path) == 1
    out = capsys.readouterr().out
    assert "signals: at least one [[signals]] entry is required" in out
    assert f"tasks: at most {wiregen.MAX_TASKS} entries allowed" in out


def test_unreadable_config_exits_2(tmp_path, capsys):
    assert _run(tmp_path) == 2
    _write_board(tmp_path, "[board\n")
    assert _run(tmp_path) == 2
    assert "[ERR_CONFIG]" in capsys.readouterr().err
