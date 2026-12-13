#!/usr/bin/env python3
# Copyright (C) 2026 Manoel Augusto de Souza Serafim - Core Labs
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Pad RP2040 stage-2 bootloader binary to 252 bytes and append CRC-32/MPEG-2.

The RP2040 BootROM loads the first 256 bytes of external QSPI flash into SRAM
and validates the final 4 little-endian bytes against CRC-32/MPEG-2
(polynomial 0x04C11DB7, initial value 0xFFFFFFFF, no bit reflection, no XOR).
"""

import struct
import sys


def crc32_mpeg2(data: bytes) -> int:
    crc = 0xFFFFFFFF
    for byte in data:
        crc ^= byte << 24
        for _ in range(8):
            if crc & 0x80000000:
                crc = ((crc << 1) ^ 0x04C11DB7) & 0xFFFFFFFF
            else:
                crc = (crc << 1) & 0xFFFFFFFF
    return crc


def main() -> int:
    if len(sys.argv) != 3:
        sys.stderr.write(f"Usage: {sys.argv[0]} <boot2.bin> <boot2_padded.S>\n")
        return 1

    in_path, out_path = sys.argv[1], sys.argv[2]

    with open(in_path, "rb") as f:
        raw = f.read()

    if len(raw) == 0:
        sys.stderr.write(f"ERROR: boot2 payload is empty: {in_path}\n")
        return 1

    if len(raw) > 252:
        sys.stderr.write(
            f"ERROR: boot2 payload is {len(raw)} bytes (maximum is 252 bytes)\n"
        )
        return 1

    padded = raw + bytes(252 - len(raw))
    checksum = crc32_mpeg2(padded)
    image = padded + struct.pack("<I", checksum)

    lines = [
        "/* Auto-generated RP2040 stage-2 bootloader with CRC-32/MPEG-2 checksum. */",
        '.section .boot2, "ax", %progbits',
        ".global __boot2_start__",
        "__boot2_start__:",
    ]
    for offset in range(0, len(image), 16):
        chunk = ", ".join(f"0x{b:02x}" for b in image[offset : offset + 16])
        lines.append(f"    .byte {chunk}")
    lines.append(".size __boot2_start__, .-__boot2_start__")
    lines.append("")

    with open(out_path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
