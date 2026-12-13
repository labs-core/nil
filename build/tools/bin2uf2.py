#!/usr/bin/env python3
# Copyright (C) 2026 Manoel Augusto de Souza Serafim - Core Labs
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Convert a raw RP2040 flash binary image into a UF2 file for USB BOOTSEL flashing."""

import struct
import sys

UF2_MAGIC_START0 = 0x0A324655
UF2_MAGIC_START1 = 0x9E5D5157
UF2_MAGIC_END = 0x0AB16F30
UF2_FLAG_FAMILY_ID_PRESENT = 0x00002000
RP2040_FAMILY_ID = 0xE48BFF56
RP2040_FLASH_BASE = 0x10000000
BLOCK_PAYLOAD_SIZE = 256


def main() -> int:
    if len(sys.argv) != 3:
        sys.stderr.write(f"Usage: {sys.argv[0]} <input.bin> <output.uf2>\n")
        return 1

    in_path, out_path = sys.argv[1], sys.argv[2]

    with open(in_path, "rb") as f:
        data = f.read()

    if len(data) == 0:
        sys.stderr.write(f"ERROR: input binary is empty: {in_path}\n")
        return 1

    num_blocks = (len(data) + BLOCK_PAYLOAD_SIZE - 1) // BLOCK_PAYLOAD_SIZE
    out = bytearray()

    for block_no in range(num_blocks):
        offset = block_no * BLOCK_PAYLOAD_SIZE
        chunk = data[offset : offset + BLOCK_PAYLOAD_SIZE]
        if len(chunk) < BLOCK_PAYLOAD_SIZE:
            chunk += bytes(BLOCK_PAYLOAD_SIZE - len(chunk))

        header = struct.pack(
            "<IIIIIIII",
            UF2_MAGIC_START0,
            UF2_MAGIC_START1,
            UF2_FLAG_FAMILY_ID_PRESENT,
            RP2040_FLASH_BASE + offset,
            BLOCK_PAYLOAD_SIZE,
            block_no,
            num_blocks,
            RP2040_FAMILY_ID,
        )
        padding = bytes(476 - BLOCK_PAYLOAD_SIZE)
        footer = struct.pack("<I", UF2_MAGIC_END)
        out.extend(header + chunk + padding + footer)

    with open(out_path, "wb") as f:
        f.write(out)

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
