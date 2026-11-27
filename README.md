# nil
Bare-metal application loader for ARM Cortex-M0+ cores targeting the RP2040 (Waveshare RP2040-Zero). It handles stage-2 flash XIP bringup, system clock initialization (125 MHz), exception vectoring, SRAM/BSS initialization, and hook handoff. Written in C11 and ARMv6-M assembly with zero SDK dependencies.

## Hardware Target
- **Board:** Waveshare RP2040-Zero
- **MCU:** Raspberry Pi RP2040 (Dual ARM Cortex-M0+ @ 125 MHz)
- **Flash:** W25Q16JVUXIQ (2 MB external QSPI NOR Flash)
- **SRAM:** 264 KB contiguous on-chip SRAM (`0x20000000`–`0x20042000`)
- **Onboard LED:** WS2812B addressable RGB LED on `GPIO16` (driven via `PIO0`)
- **Onboard Button:** `BOOTSEL` button on `QSPI_SS_N` (sampled from SRAM critical section)

## Sample Application
Above the bare-metal bringup (`code/scheduler/hooks/hook.c`), `nil` runs an interactive RGB engine using the onboard `WS2812B` LED and `BOOTSEL` button driven by a 1 kHz `SysTick_Handler` ISR:
- **Short press (`BOOTSEL`):** Cycles through 5 animation modes — HSV Rainbow, Ocean Breathe, Cardiac Heartbeat, Ember Fire (Galois LFSR), and Cyber Strobe.
- **Long hold (`BOOTSEL`):** Smoothly sweeps brightness up/down and locks the selected level upon release.

## Build & Flash
Requires LLVM (`clang`, `ld.lld`, `llvm-objcopy`, `llvm-objdump`), `make`, and `python3`:

```sh
cd build
make
```

Artifacts are emitted to `build/images/`:
- `NIL.uf2` — Drag-and-drop onto the `RPI-RP2` USB drive while holding `BOOTSEL`
- `NIL.elf` — ELF image (usable with OpenOCD / GDB over SWD)
- `NIL.bin` — Raw flash binary image (`0x10000000`)
- `NIL.dump` — Disassembly listing
- `NIL.map` — Linker memory map
