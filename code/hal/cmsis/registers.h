/**
 * @file      registers.h
 * @brief     Assembly-safe RP2040 peripheral base addresses and register offsets.
 * @details   This header exposes raw memory-mapped peripheral base addresses,
 *            atomic alias offsets, and register byte offsets used by both
 *            ARMv6-M assembly startup code (`boot2.S`, `reset.S`) and C HAL code.
 *
 * @copyright  (C) 2026, Manoel Augusto de Souza Serafim
 *             All rights reserved.
 *
 * @author     Manoel Serafim
 * @email      manoel.serafim@proton.me
 * @github     https://github.com/manoel-serafim
 */
#ifndef NIL_REGISTERS_H_
#define NIL_REGISTERS_H_

/* === RP2040 Atomic Register Alias Offsets === */
#define RP2040_REG_ALIAS_XOR_OFFSET     0x1000
#define RP2040_REG_ALIAS_SET_OFFSET     0x2000
#define RP2040_REG_ALIAS_CLR_OFFSET     0x3000

/* === Memory & Core Peripheral Base Addresses === */
#define RP2040_XIP_BASE                 0x10000000
#define RP2040_XIP_SSI_BASE             0x18000000
#define RP2040_CLOCKS_BASE              0x40008000
#define RP2040_RESETS_BASE              0x4000C000
#define RP2040_IO_BANK0_BASE            0x40014000
#define RP2040_IO_QSPI_BASE             0x40018000
#define RP2040_PADS_BANK0_BASE          0x4001C000
#define RP2040_XOSC_BASE                0x40024000
#define RP2040_PLL_SYS_BASE             0x40028000
#define RP2040_PLL_USB_BASE             0x4002C000
#define RP2040_USBCTRL_DPRAM_BASE       0x50100000
#define RP2040_USBCTRL_REGS_BASE        0x50110000
#define RP2040_PIO0_BASE                0x50200000
#define RP2040_SIO_BASE                 0xD0000000
#define RP2040_PPB_BASE                 0xE0000000

/* === Cortex-M0+ PPB Register Offsets === */
#define RP2040_PPB_SYST_CSR_OFFSET      0xE010
#define RP2040_PPB_SYST_RVR_OFFSET      0xE014
#define RP2040_PPB_SYST_CVR_OFFSET      0xE018
#define RP2040_PPB_NVIC_ISER_OFFSET     0xE100
#define RP2040_PPB_NVIC_ICER_OFFSET     0xE180
#define RP2040_PPB_NVIC_ICPR_OFFSET     0xE280
#define RP2040_PPB_VTOR_OFFSET          0xED08

/* === XIP SSI Register Offsets === */
#define RP2040_SSI_CTRLR0_OFFSET        0x00
#define RP2040_SSI_CTRLR1_OFFSET        0x04
#define RP2040_SSI_SSIENR_OFFSET        0x08
#define RP2040_SSI_BAUDR_OFFSET         0x14
#define RP2040_SSI_SPI_CTRLR0_OFFSET    0xF4

/* === XOSC Register Offsets === */
#define RP2040_XOSC_CTRL_OFFSET         0x00
#define RP2040_XOSC_STATUS_OFFSET       0x04
#define RP2040_XOSC_STARTUP_OFFSET      0x0C

/* === PLL_SYS Register Offsets === */
#define RP2040_PLL_CS_OFFSET            0x00
#define RP2040_PLL_PWR_OFFSET           0x04
#define RP2040_PLL_FBDIV_INT_OFFSET     0x08
#define RP2040_PLL_PRIM_OFFSET          0x0C

/* === CLOCKS Register Offsets === */
#define RP2040_CLK_REF_CTRL_OFFSET      0x30
#define RP2040_CLK_REF_DIV_OFFSET       0x34
#define RP2040_CLK_REF_SELECTED_OFFSET  0x38
#define RP2040_CLK_SYS_CTRL_OFFSET      0x3C
#define RP2040_CLK_SYS_DIV_OFFSET       0x40
#define RP2040_CLK_SYS_SELECTED_OFFSET  0x44
#define RP2040_CLK_PERI_CTRL_OFFSET     0x48
#define RP2040_CLK_USB_CTRL_OFFSET      0x54
#define RP2040_CLK_USB_DIV_OFFSET       0x58

/* === RESETS Register Offsets & Bitmasks === */
#define RP2040_RESETS_RESET_OFFSET      0x00
#define RP2040_RESETS_WDSEL_OFFSET      0x04
#define RP2040_RESETS_RESET_DONE_OFFSET 0x08

#define RP2040_RESET_IO_BANK0_BIT       (1 << 5)
#define RP2040_RESET_PADS_BANK0_BIT     (1 << 8)
#define RP2040_RESET_PIO0_BIT           (1 << 10)
#define RP2040_RESET_PLL_SYS_BIT        (1 << 12)
#define RP2040_RESET_PLL_USB_BIT        (1 << 13)
#define RP2040_RESET_USBCTRL_BIT        (1 << 24)

/* === External IRQ Bitmasks (NVIC) === */
#define RP2040_IRQ_USBCTRL_BIT          (1 << 5)

/* === IO_QSPI & SIO Registers for BOOTSEL Sampling === */
#define RP2040_IO_QSPI_SS_CTRL_ADDR     (RP2040_IO_QSPI_BASE + 0x0C)
#define RP2040_IO_QSPI_SS_CTRL_SET      (RP2040_IO_QSPI_SS_CTRL_ADDR + RP2040_REG_ALIAS_SET_OFFSET)
#define RP2040_IO_QSPI_SS_CTRL_CLR      (RP2040_IO_QSPI_SS_CTRL_ADDR + RP2040_REG_ALIAS_CLR_OFFSET)
#define RP2040_SIO_GPIO_HI_IN_ADDR      (RP2040_SIO_BASE + 0x08)

#endif // NIL_REGISTERS_H_
