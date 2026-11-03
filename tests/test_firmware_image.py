"""Good, edge and failure tests for the RP2040, RP2350 and ESP32-C6 images built by make cross."""

from __future__ import annotations

import struct
import subprocess
from dataclasses import dataclass
from pathlib import Path

import pytest
from trace_check import trace

REPO = Path(__file__).resolve().parents[1]
FLASH_START = 0x10000000
FLASH_END = FLASH_START + 0x200000
RP2350_FLASH_END = FLASH_START + 0x400000
SRAM_START = 0x20000000
SRAM_END = 0x20042000
RP2350_SRAM_END = 0x20082000
ESP32C6_SRAM_START = 0x40800000
ESP32C6_ROM_RESERVED = 0x4086E610
BOOT2_SIZE = 256
VECTOR_TABLE_FLASH = FLASH_START + BOOT2_SIZE
LOADABLE_SEGMENT = 1
ARM_MACHINE = 40
RISCV_MACHINE = 243
RP2350_IMAGE_BLOCK = struct.pack("<5I", 0xFFFFDED3, 0x10210142, 0x000001FF, 0, 0xAB123579)


@dataclass(frozen=True)
class Segment:
    address: int
    content: bytes

    @property
    def end(self) -> int:
        return self.address + len(self.content)


@dataclass(frozen=True)
class Image:
    machine: int
    entry: int
    segments: tuple[Segment, ...]

    def read(self, address: int, size: int) -> bytes:
        for segment in self.segments:
            if segment.address <= address and address + size <= segment.end:
                offset = address - segment.address
                return segment.content[offset : offset + size]
        raise AssertionError(f"0x{address:08x}+{size} is not inside a loaded segment")

    def holds(self, address: int) -> bool:
        return any(s.address <= address < s.end for s in self.segments)


def parse_image(path: Path) -> Image:
    """Parse ELF32 little-endian LOADABLE_SEGMENT segments by load (physical) address."""
    raw = path.read_bytes()
    assert raw[:4] == b"\x7fELF" and raw[4:6] == b"\x01\x01"
    (machine,) = struct.unpack_from("<H", raw, 18)
    entry, program_offset = struct.unpack_from("<II", raw, 24)
    entry_size, entry_count = struct.unpack_from("<HH", raw, 42)
    segments = []
    for index in range(entry_count):
        header = struct.unpack_from("<IIIII", raw, program_offset + index * entry_size)
        kind, file_offset, _, load_address, file_size = header
        if kind == LOADABLE_SEGMENT and file_size:
            content = raw[file_offset : file_offset + file_size]
            segments.append(Segment(load_address, content))
    return Image(machine, entry, tuple(segments))


def boot2_checksum(block: bytes) -> int:
    """CRC32 used by the RP2040 bootrom: poly 0x04C11DB7, seed 0xFFFFFFFF, MSB first."""
    checksum = 0xFFFFFFFF
    for byte in block:
        checksum ^= byte << 24
        for _ in range(8):
            shifted = (checksum << 1) & 0xFFFFFFFF
            checksum = shifted ^ 0x04C11DB7 if checksum & 0x80000000 else shifted
    return checksum


@pytest.fixture(scope="module")
def images() -> dict[str, Image]:
    subprocess.run(["make", "-s", "cross"], cwd=REPO, check=True)
    build = REPO / "build" / "rp2040"
    return {memory: parse_image(build / memory / "firmware.elf") for memory in ("flash", "sram")}


def _assert_vector_table(
    image: Image, table: int, code_start: int, code_end: int, sram_end: int = SRAM_END
) -> None:
    stack_pointer, reset = struct.unpack("<II", image.read(table, 8))
    assert SRAM_START < stack_pointer <= sram_end
    assert stack_pointer % 8 == 0
    assert reset & 1 == 1, "reset handler must be a Thumb address"
    assert code_start <= (reset & ~1) < code_end
    assert image.holds(reset & ~1)


@trace("REQ-IMAGE")
def test_checksum_matches_known_bootrom_vector():
    # Known good block: pico-sdk 2.3.1 boot2_generic_03h, padded by its pad_checksum tool.
    code = bytes.fromhex(
        "00b50c4b00219960042159610a4919600a490b480160002159600121996001bc"
        "002800d0004707480749086003c880f3088808470000001800031f0018020003"
        "f40000180001001008ed00e0"
    )
    assert len(code) == 76
    assert boot2_checksum(code + bytes(252 - len(code))) == 0x0D21EC2C
    assert boot2_checksum(b"") == 0xFFFFFFFF


@trace("REQ-IMAGE")
def test_flash_image_starts_with_crc_valid_boot2(images):
    block = images["flash"].read(FLASH_START, BOOT2_SIZE)
    (stored,) = struct.unpack("<I", block[252:])
    assert boot2_checksum(block[:252]) == stored
    assert any(block[:252]), "boot2 must contain code, not only padding"


@trace("REQ-IMAGE")
def test_flash_boot2_corruption_is_detected(images):
    block = bytearray(images["flash"].read(FLASH_START, BOOT2_SIZE))
    block[0] ^= 0x01
    (stored,) = struct.unpack("<I", bytes(block[252:]))
    assert boot2_checksum(bytes(block[:252])) != stored


@trace("REQ-IMAGE")
def test_flash_vector_table_follows_boot2(images):
    flash = images["flash"]
    _assert_vector_table(flash, VECTOR_TABLE_FLASH, VECTOR_TABLE_FLASH, FLASH_END)
    assert all(s.address >= FLASH_START and s.end <= FLASH_END for s in flash.segments)


@trace("REQ-IMAGE")
def test_sram_image_lies_entirely_in_sram(images):
    sram = images["sram"]
    assert sram.segments
    assert all(s.address >= SRAM_START and s.end <= SRAM_END for s in sram.segments)
    assert min(s.address for s in sram.segments) == SRAM_START
    _assert_vector_table(sram, SRAM_START, SRAM_START, SRAM_END)
    assert sram.holds(sram.entry & ~1)


@trace("REQ-IMAGE")
def test_sram_image_has_no_boot2(images):
    assert not images["sram"].holds(FLASH_START)


@trace("REQ-PORT")
def test_rp2350_flash_image_has_vector_table_and_image_block(images):
    flash = parse_image(REPO / "build" / "rp2350" / "flash" / "firmware.elf")
    assert flash.machine == ARM_MACHINE
    assert all(s.address >= FLASH_START and s.end <= RP2350_FLASH_END for s in flash.segments)
    _assert_vector_table(flash, FLASH_START, FLASH_START, RP2350_FLASH_END, RP2350_SRAM_END)
    first_segment = next(s.content[:4096] for s in flash.segments if s.address == FLASH_START)
    offset = first_segment.find(RP2350_IMAGE_BLOCK)
    assert offset >= 64 and offset % 4 == 0


@trace("REQ-PORT")
def test_rp2350_sram_image_lies_entirely_in_sram(images):
    sram = parse_image(REPO / "build" / "rp2350" / "sram" / "firmware.elf")
    assert sram.machine == ARM_MACHINE
    assert sram.segments
    assert all(s.address >= SRAM_START and s.end <= RP2350_SRAM_END for s in sram.segments)
    assert min(s.address for s in sram.segments) == SRAM_START
    _assert_vector_table(sram, SRAM_START, SRAM_START, RP2350_SRAM_END, RP2350_SRAM_END)
    assert not sram.holds(FLASH_START)


@trace("REQ-PORT")
def test_esp32c6_sram_image_lies_in_usable_hp_sram(images):
    sram = parse_image(REPO / "build" / "esp32c6" / "sram" / "firmware.elf")
    assert sram.machine == RISCV_MACHINE
    assert sram.segments
    assert all(
        s.address >= ESP32C6_SRAM_START and s.end <= ESP32C6_ROM_RESERVED for s in sram.segments
    )
    assert sram.entry == ESP32C6_SRAM_START
    assert sram.holds(sram.entry)
    esp_wiring = (REPO / "build" / "esp32c6" / "src" / "gen" / "wiring_gen.c").read_text(
        encoding="utf-8"
    )
    rp_wiring = (REPO / "build" / "rp2350" / "src" / "gen" / "wiring_gen.c").read_text(
        encoding="utf-8"
    )
    assert "const hal_signal WIRING_LED_STATUS = {8U," in esp_wiring
    assert "const hal_signal WIRING_LED_STATUS = {25U," in rp_wiring
