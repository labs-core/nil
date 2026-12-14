# nil

[![CI](https://github.com/labs-core/nil/actions/workflows/ci.yml/badge.svg)](https://github.com/labs-core/nil/actions/workflows/ci.yml)
![Standard](https://img.shields.io/badge/C-C11%20%2B%20ARMv6--M-blue)
![License](https://img.shields.io/badge/license-AGPL--3.0--or--later-green)

Bare-metal application loader and USB HID injector firmware for ARM Cortex-M0+ (RP2040 / Waveshare RP2040-Zero).

## Purpose

Implements RP2040 stage-2 QSPI flash XIP bring-up, 125 MHz system clock initialization, exception vectoring, SRAM/BSS initialization, and `hook()` dispatch in freestanding C11 and ARMv6-M assembly with zero SDK dependencies. Includes a USB HID keyboard/consumer injector supporting up to 10 key-sequence slots configurable over WebHID (`0xFF00`) or UF2 patching, plus a 248 KB (`253,936 B`) static data region at `0x10009000`. Targets the RP2040 silicon memory map; host builds produce flashable firmware images without executing on-device code.

## Installation

Required tools:

- LLVM (`clang`, `ld.lld`, `llvm-objcopy`, `llvm-objdump`) with `arm-none-eabi` target support
- GNU Make
- Python 3 (`python` on Windows, `python3` on Unix)
- Optional: OpenOCD and `arm-none-eabi-gdb` for SWD flashing and debugging

Build all firmware images:

```sh
cd build
make
```

## Usage

Primary commands (executed from `build/`):

- `make` — builds `images/NIL.elf`, `images/NIL.bin`, `images/NIL.uf2`, `images/NIL.dump`, and `images/NIL.map`.
- `make clean` — removes `build/objects/` and `build/images/`.
- `make flash_uf2` — copies `images/NIL.uf2` to a mounted `RPI-RP2` BOOTSEL drive.
- `make flash` / `make debug` / `make gdb` — SWD flashing and debugging via OpenOCD and GDB.

Minimal build example:

```sh
cd build
make
```

Expected artifacts in `build/images/`:

```text
NIL.bin   (raw flash image at 0x10000000, 11680 bytes)
NIL.uf2   (BOOTSEL UF2 image, 23552 bytes)
NIL.elf   (ELF image with debug symbols)
NIL.dump  (disassembly listing)
NIL.map   (linker memory map)
```

## Contributing

Read [CONTRIBUTING.md](CONTRIBUTING.md) before opening a pull request. All contributions require acceptance of the [Core Labs Contributor License Agreement](https://core.onl/cla/).

## License

GNU Affero General Public License v3.0 or later (`AGPL-3.0-or-later`).

Copyright (C) 2026 Manoel Augusto de Souza Serafim - Core Labs.

See [LICENSE](LICENSE) for the full license text.
