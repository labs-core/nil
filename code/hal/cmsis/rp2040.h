/**
 * @file      rp2040.h
 * @brief     CMSIS-style RP2040 Device Peripheral Access Layer Header File.
 * @details   Memory-mapped register structures, peripheral instance pointers,
 *            and bitfield definitions for the Raspberry Pi RP2040 dual
 *            Cortex-M0+ microcontroller on the Waveshare RP2040-Zero board.
 *
 * @copyright  (C) 2026, Manoel Augusto de Souza Serafim
 *             All rights reserved.
 *
 * @author     Manoel Serafim
 * @email      manoel.serafim@proton.me
 * @github     https://github.com/manoel-serafim
 */
#ifndef NIL_RP2040_H_
#define NIL_RP2040_H_

#include "types.h"
#include "hal/cmsis/registers.h"

/**
 * @brief Cortex-M0+ SysTick Timer
 */
typedef struct
{
    __IO uint32_t CSR;      /*!< SysTick Control and Status Register, Address offset: 0x00 */
    __IO uint32_t RVR;      /*!< SysTick Reload Value Register,       Address offset: 0x04 */
    __IO uint32_t CVR;      /*!< SysTick Current Value Register,      Address offset: 0x08 */
    __I  uint32_t CALIB;    /*!< SysTick Calibration Value Register,  Address offset: 0x0C */
} SysTick_TypeDef;

/**
 * @brief Subsystem Resets Controller (RESETS)
 */
typedef struct
{
    __IO uint32_t RESET;      /*!< Reset control,      Address offset: 0x00 */
    __IO uint32_t WDSEL;      /*!< Watchdog select,    Address offset: 0x04 */
    __I  uint32_t RESET_DONE; /*!< Reset done status,  Address offset: 0x08 */
} RESETS_TypeDef;

/**
 * @brief User Bank 0 GPIO Status and Control Entry
 */
typedef struct
{
    __I  uint32_t STATUS;   /*!< GPIO status register,  Address offset: 0x00 */
    __IO uint32_t CTRL;     /*!< GPIO control register, Address offset: 0x04 */
} IO_GPIO_TypeDef;

/**
 * @brief User Bank 0 IO Controller (IO_BANK0)
 */
typedef struct
{
    IO_GPIO_TypeDef GPIO[30]; /*!< GPIO0..GPIO29 status and control registers */
} IO_BANK0_TypeDef;

/**
 * @brief QSPI Bank IO Controller (IO_QSPI)
 */
typedef struct
{
    IO_GPIO_TypeDef SCLK;   /*!< QSPI SCLK status/ctrl, Address offset: 0x00 */
    IO_GPIO_TypeDef SS;     /*!< QSPI SS status/ctrl,   Address offset: 0x08 */
    IO_GPIO_TypeDef SD0;    /*!< QSPI SD0 status/ctrl,  Address offset: 0x10 */
    IO_GPIO_TypeDef SD1;    /*!< QSPI SD1 status/ctrl,  Address offset: 0x18 */
    IO_GPIO_TypeDef SD2;    /*!< QSPI SD2 status/ctrl,  Address offset: 0x20 */
    IO_GPIO_TypeDef SD3;    /*!< QSPI SD3 status/ctrl,  Address offset: 0x28 */
} IO_QSPI_TypeDef;

/**
 * @brief User Bank 0 Pad Control (PADS_BANK0)
 */
typedef struct
{
    __IO uint32_t VOLTAGE_SELECT; /*!< Voltage select,      Address offset: 0x00 */
    __IO uint32_t GPIO[30];       /*!< Pad control GPIO0..29, offset: 0x04..0x78 */
    __IO uint32_t SWCLK;          /*!< Pad control SWCLK,   Address offset: 0x7C */
    __IO uint32_t SWD;            /*!< Pad control SWD,     Address offset: 0x80 */
} PADS_BANK0_TypeDef;

/**
 * @brief PIO State Machine Control Block
 */
typedef struct
{
    __IO uint32_t CLKDIV;    /*!< Clock divisor register,          Address offset: 0x00 */
    __IO uint32_t EXECCTRL;  /*!< Execution/behavioural settings,  Address offset: 0x04 */
    __IO uint32_t SHIFTCTRL; /*!< Control behaviour of shift regs, Address offset: 0x08 */
    __I  uint32_t ADDR;      /*!< Current instruction address,     Address offset: 0x0C */
    __IO uint32_t INSTR;     /*!< Currently executing instruction, Address offset: 0x10 */
    __IO uint32_t PINCTRL;   /*!< State machine pin control,       Address offset: 0x14 */
} PIO_SM_TypeDef;

/**
 * @brief Programmable Input/Output Block (PIO0 / PIO1)
 */
typedef struct
{
    __IO uint32_t CTRL;              /*!< PIO control register,           Address offset: 0x000 */
    __I  uint32_t FSTAT;             /*!< FIFO status register,           Address offset: 0x004 */
    __IO uint32_t FDEBUG;            /*!< FIFO debug register,            Address offset: 0x008 */
    __I  uint32_t FLEVEL;            /*!< FIFO levels,                    Address offset: 0x00C */
    __O  uint32_t TXF[4];            /*!< Direct write to TX FIFOs,       Address offset: 0x010 */
    __I  uint32_t RXF[4];            /*!< Direct read from RX FIFOs,      Address offset: 0x020 */
    __IO uint32_t IRQ;               /*!< State machine IRQ flags,        Address offset: 0x030 */
    __O  uint32_t IRQ_FORCE;         /*!< Force IRQ flags,                Address offset: 0x034 */
    __IO uint32_t INPUT_SYNC_BYPASS; /*!< Input synchronizer bypass,      Address offset: 0x038 */
    __I  uint32_t DBG_PADOUT;        /*!< Pad output debug readback,      Address offset: 0x03C */
    __I  uint32_t DBG_PADOE;         /*!< Pad output enable debug,        Address offset: 0x040 */
    __I  uint32_t DBG_CFGINFO;       /*!< PIO hardware configuration,     Address offset: 0x044 */
    __O  uint32_t INSTR_MEM[32];     /*!< Instruction memory 0..31,       Address offset: 0x048 */
    PIO_SM_TypeDef SM[4];            /*!< State machines 0..3,            Address offset: 0x0C8 */
} PIO_TypeDef;

/**
 * @brief Single-Cycle IO Block (SIO)
 */
typedef struct
{
    __I  uint32_t CPUID;          /*!< Processor core identifier,     Address offset: 0x00 */
    __I  uint32_t GPIO_IN;        /*!< Input value for GPIO pins,     Address offset: 0x04 */
    __I  uint32_t GPIO_HI_IN;     /*!< Input value for QSPI pins,     Address offset: 0x08 */
    uint32_t      RESERVED0;      /*!< Reserved,                      Address offset: 0x0C */
    __IO uint32_t GPIO_OUT;       /*!< GPIO output value,             Address offset: 0x10 */
    __O  uint32_t GPIO_OUT_SET;   /*!< GPIO output value set,         Address offset: 0x14 */
    __O  uint32_t GPIO_OUT_CLR;   /*!< GPIO output value clear,       Address offset: 0x18 */
    __O  uint32_t GPIO_OUT_XOR;   /*!< GPIO output value XOR,         Address offset: 0x1C */
    __IO uint32_t GPIO_OE;        /*!< GPIO output enable,            Address offset: 0x20 */
    __O  uint32_t GPIO_OE_SET;    /*!< GPIO output enable set,        Address offset: 0x24 */
    __O  uint32_t GPIO_OE_CLR;    /*!< GPIO output enable clear,      Address offset: 0x28 */
    __O  uint32_t GPIO_OE_XOR;    /*!< GPIO output enable XOR,        Address offset: 0x2C */
} SIO_TypeDef;

/* === Peripheral Instance Pointers === */
#define SYSTICK         ((SysTick_TypeDef *)(RP2040_PPB_BASE + RP2040_PPB_SYST_CSR_OFFSET))
#define RESETS          ((RESETS_TypeDef *)(RP2040_RESETS_BASE))
#define RESETS_CLR      ((RESETS_TypeDef *)(RP2040_RESETS_BASE + RP2040_REG_ALIAS_CLR_OFFSET))
#define IO_BANK0        ((IO_BANK0_TypeDef *)(RP2040_IO_BANK0_BASE))
#define IO_QSPI         ((IO_QSPI_TypeDef *)(RP2040_IO_QSPI_BASE))
#define PADS_BANK0      ((PADS_BANK0_TypeDef *)(RP2040_PADS_BANK0_BASE))
#define PIO0            ((PIO_TypeDef *)(RP2040_PIO0_BASE))
#define SIO             ((SIO_TypeDef *)(RP2040_SIO_BASE))

/* === SysTick CSR Bitfields === */
#define SYSTICK_CSR_ENABLE_BIT      (1U << 0)
#define SYSTICK_CSR_TICKINT_BIT     (1U << 1)
#define SYSTICK_CSR_CLKSOURCE_BIT   (1U << 2)

/* === IO_BANK0 / PADS_BANK0 Bitfields === */
#define IO_BANK0_FUNCSEL_SIO        (5U)
#define IO_BANK0_FUNCSEL_PIO0       (6U)

#define PADS_BANK0_SLEWFAST_BIT     (1U << 0)
#define PADS_BANK0_SCHMITT_BIT      (1U << 1)
#define PADS_BANK0_PDE_BIT          (1U << 2)
#define PADS_BANK0_PUE_BIT          (1U << 3)
#define PADS_BANK0_DRIVE_4MA        (1U << 4)
#define PADS_BANK0_IE_BIT           (1U << 6)
#define PADS_BANK0_OD_BIT           (1U << 7)

/* === IO_QSPI OEOVER & SIO QSPI_SS Bitfields === */
#define IO_QSPI_OEOVER_LSB          (12U)
#define IO_QSPI_OEOVER_DISABLE      (2U << IO_QSPI_OEOVER_LSB)
#define IO_QSPI_OEOVER_MASK         (3U << IO_QSPI_OEOVER_LSB)
#define SIO_GPIO_HI_IN_QSPI_SS_BIT  (1U << 1)

/* === PIO Control & State Machine Bitfields === */
#define PIO_CTRL_SM0_ENABLE_BIT         (1U << 0)
#define PIO_CTRL_SM0_RESTART_BIT        (1U << 4)
#define PIO_CTRL_SM0_CLKDIV_RESTART_BIT (1U << 8)

#define PIO_FSTAT_TXFULL_SM0_BIT        (1U << 16)
#define PIO_FSTAT_TXEMPTY_SM0_BIT       (1U << 24)

#define PIO_SM_CLKDIV_INT_LSB           (16U)
#define PIO_SM_CLKDIV_FRAC_LSB          (8U)

#define PIO_SM_EXECCTRL_WRAP_BOTTOM_LSB (7U)
#define PIO_SM_EXECCTRL_WRAP_TOP_LSB    (12U)

#define PIO_SM_SHIFTCTRL_AUTOPULL_BIT   (1U << 17)
#define PIO_SM_SHIFTCTRL_OUT_SHIFTDIR_L (0U << 19)
#define PIO_SM_SHIFTCTRL_PULL_THRESH_LSB (25U)
#define PIO_SM_SHIFTCTRL_FJOIN_TX_BIT   (1U << 30)

#define PIO_SM_PINCTRL_SET_BASE_LSB     (5U)
#define PIO_SM_PINCTRL_SIDESET_BASE_LSB (10U)
#define PIO_SM_PINCTRL_SET_COUNT_LSB    (26U)
#define PIO_SM_PINCTRL_SIDESET_COUNT_LSB (29U)

/* === Board-Specific Pin Assignments (Waveshare RP2040-Zero) === */
#define RP2040_ZERO_WS2812_PIN          (16U)
#define RP2040_SYS_CLK_HZ               (125000000U)

#endif // NIL_RP2040_H_
