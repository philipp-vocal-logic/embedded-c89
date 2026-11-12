"""Verify cross-built RP2040, RP2350 and ESP32-C6 ELF32 images and boot headers."""

from __future__ import annotations

import struct
import subprocess
from dataclasses import dataclass
from pathlib import Path

import pytest

import wiregen

REPO = Path(__file__).resolve().parents[1]
FLASH_START, RP2040_FLASH_END = 0x10000000, 0x10200000
RP2350_FLASH_END = 0x10400000
SRAM_START, RP2040_SRAM_END = 0x20000000, 0x20042000
RP2350_SRAM_END = 0x20082000
ESP32C6_SRAM_START, ESP32C6_SRAM_END = 0x40800000, 0x4086E000
EM_ARM, EM_RISCV, ET_EXEC, SEGMENT_LOAD, SECTION_SYMTAB = 40, 243, 2, 1, 2
ELF_HEADER = struct.Struct("<16sHHIIIIIHHHHHH")
PROGRAM_HEADER = struct.Struct("<IIIIIIII")
SECTION_HEADER = struct.Struct("<IIIIIIIIII")
SYMBOL_ENTRY = struct.Struct("<IIIBBH")
RP2350_BLOCK_START = struct.pack("<I", 0xFFFFDED3)
RP2350_BLOCK_END = struct.pack("<I", 0xAB123579)
REQUIRED_SRAM_SYMBOLS = ("tick_ms", "trace_ringbuffer", "rpc_ringbuffer")


@dataclass(frozen=True)
class Segment:
    address: int
    content: bytes
    memory_size: int

    @property
    def end(self) -> int:
        return self.address + len(self.content)


@dataclass(frozen=True)
class Image:
    machine: int
    entry: int
    segments: tuple[Segment, ...]
    symbols: dict[str, int]


def check_crc32_mpeg2(raw: bytes) -> int:
    """Return the non-reflected CRC32/MPEG-2 used by the RP2040 boot2 block."""
    crc = 0xFFFFFFFF
    for byte in raw:
        crc ^= byte << 24
        for _ in range(8):
            crc = ((crc << 1) ^ 0x04C11DB7) if crc & 0x80000000 else crc << 1
            crc &= 0xFFFFFFFF
    return crc


def check_rp2040_boot2(head: bytes) -> str | None:
    """Return None when head starts with a 256-byte boot2 block with a valid CRC32."""
    if len(head) < 256 or check_crc32_mpeg2(head[:252]) != struct.unpack_from("<I", head, 252)[0]:
        return "rp2040 boot2 block at flash start is missing or has an invalid CRC32"
    return None


def _parse_symtab(raw: bytes, shoff: int, shentsize: int, shnum: int) -> dict[str, int]:
    sections = [
        SECTION_HEADER.unpack_from(raw, shoff + index * shentsize) for index in range(shnum)
    ]
    symbols: dict[str, int] = {}
    for _, sh_type, _, _, sym_off, sym_size, str_index, _, _, sym_entsize in sections:
        if sh_type == SECTION_SYMTAB and sym_entsize == SYMBOL_ENTRY.size:
            str_off, str_size = sections[str_index][4], sections[str_index][5]
            strtab = raw[str_off : str_off + str_size]
            for cursor in range(sym_off, sym_off + sym_size, sym_entsize):
                name_off, symbol_address, *_ = SYMBOL_ENTRY.unpack_from(raw, cursor)
                end = strtab.find(b"\x00", name_off)
                if name_off and end > name_off:
                    symbols[strtab[name_off:end].decode("ascii", errors="replace")] = symbol_address
    return symbols


def parse_image(raw: bytes) -> Image:
    """Parse a 32-bit little-endian ELF executable into loadable segments and symbols."""
    assert raw[:6] == b"\x7fELF\x01\x01"
    header = ELF_HEADER.unpack_from(raw)
    _, elf_type, machine, _, entry, phoff, shoff, _, _, phentsize, phnum, shentsize, shnum, _ = (
        header
    )
    assert elf_type == ET_EXEC and phentsize == PROGRAM_HEADER.size
    segments: list[Segment] = []
    for index in range(phnum):
        offset = phoff + index * phentsize
        p_type, p_offset, _, p_paddr, p_filesz, p_memsz, *_ = PROGRAM_HEADER.unpack_from(
            raw, offset
        )
        if p_type == SEGMENT_LOAD and p_filesz > 0:
            segments.append(Segment(p_paddr, raw[p_offset : p_offset + p_filesz], p_memsz))
    return Image(machine, entry, tuple(segments), _parse_symtab(raw, shoff, shentsize, shnum))


def _check_alignment_and_sram_symbols(
    image: Image, prefix: str, sram_start: int, sram_end: int
) -> None:
    for seg in image.segments:
        assert seg.address % 4 == 0 and len(seg.content) % 4 == 0 and seg.memory_size % 4 == 0
    for suffix in ("copy_load", "copy_start", "copy_end", "zero_start", "zero_end"):
        assert image.symbols[f"{prefix}_{suffix}"] % 4 == 0
    for name in REQUIRED_SRAM_SYMBOLS:
        address = image.symbols[name]
        assert sram_start <= address < sram_end and address % 4 == 0


def _check_cortex_m_vectors(
    image: Image, vector_address: int, region_start: int, region_end: int, sram_end: int
) -> None:
    assert image.machine == EM_ARM and image.segments
    assert all(seg.address >= region_start and seg.end <= region_end for seg in image.segments)
    vec_seg = next(seg for seg in image.segments if seg.address <= vector_address < seg.end)
    stack_pointer, reset_vector = struct.unpack_from(
        "<II", vec_seg.content, vector_address - vec_seg.address
    )
    assert SRAM_START < stack_pointer <= sram_end
    target_pc = reset_vector & ~1
    assert any(seg.address <= target_pc < seg.end for seg in image.segments)


@pytest.fixture(scope="module")
def images() -> dict[str, Image]:
    subprocess.run(["make", "-s", "cross"], cwd=REPO, check=True)
    build = REPO / "build" / "rp2040"
    return {
        memory: parse_image((build / memory / "firmware.elf").read_bytes())
        for memory in ("flash", "sram")
    }


def test_checksum_matches_known_bootrom_vector():
    code = bytes.fromhex(
        "00b50c4b00219960042159610a4919600a490b480160002159600121996001bc"
        "002800d0004707480749086003c880f3088808470000001800031f0018020003"
        "f40000180001001008ed00e0"
    )
    assert len(code) == 76
    assert check_crc32_mpeg2(code + bytes(252 - len(code))) == 0x0D21EC2C
    assert check_crc32_mpeg2(b"") == 0xFFFFFFFF


def test_flash_image_starts_with_crc_valid_boot2(images):
    head = images["flash"].segments[0].content[:256]
    assert check_rp2040_boot2(head) is None
    assert any(head[:252]), "boot2 must contain code, not only padding"


def test_flash_boot2_corruption_is_detected(images):
    corrupted = bytearray(images["flash"].segments[0].content[:256])
    corrupted[0] ^= 0x01
    assert check_rp2040_boot2(bytes(corrupted)) is not None


def test_flash_vector_table_follows_boot2(images):
    assert wiregen.main(["--board", "board/rp2040.toml", "--check"]) == 0
    _check_cortex_m_vectors(
        images["flash"], FLASH_START + 256, FLASH_START, RP2040_FLASH_END, RP2040_SRAM_END
    )
    _check_alignment_and_sram_symbols(images["flash"], "rp2040", SRAM_START, RP2040_SRAM_END)


def test_sram_image_lies_entirely_in_sram(images):
    _check_cortex_m_vectors(
        images["sram"], SRAM_START, SRAM_START, RP2040_SRAM_END, RP2040_SRAM_END
    )
    assert min(seg.address for seg in images["sram"].segments) == SRAM_START
    _check_alignment_and_sram_symbols(images["sram"], "rp2040", SRAM_START, RP2040_SRAM_END)


def test_sram_image_has_no_boot2(images):
    assert all(seg.address != FLASH_START for seg in images["sram"].segments)


def test_rp2350_flash_image_has_vector_table_and_image_block(images):
    image = parse_image((REPO / "build" / "rp2350" / "flash" / "firmware.elf").read_bytes())
    _check_cortex_m_vectors(image, FLASH_START, FLASH_START, RP2350_FLASH_END, RP2350_SRAM_END)
    _check_alignment_and_sram_symbols(image, "rp2350", SRAM_START, RP2350_SRAM_END)
    head = image.segments[0].content[:4096]
    start = head.find(RP2350_BLOCK_START)
    assert start >= 0 and start % 4 == 0 and head.find(RP2350_BLOCK_END, start) > start


def test_rp2350_sram_image_lies_entirely_in_sram(images):
    image = parse_image((REPO / "build" / "rp2350" / "sram" / "firmware.elf").read_bytes())
    _check_cortex_m_vectors(image, SRAM_START, SRAM_START, RP2350_SRAM_END, RP2350_SRAM_END)
    _check_alignment_and_sram_symbols(image, "rp2350", SRAM_START, RP2350_SRAM_END)


def test_esp32c6_sram_image_lies_in_usable_hp_sram(images):
    image = parse_image((REPO / "build" / "esp32c6" / "sram" / "firmware.elf").read_bytes())
    assert image.machine == EM_RISCV and image.entry == ESP32C6_SRAM_START
    assert all(
        seg.address >= ESP32C6_SRAM_START and seg.end <= ESP32C6_SRAM_END for seg in image.segments
    )
    _check_alignment_and_sram_symbols(image, "esp32c6", ESP32C6_SRAM_START, ESP32C6_SRAM_END)
    fault_address = image.symbols["esp32c6_fault"]
    assert ESP32C6_SRAM_START <= fault_address < ESP32C6_SRAM_END and fault_address % 256 == 0
    esp_wiring = (REPO / "build" / "esp32c6" / "src" / "gen" / "wiring_gen.c").read_text(
        encoding="utf-8"
    )
    rp_wiring = (REPO / "build" / "rp2350" / "src" / "gen" / "wiring_gen.c").read_text(
        encoding="utf-8"
    )
    assert "const hal_signal WIRING_LED_STATUS = {8U," in esp_wiring
    assert "const hal_signal WIRING_LED_USER = {15U," in esp_wiring
    assert "const hal_signal WIRING_LED_STATUS = {16U," in rp_wiring
