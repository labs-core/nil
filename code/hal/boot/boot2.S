/*******************************************************************************
 * @file       boot2.S
 * @brief      Second-stage bootloader (boot2) for the RP2040 microcontroller.
 * @details    The RP2040 internal BootROM loads the first 256 bytes of external
 *             QSPI flash into SRAM, verifies its CRC-32/MPEG-2 checksum, and
 *             branches to this routine in Thumb mode.
 *
 *             This stage-2 bootloader configures the Synopsys DesignWare SSI
 *             peripheral for continuous Execute-In-Place (XIP) standard 0x03
 *             SPI reads on the Waveshare RP2040-Zero W25Q16JV flash chip,
 *             relocates SCB->VTOR to the application vector table at
 *             0x10000100, loads the initial Main Stack Pointer, and jumps to
 *             the application reset handler.
 *
 * @note       Must remain position-independent and <= 252 bytes so that the
 *             build pipeline can pad it to 256 bytes with its CRC-32 trailer.
 *
 * @copyright  (C) 2026, Manoel Augusto de Souza Serafim
 *             All rights reserved.
 *
 * @author     Manoel Serafim
 * @email      manoel.serafim@proton.me
 * @github     https://github.com/manoel-serafim
 ******************************************************************************/
.syntax unified
.cpu cortex-m0plus
.thumb

#include "hal/cmsis/registers.h"

.global boot2_
/**
 * @brief  Configures XIP flash reads via SSI and vectors into the application.
 * @param  None
 * @return None
 */
  .section .text.boot2_,"ax",%progbits
  .type boot2_, %function
boot2_:
  ldr   r3, =RP2040_XIP_SSI_BASE

  /* Disable SSI to permit configuration writes */
  movs  r1, #0
  str   r1, [r3, #RP2040_SSI_SSIENR_OFFSET]

  /* SCKDIV = 4 -> 31.25 MHz at 125 MHz clk_sys (W25Q16 0x03 limit: 50 MHz) */
  movs  r1, #4
  str   r1, [r3, #RP2040_SSI_BAUDR_OFFSET]

  /* CTRLR0: SPI_FRF=STD (0 << 21) | DFS_32=31 (31 << 16) | TMOD=EEPROM (3 << 8) */
  ldr   r1, =0x001F0300
  str   r1, [r3, #RP2040_SSI_CTRLR0_OFFSET]

  /* SPI_CTRLR0: XIP_CMD=0x03 (<< 24) | INST_L=8b (2 << 8) | ADDR_L=24b (6 << 2) | 1C1A (0) */
  ldr   r1, =0x03000218
  ldr   r0, =(RP2040_XIP_SSI_BASE + RP2040_SSI_SPI_CTRLR0_OFFSET)
  str   r1, [r0]

  /* CTRLR1: NDF = 0 (single 32-bit frame per XIP read) */
  movs  r1, #0
  str   r1, [r3, #RP2040_SSI_CTRLR1_OFFSET]

  /* Re-enable SSI in continuous XIP mode */
  movs  r1, #1
  str   r1, [r3, #RP2040_SSI_SSIENR_OFFSET]
  dsb
  isb

  /* Relocate VTOR to 0x10000100, load MSP and branch to reset_ (ARMv6-M B3.2.5) */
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
