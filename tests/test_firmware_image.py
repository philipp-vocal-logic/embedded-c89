"""Verify cross-built RP2040, RP2350 and ESP32-C6 images via embedded-control."""

from __future__ import annotations

import subprocess
from pathlib import Path

import pytest
from embedded_control.loader import (
    Image,
    check_crc32_mpeg2,
    check_rp2040_boot2,
    check_target,
    parse_image,
)
from trace_check import trace

REPO = Path(__file__).resolve().parents[1]
FLASH_START = 0x10000000
SRAM_START = 0x20000000
ESP32C6_SRAM_START = 0x40800000


@pytest.fixture(scope="module")
def images() -> dict[str, Image]:
    subprocess.run(["make", "-s", "cross"], cwd=REPO, check=True)
    build = REPO / "build" / "rp2040"
    return {
        memory: parse_image((build / memory / "firmware.elf").read_bytes())
        for memory in ("flash", "sram")
    }


@trace("REQ-IMAGE")
def test_checksum_matches_known_bootrom_vector():
    code = bytes.fromhex(
        "00b50c4b00219960042159610a4919600a490b480160002159600121996001bc"
        "002800d0004707480749086003c880f3088808470000001800031f0018020003"
        "f40000180001001008ed00e0"
    )
    assert len(code) == 76
    assert check_crc32_mpeg2(code + bytes(252 - len(code))) == 0x0D21EC2C
    assert check_crc32_mpeg2(b"") == 0xFFFFFFFF


@trace("REQ-IMAGE")
def test_flash_image_starts_with_crc_valid_boot2(images):
    head = images["flash"].segments[0].content[:256]
    assert check_rp2040_boot2(head) is None
    assert any(head[:252]), "boot2 must contain code, not only padding"


@trace("REQ-IMAGE")
def test_flash_boot2_corruption_is_detected(images):
    corrupted = bytearray(images["flash"].segments[0].content[:256])
    corrupted[0] ^= 0x01
    assert check_rp2040_boot2(bytes(corrupted)) is not None


@trace("REQ-IMAGE")
def test_flash_vector_table_follows_boot2(images):
    checked = check_target(
        REPO / "board" / "rp2040.toml",
        image_path=REPO / "build" / "rp2040" / "flash" / "firmware.elf",
        memory="flash",
    )
    assert checked.violations == ()


@trace("REQ-IMAGE")
def test_sram_image_lies_entirely_in_sram(images):
    checked = check_target(
        REPO / "board" / "rp2040.toml",
        image_path=REPO / "build" / "rp2040" / "sram" / "firmware.elf",
        memory="sram",
    )
    assert checked.violations == ()
    assert min(s.address for s in images["sram"].segments) == SRAM_START


@trace("REQ-IMAGE")
def test_sram_image_has_no_boot2(images):
    assert all(s.address != FLASH_START for s in images["sram"].segments)


@trace("REQ-PORT")
def test_rp2350_flash_image_has_vector_table_and_image_block(images):
    checked = check_target(
        REPO / "board" / "rp2350.toml",
        image_path=REPO / "build" / "rp2350" / "flash" / "firmware.elf",
        memory="flash",
    )
    assert checked.violations == ()


@trace("REQ-PORT")
def test_rp2350_sram_image_lies_entirely_in_sram(images):
    checked = check_target(
        REPO / "board" / "rp2350.toml",
        image_path=REPO / "build" / "rp2350" / "sram" / "firmware.elf",
        memory="sram",
    )
    assert checked.violations == ()


@trace("REQ-PORT")
def test_esp32c6_sram_image_lies_in_usable_hp_sram(images):
    checked = check_target(
        REPO / "board" / "esp32c6.toml",
        image_path=REPO / "build" / "esp32c6" / "sram" / "firmware.elf",
        memory="sram",
    )
    assert checked.violations == ()
    assert checked.image is not None and checked.image.entry == ESP32C6_SRAM_START
    esp_wiring = (REPO / "build" / "esp32c6" / "src" / "gen" / "wiring_gen.c").read_text(
        encoding="utf-8"
    )
    rp_wiring = (REPO / "build" / "rp2350" / "src" / "gen" / "wiring_gen.c").read_text(
        encoding="utf-8"
    )
    assert "const hal_signal WIRING_LED_STATUS = {8U," in esp_wiring
    assert "const hal_signal WIRING_LED_STATUS = {16U," in rp_wiring
