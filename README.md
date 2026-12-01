# nil
Bare-metal application loader for ARM Cortex-M0+ cores targeting the RP2040 (Waveshare RP2040-Zero). It handles stage-2 flash XIP bringup, system clock initialization (125 MHz), exception vectoring, SRAM/BSS initialization, and hook handoff. Written in C11 and ARMv6-M assembly with zero SDK dependencies.

As a complement, it delivers a USB HID injector implementation as the application: supporting up to 10 colored key-sequence slots configurable over WebHID (`0xFF00`) or `NIL.uf2`, plus a linker-allocated static arbitrary data dump region (`0x10009000`, currently 248 KB / 253,936 B payload) replayed by a built-in 11th sequence.

## Build & Flash
Requires LLVM (`clang`, `ld.lld`, `llvm-objcopy`, `llvm-objdump`), `make`, and `python3`:

```sh
cd build
make
make flash_uf2
```

Artifacts are emitted to `build/images/`:
- `NIL.uf2` — Drag-and-drop onto the `RPI-RP2` USB drive while holding `BOOTSEL` (or run `make flash_uf2`)
- `NIL.elf` — ELF image (usable with OpenOCD / GDB over SWD)
- `NIL.bin` — Raw flash binary image (`0x10000000`)
- `NIL.dump` — Disassembly listing
- `NIL.map` — Linker memory map
