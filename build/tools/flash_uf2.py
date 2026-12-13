#!/usr/bin/env python3
# Copyright (C) 2026 Manoel Augusto de Souza Serafim - Core Labs
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Auto-detect the RP2040 RPI-RP2 USB mass-storage volume and flash a UF2 image."""

import os
import platform
import shutil
import string
import sys


def find_rpi_rp2_mount() -> str | None:
    system = platform.system()

    if system == "Windows":
        for letter in string.ascii_uppercase:
            root = f"{letter}:\\"
            info = os.path.join(root, "INFO_UF2.TXT")
            if os.path.isfile(info):
                try:
                    with open(info, "r", encoding="utf-8", errors="ignore") as f:
                        if "RPI-RP2" in f.read():
                            return root
                except OSError:
                    continue
        return None

    candidates = []
    if system == "Darwin":
        candidates.append("/Volumes/RPI-RP2")
    else:
        user = os.environ.get("USER", "")
        candidates.extend(
            [
                f"/media/{user}/RPI-RP2",
                f"/run/media/{user}/RPI-RP2",
                "/mnt/RPI-RP2",
            ]
        )

    for path in candidates:
        if os.path.isfile(os.path.join(path, "INFO_UF2.TXT")):
            return path
    return None


def main() -> int:
    if len(sys.argv) != 2:
        sys.stderr.write(f"Usage: {sys.argv[0]} <firmware.uf2>\n")
        return 1

    uf2_path = sys.argv[1]
    if not os.path.isfile(uf2_path):
        sys.stderr.write(f"ERROR: UF2 image not found: {uf2_path}\n")
        return 1

    mount = find_rpi_rp2_mount()
    if mount is None:
        sys.stderr.write(
            "ERROR: RPI-RP2 volume not found. Hold BOOTSEL while pressing RESET "
            "(or plugging in USB), then re-run.\n"
        )
        return 1

    dst = os.path.join(mount, os.path.basename(uf2_path))
    try:
        shutil.copyfile(uf2_path, dst)
    except OSError as exc:
        if find_rpi_rp2_mount() is None:
            print(f"Flashed {uf2_path} -> {dst} (device rebooted upon final block)")
            return 0
        sys.stderr.write(f"ERROR: failed to copy {uf2_path} -> {dst}: {exc}\n")
        return 1

    print(f"Flashed {uf2_path} -> {dst}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
