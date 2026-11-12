"""Good, edge and failure tests for tools/dlt_codec.py."""

from __future__ import annotations

import io
import tomllib

import pytest

import dlt_codec


def _build_mdw_dump(base_address: int, words: list[int]) -> str:
    lines: list[str] = []
    for index in range(0, len(words), 8):
        chunk = " ".join(f"{word & 0xFFFFFFFF:08x}" for word in words[index : index + 8])
        lines.append(f"0x{base_address + 4 * index:08x}: {chunk}")
    return "\n".join(lines) + "\n"


def _empty_ring_words(capacity: int = 4) -> list[int]:
    words = [0] * dlt_codec.RING_TOTAL_WORDS
    words[2] = capacity
    return words


def _apply_writes(base_address: int, words: list[int], writes: tuple[tuple[int, int], ...]) -> None:
    for address, word in writes:
        words[(address - base_address) // 4] = word & 0xFFFFFFFF


def test_encode_and_decode_packet_roundtrip():
    raw = dlt_codec.encode_packet(0x0102, (-7, 42), counter=9, timestamp_ms=123, severity_code=4)
    decoded = dlt_codec.decode_packet(raw)
    assert decoded.counter == 9
    assert decoded.timestamp_ms == 123
    assert decoded.severity == "INFO"
    assert (decoded.ecu_id, decoded.app_id, decoded.context_id) == ("ECU1", "APP1", "STAT")
    assert decoded.message_id == 0x0102
    assert decoded.arguments == (-7, 42)


@pytest.mark.parametrize(
    ("raw", "match"),
    [
        (b"\x00" * 26, "0x35"),
        (b"\x35\x00\x00\x1eECU1\x00\x00\x00\x00\x40\x01APP1STAT\x01\x00\x00\x00\x02\x00", "length"),
        (b"\x35\x00\x00\x1aECU1\x00\x00\x00\x00\x70\x00APP1STAT\x01\x00\x00\x00", "MSIN"),
    ],
)
def test_decode_packet_rejects_malformed_bytes(raw: bytes, match: str):
    with pytest.raises(ValueError, match=match):
        dlt_codec.decode_packet(raw)


def test_uart_frame_stream_resynchronizes_and_honors_limit():
    first = dlt_codec.encode_uart_frame(dlt_codec.encode_packet(0x0101, (1,), counter=1))
    second = dlt_codec.encode_uart_frame(dlt_codec.encode_packet(0x0102, (2,), counter=2))
    stream = b"noise" + first + b"junk" + second
    packets = dlt_codec.parse_uart_stream(stream)
    assert [packet.message_id for packet in packets] == [0x0101, 0x0102]
    limited = dlt_codec.parse_uart_stream(stream, limit=1)
    assert len(limited) == 1 and limited[0].message_id == 0x0101


def test_ringbuffer_push_and_unpack_handle_wrap_and_overwrite():
    base = 0x20001000
    words = _empty_ring_words(capacity=2)
    for step in range(3):
        pkt = dlt_codec.encode_packet(0x0200 + step, (step,), counter=step)
        writes = dlt_codec.plan_ringbuffer_push(words[:11], pkt, base)
        _apply_writes(base, words, writes)
    ring = dlt_codec.unpack_ringbuffer(words)
    assert (ring.write_count, ring.overwrite_count, ring.capacity, ring.count) == (3, 1, 2, 2)
    assert [packet.message_id for packet in ring.packets] == [0x0201, 0x0202]


def test_cli_trace_plan_and_check_rpc(monkeypatch, capsys):
    base = 0x20002000
    words = _empty_ring_words(capacity=4)
    monkeypatch.setattr("sys.stdin", io.StringIO(_build_mdw_dump(base, words[:11])))
    assert (
        dlt_codec.main(["plan-rpc", "--base", hex(base), "--service", "switch-mode", "--args", "1"])
        == 0
    )
    plan_out = capsys.readouterr().out.strip()
    assert plan_out.startswith("mww 0x2000202c")

    resp = dlt_codec.encode_packet(dlt_codec.RPC_RESPONSE_ID, (0, 1), counter=1, timestamp_ms=50)
    _apply_writes(base, words, dlt_codec.plan_ringbuffer_push(words[:11], resp, base))
    dump = _build_mdw_dump(base, words)

    monkeypatch.setattr("sys.stdin", io.StringIO(dump))
    assert dlt_codec.main(["trace-sram", "--base", hex(base)]) == 0
    trace_doc = tomllib.loads(capsys.readouterr().out)
    assert trace_doc["ringbuffer"]["write_count"] == 1
    assert trace_doc["packets"][0]["message_id"] == "0x000003ff"

    monkeypatch.setattr("sys.stdin", io.StringIO(dump))
    assert (
        dlt_codec.main(
            ["check-rpc", "--base", hex(base), "--service", "switch-mode", "--after-writes", "0"]
        )
        == 0
    )
    rpc_doc = tomllib.loads(capsys.readouterr().out)
    assert rpc_doc["rpc"]["status"] == 0 and rpc_doc["rpc"]["detail"] == 1

    # Stale 0x03ff response (no new writes since after_writes=1, or only non-RPC heartbeat since)
    monkeypatch.setattr("sys.stdin", io.StringIO(dump))
    assert (
        dlt_codec.main(
            ["check-rpc", "--base", hex(base), "--service", "switch-mode", "--after-writes", "1"]
        )
        == 2
    )
    assert "[ERR_DLT]" in capsys.readouterr().err

    heartbeat = dlt_codec.encode_packet(0x0102, (1,), counter=2, timestamp_ms=60)
    _apply_writes(base, words, dlt_codec.plan_ringbuffer_push(words[:11], heartbeat, base))
    monkeypatch.setattr("sys.stdin", io.StringIO(_build_mdw_dump(base, words)))
    assert (
        dlt_codec.main(
            ["check-rpc", "--base", hex(base), "--service", "switch-mode", "--after-writes", "1"]
        )
        == 2
    )
    assert "[ERR_DLT]" in capsys.readouterr().err

    error_words = _empty_ring_words(capacity=4)
    bad_resp = dlt_codec.encode_packet(dlt_codec.RPC_RESPONSE_ID, (4, 9), counter=2)
    _apply_writes(
        base, error_words, dlt_codec.plan_ringbuffer_push(error_words[:11], bad_resp, base)
    )
    monkeypatch.setattr("sys.stdin", io.StringIO(_build_mdw_dump(base, error_words)))
    assert dlt_codec.main(["check-rpc", "--base", hex(base), "--service", "set-flag"]) == 1
    assert "[ERR_RPC]" in capsys.readouterr().out
