/*
 * Copyright (C) 2026 Manoel Augusto de Souza Serafim - Core Labs
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
/* (C) 2026 Manoel Serafim — RP2040 reset: 125 MHz clock, .data/.bss init, hook */
.syntax unified
.cpu cortex-m0plus
.thumb

.extern hook
#include "hal/cmsis/registers.h"

.global reset_
  .section .text.reset_,"ax",%progbits
  .type reset_, %function
reset_:
  cpsid i
  ldr   r0, =_estack
  mov   sp, r0

  /* 1. Start 12 MHz XOSC */
  ldr   r0, =RP2040_XOSC_BASE
  ldr   r1, =0x00000AA0
  str   r1, [r0, #RP2040_XOSC_CTRL_OFFSET]

  movs  r1, #0xC4
  str   r1, [r0, #RP2040_XOSC_STARTUP_OFFSET]

  ldr   r2, =(RP2040_XOSC_BASE + RP2040_REG_ALIAS_SET_OFFSET)
  ldr   r1, =0x00FAB000
  str   r1, [r2, #RP2040_XOSC_CTRL_OFFSET]

  ldr   r2, =0x80000000
xosc_not_ready__reset_:
  ldr   r1, [r0, #RP2040_XOSC_STATUS_OFFSET]
  tst   r1, r2
  beq   xosc_not_ready__reset_

  /* 2. Switch clk_sys -> clk_ref -> XOSC (12 MHz) */
  ldr   r0, =RP2040_CLOCKS_BASE
  movs  r1, #0x0
  str   r1, [r0, #RP2040_CLK_SYS_CTRL_OFFSET]

  movs  r2, #0x1
sysclk_ref_not_ready__reset_:
  ldr   r1, [r0, #RP2040_CLK_SYS_SELECTED_OFFSET]
  tst   r1, r2
  beq   sysclk_ref_not_ready__reset_

  ldr   r1, =0x00000100
  str   r1, [r0, #RP2040_CLK_REF_DIV_OFFSET]

  movs  r1, #0x2
  str   r1, [r0, #RP2040_CLK_REF_CTRL_OFFSET]

  movs  r2, #0x4
refclk_not_ready__reset_:
  ldr   r1, [r0, #RP2040_CLK_REF_SELECTED_OFFSET]
  tst   r1, r2
  beq   refclk_not_ready__reset_

  /* 3. Reset PLL_SYS */
  ldr   r2, =RP2040_RESET_PLL_SYS_BIT
  ldr   r0, =(RP2040_RESETS_BASE + RP2040_REG_ALIAS_SET_OFFSET)
  str   r2, [r0, #RP2040_RESETS_RESET_OFFSET]

  ldr   r0, =(RP2040_RESETS_BASE + RP2040_REG_ALIAS_CLR_OFFSET)
  str   r2, [r0, #RP2040_RESETS_RESET_OFFSET]

  ldr   r0, =RP2040_RESETS_BASE
pll_reset_not_ready__reset_:
  ldr   r1, [r0, #RP2040_RESETS_RESET_DONE_OFFSET]
  tst   r1, r2
  beq   pll_reset_not_ready__reset_

  /* 4. PLL_SYS: 12 MHz / 1 * 125 = 1500 MHz VCO; / 6 / 2 = 125 MHz */
  ldr   r0, =RP2040_PLL_SYS_BASE
  movs  r1, #1
  str   r1, [r0, #RP2040_PLL_CS_OFFSET]

  movs  r1, #125
  str   r1, [r0, #RP2040_PLL_FBDIV_INT_OFFSET]

  ldr   r2, =(RP2040_PLL_SYS_BASE + RP2040_REG_ALIAS_CLR_OFFSET)
  movs  r1, #0x09
  str   r1, [r2, #RP2040_PLL_PWR_OFFSET]

  ldr   r3, =0x80000000
pll_not_ready__reset_:
  ldr   r1, [r0, #RP2040_PLL_CS_OFFSET]
  tst   r1, r3
  beq   pll_not_ready__reset_

  ldr   r1, =((6 << 16) | (2 << 12))
  str   r1, [r0, #RP2040_PLL_PRIM_OFFSET]

  movs  r1, #(1 << 5)
  str   r1, [r2, #RP2040_PLL_PWR_OFFSET]

  /* 5. Switch clk_sys -> PLL_SYS (125 MHz), enable clk_peri */
  ldr   r0, =RP2040_CLOCKS_BASE
  ldr   r1, =0x00000100
  str   r1, [r0, #RP2040_CLK_SYS_DIV_OFFSET]

  movs  r1, #0x1
  str   r1, [r0, #RP2040_CLK_SYS_CTRL_OFFSET]

  movs  r2, #0x2
sysclk_switch_not_ready__reset_:
  ldr   r1, [r0, #RP2040_CLK_SYS_SELECTED_OFFSET]
  tst   r1, r2
  beq   sysclk_switch_not_ready__reset_

  ldr   r1, =(1 << 11)
  str   r1, [r0, #RP2040_CLK_PERI_CTRL_OFFSET]

  /* Copy .data + .ramfunc from flash to SRAM */
  ldr   r0, =_sdata
  ldr   r1, =_edata
  ldr   r2, =_sidata
  subs  r3, r1, r0
  beq   copy_flash_done__reset_

copy_flash__reset_:
  subs  r3, #4
  ldr   r4, [r2, r3]
  str   r4, [r0, r3]
  bne   copy_flash__reset_

copy_flash_done__reset_:

  /* Zero .bss */
  ldr   r0, =_sbss
  ldr   r1, =_ebss
  movs  r2, #0
  subs  r3, r1, r0
  beq   zero_bss_done__reset_

zero_bss__reset_:
  subs  r3, #4
  str   r2, [r0, r3]
  bne   zero_bss__reset_

zero_bss_done__reset_:

  cpsie i
  bl    hook
  b     .

  .size reset_, .-reset_
