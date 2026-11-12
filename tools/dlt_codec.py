"""Pure AUTOSAR DLT v1 packet and SRAM ringbuffer codec for OpenOCD and UART streams."""

from __future__ import annotations

import argparse
import re
import sys
from dataclasses import dataclass

SERIAL_MAGIC, HTYP_STANDARD, HEADER_BYTES, MIN_PACKET_BYTES = b"DLS\x01", 0x35, 22, 26
MAX_ARGUMENTS, RPC_RESPONSE_ID, RING_MAX_SLOTS, RING_SLOT_BYTES = 4, 0x03FF, 32, 44
RING_HEADER_WORDS, RING_TOTAL_WORDS, TICKS_PER_MS = 11, 363, 10
DEFAULT_ECU, DEFAULT_APP, DEFAULT_CTX = b"ECU1", b"APP1", b"STAT"
SERVICE_ALIASES = {"switch-mode": 0x0301, "set-flag": 0x0302}
SEVERITY_NAMES = ("", "FATAL", "ERROR", "WARN", "INFO", "DEBUG", "VERBOSE")
MDW_LINE = re.compile(r"^(0x[0-9a-fA-F]{8}):\s+((?:[0-9a-fA-F]{8}\s*)+)", re.MULTILINE)


@dataclass(frozen=True)
class DltPacket:
    counter: int
    timestamp_ms: int
    severity: str
    ecu_id: str
    app_id: str
    context_id: str
    message_id: int
    arguments: tuple[int, ...]


@dataclass(frozen=True)
class RingbufferState:
    write_count: int
    overwrite_count: int
    capacity: int
    count: int
    packets: tuple[DltPacket, ...]


def _u32_le(number: int) -> bytes:
    return (number & 0xFFFFFFFF).to_bytes(4, "little")


def _read_u32_le(raw: bytes, offset: int) -> int:
    return int.from_bytes(raw[offset : offset + 4], "little")


def encode_packet(
    message_id: int,
    arguments: tuple[int, ...] | list[int] = (),
    counter: int = 0,
    timestamp_ms: int = 0,
    severity_code: int = 4,
) -> bytes:
    """Encode an AUTOSAR DLT v1 non-verbose packet matching dlt_logger.c."""
    if len(arguments) > MAX_ARGUMENTS or not 1 <= severity_code < len(SEVERITY_NAMES):
        raise ValueError("invalid DLT argument count or severity code")
    length = HEADER_BYTES + 4 + 4 * len(arguments)
    ticks = (timestamp_ms * TICKS_PER_MS) & 0xFFFFFFFF
    head = bytes((HTYP_STANDARD, counter & 0xFF)) + (length & 0xFFFF).to_bytes(2, "big")
    ext = bytes((severity_code << 4, len(arguments))) + DEFAULT_APP + DEFAULT_CTX
    body = _u32_le(message_id) + b"".join(_u32_le(arg) for arg in arguments)
    return head + DEFAULT_ECU + ticks.to_bytes(4, "big") + ext + body


def encode_uart_frame(packet: bytes) -> bytes:
    return SERIAL_MAGIC + packet


def decode_packet(raw: bytes) -> DltPacket:
    """Decode and validate an AUTOSAR DLT v1 non-verbose packet."""
    if len(raw) < MIN_PACKET_BYTES or raw[0] != HTYP_STANDARD:
        raise ValueError("packet missing standard DLT v1 header (0x35)")
    counter, length = raw[1], int.from_bytes(raw[2:4], "big")
    ticks, msin, argc = int.from_bytes(raw[8:12], "big"), raw[12], raw[13]
    sev, expected = msin >> 4, HEADER_BYTES + 4 + 4 * argc
    if not 1 <= sev < len(SEVERITY_NAMES) or (msin & 0x0F) != 0 or argc > MAX_ARGUMENTS:
        raise ValueError("packet extended header has invalid MSIN or NOAR")
    if length != expected or len(raw) != expected:
        raise ValueError(f"packet length {len(raw)}/LEN {length} != expected {expected}")
    args = tuple(
        int.from_bytes(raw[26 + 4 * i : 30 + 4 * i], "little", signed=True) for i in range(argc)
    )
    tags = [raw[a:b].decode("ascii", errors="replace") for a, b in ((4, 8), (14, 18), (18, 22))]
    return DltPacket(
        counter, ticks // TICKS_PER_MS, SEVERITY_NAMES[sev], *tags, _read_u32_le(raw, 22), args
    )


def parse_uart_stream(stream: bytes, limit: int | None = None) -> tuple[DltPacket, ...]:
    packets, cursor = [], 0
    while (found := stream.find(SERIAL_MAGIC, cursor)) != -1:
        start = found + len(SERIAL_MAGIC)
        length = int.from_bytes(stream[start + 2 : start + 4], "big")
        if start + 4 > len(stream) or start + length > len(stream):
            raise ValueError("truncated UART DLT frame")
        packets.append(decode_packet(stream[start : start + length]))
        cursor = start + length
        if limit is not None and len(packets) >= limit:
            break
    if not packets:
        raise ValueError("no DLT serial frames (DLS\\x01) found in UART stream")
    return tuple(packets)


def _unpack_ring_header(raw: bytes) -> tuple[int, int, int, int, int, int]:
    writes, overwrites = _read_u32_le(raw, 0), _read_u32_le(raw, 4)
    capacity, head, tail, count = raw[8], raw[9], raw[10], raw[11]
    if not (0 < capacity <= RING_MAX_SLOTS and max(head, tail) < capacity and count <= capacity):
        raise ValueError("SRAM dlt_ringbuffer header fields out of bounds")
    return writes, overwrites, capacity, head, tail, count


def unpack_ringbuffer(words: list[int] | tuple[int, ...]) -> RingbufferState:
    """Reconstruct a dlt_ringbuffer and its chronological packets from 363 32-bit words."""
    if len(words) != RING_TOTAL_WORDS:
        raise ValueError(f"expected {RING_TOTAL_WORDS} words, got {len(words)}")
    raw = b"".join(_u32_le(word) for word in words)
    writes, overwrites, capacity, head, _, count = _unpack_ring_header(raw)
    packets: list[DltPacket] = []
    for step in range(count):
        slot = (head + step) % capacity
        length, offset = raw[12 + slot], 44 + slot * RING_SLOT_BYTES
        if not 0 < length <= RING_SLOT_BYTES:
            raise ValueError(f"ringbuffer slot {slot} has invalid length {length}")
        packets.append(decode_packet(raw[offset : offset + length]))
    return RingbufferState(writes, overwrites, capacity, count, tuple(packets))


def plan_ringbuffer_push(
    header_words: list[int] | tuple[int, ...], packet: bytes, base: int
) -> tuple[tuple[int, int], ...]:
    """Compute (address, u32) writes to push packet into an SRAM dlt_ringbuffer."""
    if len(header_words) != RING_HEADER_WORDS or not 0 < len(packet) <= RING_SLOT_BYTES:
        raise ValueError("invalid header_words or packet length for SRAM ringbuffer push")
    raw = bytearray(b"".join(_u32_le(word) for word in header_words))
    writes, overwrites, capacity, head, tail, count = _unpack_ring_header(raw)
    padded, slot_base = packet.ljust(RING_SLOT_BYTES, b"\x00"), base + 44 + tail * RING_SLOT_BYTES
    slot_writes = [(slot_base + 4 * index, _read_u32_le(padded, 4 * index)) for index in range(11)]
    full = count >= capacity
    new_head, new_count = ((head + 1) % capacity, count) if full else (head, count + 1)
    new_over = (overwrites + 1) & 0xFFFFFFFF if full else overwrites
    raw[12 + tail], len_index = len(packet), 3 + (tail // 4)
    cursor = capacity | (new_head << 8) | (((tail + 1) % capacity) << 16) | (new_count << 24)
    meta = [(base + 4, new_over), (base + 8, cursor), (base, (writes + 1) & 0xFFFFFFFF)]
    return (*slot_writes, (base + 4 * len_index, _read_u32_le(raw, 4 * len_index)), *meta)


def parse_service_id(raw_service: str) -> int:
    cleaned = raw_service.strip().lower()
    service_id = SERVICE_ALIASES[cleaned] if cleaned in SERVICE_ALIASES else int(cleaned, 0)
    if not 0 <= service_id <= 0xFFFFFFFF:
        raise ValueError(f"service_id out of 32-bit range: '{raw_service}'")
    return service_id


def read_mdw_words(openocd_output: str, base_address: int, word_count: int) -> list[int]:
    words_by_addr: dict[int, int] = {}
    for addr_text, words_text in MDW_LINE.findall(openocd_output):
        line_address = int(addr_text, 16)
        for offset, word_hex in enumerate(words_text.split()):
            words_by_addr.setdefault(line_address + 4 * offset, int(word_hex, 16))
    try:
        return [words_by_addr[base_address + 4 * index] for index in range(word_count)]
    except KeyError as error:
        raise ValueError(f"OpenOCD mdw output missing word at 0x{error.args[0]:08x}") from None


def render_trace_toml(ring: RingbufferState | None, packets: tuple[DltPacket, ...]) -> str:
    head = (
        f"[ringbuffer]\nwrite_count = {ring.write_count}\noverwrite_count = {ring.overwrite_count}"
        f"\ncapacity = {ring.capacity}\ncount = {ring.count}\n"
        if ring
        else ""
    )
    body = "".join(
        f"\n[[packets]]\ncounter = {p.counter}\ntimestamp_ms = {p.timestamp_ms}\n"
        f'severity = "{p.severity}"\necu_id = "{p.ecu_id}"\napp_id = "{p.app_id}"\n'
        f'context_id = "{p.context_id}"\nmessage_id = "0x{p.message_id:08x}"\n'
        f"arguments = [{', '.join(str(a) for a in p.arguments)}]\n"
        for p in packets
    )
    return (head + body).lstrip("\n")


def _new_packets(ring: RingbufferState, after: int | None) -> tuple[DltPacket, ...]:
    delta = len(ring.packets) if after is None else (ring.write_count - after) & 0xFFFFFFFF
    return ring.packets[-min(delta, len(ring.packets)) :] if delta > 0 else ()


def _check_rpc_ring(ring: RingbufferState, service_id: int, after: int | None = None) -> int:
    responses = [p for p in _new_packets(ring, after) if p.message_id == RPC_RESPONSE_ID]
    if not responses or len(responses[-1].arguments) < 2:
        raise ValueError("target did not emit a valid 0x03ff RPC response packet")
    status_code, detail = responses[-1].arguments[:2]
    if status_code != 0:
        print(f"[ERR_RPC] service 0x{service_id:08x} status {status_code} (detail {detail})")
        return 1
    print(f'[rpc]\nservice_id = "0x{service_id:08x}"\nstatus = 0\ndetail = {detail}')
    return 0


def _build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(prog="dlt_codec", description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    for name in ("trace-sram", "plan-rpc", "check-rpc"):
        entry = commands.add_parser(name)
        entry.add_argument("--base", required=True, type=lambda s: int(s, 0))
        if name != "trace-sram":
            entry.add_argument("--service", required=True)
        if name == "plan-rpc":
            entry.add_argument("--args", nargs="*", type=int, default=())
        if name == "check-rpc":
            entry.add_argument("--after-writes", type=lambda s: int(s, 0), default=None)
    commands.add_parser("trace-uart").add_argument("--limit", type=int, default=None)
    return parser


def _run_command(args: argparse.Namespace) -> int:
    if args.command == "trace-sram":
        ring = unpack_ringbuffer(read_mdw_words(sys.stdin.read(), args.base, RING_TOTAL_WORDS))
        sys.stdout.write(render_trace_toml(ring, ring.packets))
    elif args.command == "trace-uart":
        pkts = parse_uart_stream(sys.stdin.buffer.read(), args.limit)
        sys.stdout.write(render_trace_toml(None, pkts))
    elif args.command == "plan-rpc":
        hdr = read_mdw_words(sys.stdin.read(), args.base, RING_HEADER_WORDS)
        pkt = encode_packet(parse_service_id(args.service), args.args)
        print(
            "; ".join(
                f"mww 0x{a:08x} 0x{w:08x}" for a, w in plan_ringbuffer_push(hdr, pkt, args.base)
            )
        )
    else:
        ring = unpack_ringbuffer(read_mdw_words(sys.stdin.read(), args.base, RING_TOTAL_WORDS))
        return _check_rpc_ring(ring, parse_service_id(args.service), args.after_writes)
    return 0


def main(argv: list[str] | None = None) -> int:
    try:
        return _run_command(_build_parser().parse_args(argv))
    except ValueError as error:
        print(f"[ERR_DLT] {error}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
