"""Good, edge and failure tests for tools/hw_lab.py."""

from __future__ import annotations

import subprocess
import tomllib
from pathlib import Path

import pytest

import dlt_codec
import hw_lab


def _build_mdw_dump(base_address: int, words: list[int]) -> str:
    lines = []
    for index in range(0, len(words), 8):
        chunk = " ".join(f"{word & 0xFFFFFFFF:08x}" for word in words[index : index + 8])
        lines.append(f"0x{base_address + 4 * index:08x}: {chunk}")
    return "\n".join(lines) + "\n"


def _write_cache_entry(directory: Path, filename: str, body: str) -> Path:
    directory.mkdir(parents=True, exist_ok=True)
    path = directory / filename
    path.write_text(body, encoding="utf-8")
    return path


def test_resolve_host_and_serial_picks_latest_matching_board(tmp_path):
    board = _write_cache_entry(
        tmp_path,
        "board.toml",
        '[board]\nname = "pico"\nfamily = "rp2040"\nvariant = "rp2040_pico"\n',
    )
    control_dir = tmp_path / "control"
    _write_cache_entry(
        control_dir / "boards",
        "older.toml",
        '[board]\nfamily = "rp2040"\nvariant = "rp2040_pico"\n'
        'host = "lab-old"\nprobe_serial = "SER_OLD"\nmeasured_at = "2026-01-01"\n',
    )
    _write_cache_entry(
        control_dir / "boards",
        "newer.toml",
        '[board]\nfamily = "rp2040"\nvariant = "rp2040_pico"\n'
        'host = "lab-new"\nprobe_serial = "SER_NEW"\nmeasured_at = "2026-06-01"\n',
    )
    host, serial = hw_lab.resolve_host_and_serial(board, control_dir, "rp2040")
    assert (host, serial) == ("lab-new", "SER_NEW")

    # Explicit serial relaxes variant filter when selecting across cached probes
    other = _write_cache_entry(
        control_dir / "boards",
        "pico_w.toml",
        '[board]\nfamily = "rp2040"\nvariant = "rp2040_pico_w"\n'
        'host = "lab-w"\nprobe_serial = "SER_W"\nmeasured_at = "2026-02-01"\n',
    )
    host_w, serial_w = hw_lab.resolve_host_and_serial(
        board, control_dir, "rp2040", cache_file=str(other), serial="SER_W"
    )
    assert (host_w, serial_w) == ("lab-w", "SER_W")


def test_resolve_host_and_serial_rejects_missing_board(tmp_path):
    with pytest.raises(ValueError, match="missing cached board"):
        hw_lab.resolve_host_and_serial(tmp_path / "none.toml", tmp_path / "empty", "rp2350")


def test_openocd_and_load_commands_cover_all_families(tmp_path):
    for family, expected_bin, expected_boot in (
        ("rp2040", "openocd ", "0x4005b000"),
        ("rp2350", "openocd-rpi ", "0x400db000"),
        ("esp32c6", "openocd-esp32 ", "sram_boot_esp32c6 image.elf 0x40800000"),
    ):
        target = hw_lab.LabTarget(
            family, "sram", tmp_path, tmp_path / "firmware.elf", "lab-01", "PROBE1", "nm"
        )
        assert expected_bin in hw_lab.openocd_command(target)
        assert expected_boot in hw_lab.load_arguments(target)

    flash_target = hw_lab.LabTarget(
        "rp2350", "flash", tmp_path, tmp_path / "firmware.elf", "lab-01", "PROBE1", "nm"
    )
    assert "program image.elf verify reset exit" in hw_lab.load_arguments(flash_target)

    esp_flash = hw_lab.LabTarget(
        "esp32c6", "flash", tmp_path, tmp_path / "firmware.elf", "lab-01", "PROBE1", "nm"
    )
    with pytest.raises(ValueError, match="unsupported memory"):
        hw_lab.load_arguments(esp_flash)


def test_cli_load_and_smoke_rate_bounds(tmp_path, monkeypatch, capsys):
    image = tmp_path / "rp2040" / "sram" / "firmware.elf"
    image.parent.mkdir(parents=True)
    image.write_bytes(b"\x7fELF")
    calls: list[list[str]] = []

    def fake_run(command, **kwargs):
        calls.append(list(command))
        if command[0] == "arm-none-eabi-nm":
            return subprocess.CompletedProcess(command, 0, stdout="20000100 B tick_ms\n", stderr="")
        return subprocess.CompletedProcess(
            command, 0, stdout=b"TICK0=1000\nTICK1=6010\n", stderr=b""
        )

    monkeypatch.setattr(subprocess, "run", fake_run)
    common = ["--build", str(tmp_path), "--host", "lab-01", "--serial", "S1"]
    assert hw_lab.main(["load", *common]) == 0
    assert hw_lab.main(["smoke", *common, "--seconds", "5"]) == 0
    assert "rate=1.002x (t0=1000, t1=6010)" in capsys.readouterr().out
    assert any(cmd[0] == "ssh" for cmd in calls)

    monkeypatch.setattr(
        subprocess,
        "run",
        lambda cmd, **kw: subprocess.CompletedProcess(
            cmd,
            0,
            stdout="20000100 B tick_ms\n" if cmd[0] != "ssh" else b"TICK0=1000\nTICK1=2000\n",
            stderr="" if cmd[0] != "ssh" else b"",
        ),
    )
    assert hw_lab.main(["smoke", *common, "--seconds", "5"]) == 1


def test_cli_trace_and_rpc_roundtrip_over_mocked_ssh(tmp_path, monkeypatch, capsys):
    image = tmp_path / "rp2040" / "sram" / "firmware.elf"
    image.parent.mkdir(parents=True)
    image.write_bytes(b"\x7fELF")
    rpc_base, trace_base = 0x20001000, 0x20002000
    rpc_words = [0] * dlt_codec.RING_TOTAL_WORDS
    rpc_words[2] = 4
    trace_words = [0] * dlt_codec.RING_TOTAL_WORDS
    trace_words[2] = 4
    response = dlt_codec.encode_packet(dlt_codec.RPC_RESPONSE_ID, (0, 1), counter=1)
    for address, word in dlt_codec.plan_ringbuffer_push(trace_words[:11], response, trace_base):
        trace_words[(address - trace_base) // 4] = word

    ssh_step = {"count": 0}

    def fake_run(command, **kwargs):
        if command[0] != "ssh":
            nm_out = f"{rpc_base:08x} B rpc_ringbuffer\n{trace_base:08x} B trace_ringbuffer\n"
            return subprocess.CompletedProcess(command, 0, stdout=nm_out, stderr="")
        ssh_step["count"] += 1
        if ssh_step["count"] == 2:
            snap = _build_mdw_dump(rpc_base, rpc_words[:11]) + _build_mdw_dump(trace_base, [0, 0])
            return subprocess.CompletedProcess(command, 0, stdout=snap.encode(), stderr=b"")
        dump = _build_mdw_dump(trace_base, trace_words)
        return subprocess.CompletedProcess(command, 0, stdout=dump.encode(), stderr=b"")

    monkeypatch.setattr(subprocess, "run", fake_run)
    common = ["--build", str(tmp_path), "--host", "lab-01", "--serial", "S1"]
    assert hw_lab.main(["trace", *common]) == 0
    parsed_trace = tomllib.loads(capsys.readouterr().out)
    assert parsed_trace["ringbuffer"]["write_count"] == 1

    assert hw_lab.main(["rpc", *common, "--service", "switch-mode", "--args", "1"]) == 0
    parsed_rpc = tomllib.loads(capsys.readouterr().out)
    assert parsed_rpc["rpc"]["status"] == 0 and parsed_rpc["rpc"]["detail"] == 1


def test_cli_reports_symbol_and_ssh_failures(tmp_path, monkeypatch, capsys):
    image = tmp_path / "rp2040" / "sram" / "firmware.elf"
    image.parent.mkdir(parents=True)
    image.write_bytes(b"\x7fELF")
    monkeypatch.setattr(
        subprocess,
        "run",
        lambda cmd, **kw: subprocess.CompletedProcess(cmd, 0, stdout="", stderr=""),
    )
    code = hw_lab.main(["trace", "--build", str(tmp_path), "--host", "h", "--serial", "s"])
    assert code == 2
    assert "[ERR_LAB] missing symbol trace_ringbuffer" in capsys.readouterr().err
