/**
 * @file       reset.S
 * @brief      Processor startup and memory initialization routines.
 * @details    This file contains the assembly routines executed when the processor
 *             starts after a reset event. These routines perform the minimal required
 *             initialization, including setting up the stack pointer, configuring the
 *             RP2040 system clock tree to 125 MHz, initializing the .data section
 *             (and SRAM-resident functions), zeroing the .bss section, and then
 *             transferring control to the application's `hook` function.
 *
 * @copyright  (C) 2026, Manoel Augusto de Souza Serafim
 *             All rights reserved.
 *
 * @author     Manoel Serafim
 * @email      manoel.serafim@proton.me
 * @github     https://github.com/manoel-serafim
 */
.syntax unified
.cpu cortex-m0plus
.thumb

.extern hook
#include "hal/cmsis/registers.h"

.global reset_
/**
 * @brief  This is the code that gets called when the processor first
 *         starts execution following a reset event. Only the absolutely
 *         necessary set is performed, after which the application
 *         supplied hook() routine is called.
 * @param None
 * @return None
 */
  .section .text.reset_,"ax",%progbits
  .type reset_, %function
reset_:
  cpsid i
  ldr   r0, =_estack
  mov   sp, r0

/**
 * @brief Configures XOSC, PLL_SYS, and CLOCKS to run the RP2040 system clock at 125 MHz.
 * @details This routine enables the 12 MHz external crystal oscillator (XOSC) and waits
 *          until the STABLE flag asserts. It switches clk_sys glitchlessly onto clk_ref
 *          and routes clk_ref to XOSC so that PLL_SYS can be safely reset and configured.
 *          Next, PLL_SYS is released from reset and configured with REFDIV=1, FBDIV_INT=125
 *          (VCO = 1500 MHz), POSTDIV1=6, and POSTDIV2=2 to produce a 125 MHz system clock.
 *          After waiting for the PLL LOCK flag and powering up the post-dividers, clk_sys
 *          is switched to clksrc_pll_sys with a 1.0 divider and clk_peri is enabled.
 *          Polling loops `xosc_not_ready__reset_`, `sysclk_ref_not_ready__reset_`,
 *          `refclk_not_ready__reset_`, `pll_reset_not_ready__reset_`,
 *          `pll_not_ready__reset_`, and `sysclk_switch_not_ready__reset_` synchronize
 *          each hardware transition before proceeding.
 */

  /* 1. Start 12 MHz External Crystal Oscillator (XOSC) */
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

  /* 2. Switch clk_sys to clk_ref and route clk_ref to XOSC (12 MHz) */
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

  /* 3. Reset and release PLL_SYS via RESETS controller */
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

  /* 4. Configure PLL_SYS: 12 MHz / 1 * 125 = 1500 MHz VCO; / 6 / 2 = 125 MHz */
  ldr   r0, =RP2040_PLL_SYS_BASE
  movs  r1, #1
  str   r1, [r0, #RP2040_PLL_CS_OFFSET]

  movs  r1, #125
  str   r1, [r0, #RP2040_PLL_FBDIV_INT_OFFSET]

  /* Power up main PLL and VCO (clear PD bit 0 and VCOPD bit 3) */
  ldr   r2, =(RP2040_PLL_SYS_BASE + RP2040_REG_ALIAS_CLR_OFFSET)
  movs  r1, #0x09
  str   r1, [r2, #RP2040_PLL_PWR_OFFSET]

  ldr   r3, =0x80000000
pll_not_ready__reset_:
  ldr   r1, [r0, #RP2040_PLL_CS_OFFSET]
  tst   r1, r3
  beq   pll_not_ready__reset_

  /* Configure POSTDIV1=6, POSTDIV2=2 and power up post-dividers (clear bit 5) */
  ldr   r1, =((6 << 16) | (2 << 12))
  str   r1, [r0, #RP2040_PLL_PRIM_OFFSET]

  movs  r1, #(1 << 5)
  str   r1, [r2, #RP2040_PLL_PWR_OFFSET]

  /* 5. Switch clk_sys to clksrc_pll_sys (125 MHz) and enable clk_peri */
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

/**
 * @brief Copy initialized .data section (and .ramfunc routines) from FLASH to SRAM.
 * @details This assembly routine initializes the .data section in SRAM by copying
 *          its values from the corresponding region in FLASH. The .data section holds
 *          initialized global and static variables as well as SRAM-resident routines
 *          (such as QSPI BOOTSEL sampling) that must execute without touching XIP flash.
 * @pre Linker symbols `_sdata`, `_edata`, and `_sidata` must be properly defined
 *      by the linker script. The memory region between `_sdata` and `_edata` in SRAM
 *      will be overwritten with the contents from `_sidata` in FLASH.
 */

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

/**
 * @brief Zero fills the .bss section in SRAM.
 * @details This routine initializes the .bss section in SRAM by setting all its contents to 0.
 *          The .bss section is used to store uninitialized global and static variables, which are
 *          automatically initialized to zero during program startup. This ensures that all uninitialized
 *          variables in the .bss section are properly set to zero before the program begins execution.
 * @note Variables to be initialized with zero go here.
 */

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

/**
 * @brief Call the global initialization hook.
 * @details This routine branches and links to the application entry hook after
 *          low-level clock and SRAM initialization has completed.
 * @see hook()
 */

  cpsie i
  bl    hook
  b     .

  .size reset_, .-reset_
