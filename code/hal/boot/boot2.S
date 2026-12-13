/*
 * Copyright (C) 2026 Manoel Augusto de Souza Serafim - Core Labs
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
/* (C) 2026 Manoel Serafim — RP2040 stage-2 XIP bootloader (<= 252 B, PIC) */
.syntax unified
.cpu cortex-m0plus
.thumb

#include "hal/cmsis/registers.h"

.global boot2_
  .section .text.boot2_,"ax",%progbits
  .type boot2_, %function
boot2_:
  ldr   r3, =RP2040_XIP_SSI_BASE

  movs  r1, #0
  str   r1, [r3, #RP2040_SSI_SSIENR_OFFSET]

  /* SCKDIV=4 -> 31.25 MHz @ 125 MHz clk_sys (W25Q16 0x03 max 50 MHz) */
  movs  r1, #4
  str   r1, [r3, #RP2040_SSI_BAUDR_OFFSET]

  /* CTRLR0: STD SPI, 32-bit frame, EEPROM read */
  ldr   r1, =0x001F0300
  str   r1, [r3, #RP2040_SSI_CTRLR0_OFFSET]

  /* SPI_CTRLR0: XIP_CMD=0x03, INST_L=8b, ADDR_L=24b, 1C1A */
  ldr   r1, =0x03000218
  ldr   r0, =(RP2040_XIP_SSI_BASE + RP2040_SSI_SPI_CTRLR0_OFFSET)
  str   r1, [r0]

  movs  r1, #0
  str   r1, [r3, #RP2040_SSI_CTRLR1_OFFSET]

  movs  r1, #1
  str   r1, [r3, #RP2040_SSI_SSIENR_OFFSET]
  dsb
  isb

  /* Relocate VTOR to 0x10000100, load MSP and branch to reset_ */
  ldr   r0, =(RP2040_XIP_BASE + 0x100)
  ldr   r1, =(RP2040_PPB_BASE + RP2040_PPB_VTOR_OFFSET)
  str   r0, [r1]
  dsb
  isb
  ldmia r0, {r0, r1}
  msr   msp, r0
  isb
  bx    r1

  .ltorg
  .size boot2_, .-boot2_
