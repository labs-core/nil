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
    __I uint32_t CALIB;     /*!< SysTick Calibration Value Register,  Address offset: 0x0C */
} SysTick_TypeDef;

/**
 * @brief Subsystem Resets Controller (RESETS)
 */
typedef struct
{
    __IO uint32_t RESET;      /*!< Reset control,      Address offset: 0x00 */
    __IO uint32_t WDSEL;      /*!< Watchdog select,    Address offset: 0x04 */
    __I uint32_t RESET_DONE;  /*!< Reset done status,  Address offset: 0x08 */
} RESETS_TypeDef;

/**
 * @brief User Bank 0 GPIO Status and Control Entry
 */
typedef struct
{
    __I uint32_t STATUS;    /*!< GPIO status register,  Address offset: 0x00 */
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
    __I uint32_t ADDR;       /*!< Current instruction address,     Address offset: 0x0C */
    __IO uint32_t INSTR;     /*!< Currently executing instruction, Address offset: 0x10 */
    __IO uint32_t PINCTRL;   /*!< State machine pin control,       Address offset: 0x14 */
} PIO_SM_TypeDef;

/**
 * @brief Programmable Input/Output Block (PIO0 / PIO1)
 */
typedef struct
{
    __IO uint32_t CTRL;              /*!< PIO control register,           Address offset: 0x000 */
    __I uint32_t FSTAT;              /*!< FIFO status register,           Address offset: 0x004 */
    __IO uint32_t FDEBUG;            /*!< FIFO debug register,            Address offset: 0x008 */
    __I uint32_t FLEVEL;             /*!< FIFO levels,                    Address offset: 0x00C */
    __O uint32_t TXF[4];             /*!< Direct write to TX FIFOs,       Address offset: 0x010 */
    __I uint32_t RXF[4];             /*!< Direct read from RX FIFOs,      Address offset: 0x020 */
    __IO uint32_t IRQ;               /*!< State machine IRQ flags,        Address offset: 0x030 */
    __O uint32_t IRQ_FORCE;          /*!< Force IRQ flags,                Address offset: 0x034 */
    __IO uint32_t INPUT_SYNC_BYPASS; /*!< Input synchronizer bypass,      Address offset: 0x038 */
    __I uint32_t DBG_PADOUT;         /*!< Pad output debug readback,      Address offset: 0x03C */
    __I uint32_t DBG_PADOE;          /*!< Pad output enable debug,        Address offset: 0x040 */
    __I uint32_t DBG_CFGINFO;        /*!< PIO hardware configuration,     Address offset: 0x044 */
    __O uint32_t INSTR_MEM[32];      /*!< Instruction memory 0..31,       Address offset: 0x048 */
    PIO_SM_TypeDef SM[4];            /*!< State machines 0..3,            Address offset: 0x0C8 */
} PIO_TypeDef;

/**
 * @brief Single-Cycle IO Block (SIO)
 */
typedef struct
{
    __I uint32_t CPUID;           /*!< Processor core identifier,     Address offset: 0x00 */
    __I uint32_t GPIO_IN;         /*!< Input value for GPIO pins,     Address offset: 0x04 */
    __I uint32_t GPIO_HI_IN;      /*!< Input value for QSPI pins,     Address offset: 0x08 */
    uint32_t RESERVED0;           /*!< Reserved,                      Address offset: 0x0C */
    __IO uint32_t GPIO_OUT;       /*!< GPIO output value,             Address offset: 0x10 */
    __O uint32_t GPIO_OUT_SET;    /*!< GPIO output value set,         Address offset: 0x14 */
    __O uint32_t GPIO_OUT_CLR;    /*!< GPIO output value clear,       Address offset: 0x18 */
    __O uint32_t GPIO_OUT_XOR;    /*!< GPIO output value XOR,         Address offset: 0x1C */
    __IO uint32_t GPIO_OE;        /*!< GPIO output enable,            Address offset: 0x20 */
    __O uint32_t GPIO_OE_SET;     /*!< GPIO output enable set,        Address offset: 0x24 */
    __O uint32_t GPIO_OE_CLR;     /*!< GPIO output enable clear,      Address offset: 0x28 */
    __O uint32_t GPIO_OE_XOR;     /*!< GPIO output enable XOR,        Address offset: 0x2C */
} SIO_TypeDef;

/**
 * @brief Phase-Locked Loop Controller (PLL_SYS / PLL_USB)
 */
typedef struct
{
    __IO uint32_t CS;        /*!< Control and status,             Address offset: 0x00 */
    __IO uint32_t PWR;       /*!< Controls the PLL power modes,   Address offset: 0x04 */
    __IO uint32_t FBDIV_INT; /*!< Feedback divisor,               Address offset: 0x08 */
    __IO uint32_t PRIM;      /*!< Post-dividers for primary out,  Address offset: 0x0C */
} PLL_TypeDef;

/**
 * @brief USB Endpoint IN/OUT Register Pair in DPRAM
 */
typedef struct
{
    __IO uint32_t IN;  /*!< Endpoint IN control or buffer control register  */
    __IO uint32_t OUT; /*!< Endpoint OUT control or buffer control register */
} USB_EP_Pair_TypeDef;

/**
 * @brief USB Device Dual-Port SRAM (USBCTRL_DPRAM, 4 KB @ 0x50100000)
 */
typedef struct
{
    __I uint8_t SETUP_PACKET[8];          /*!< Setup packet buffer,            Address offset: 0x000 */
    USB_EP_Pair_TypeDef EP_CTRL[15];      /*!< Endpoint 1..15 control,         Address offset: 0x008 */
    USB_EP_Pair_TypeDef EP_BUF_CTRL[16];  /*!< Endpoint 0..15 buffer control,  Address offset: 0x080 */
    __IO uint8_t EP0_BUF_A[64];           /*!< EP0 fixed data buffer A,        Address offset: 0x100 */
    __IO uint8_t EP0_BUF_B[64];           /*!< EP0 fixed data buffer B,        Address offset: 0x140 */
    __IO uint8_t EPX_DATA[3712];          /*!< EP1..EP15 data buffer pool,     Address offset: 0x180 */
} USBCTRL_DPRAM_TypeDef;

/**
 * @brief USB 1.1 Controller Register Block (USBCTRL_REGS @ 0x50110000)
 */
typedef struct
{
    __IO uint32_t ADDR_ENDP;              /*!< Device address & endpoint ctrl, Address offset: 0x00 */
    __IO uint32_t ADDR_ENDP_HOST[15];     /*!< Host interrupt endpoints 1..15, Address offset: 0x04 */
    __IO uint32_t MAIN_CTRL;              /*!< Main control register,          Address offset: 0x40 */
    __IO uint32_t SOF_WR;                 /*!< Set the SOF (host mode),        Address offset: 0x44 */
    __I uint32_t SOF_RD;                  /*!< Read the last SOF frame number, Address offset: 0x48 */
    __IO uint32_t SIE_CTRL;               /*!< SIE control register,           Address offset: 0x4C */
    __IO uint32_t SIE_STATUS;             /*!< SIE status register,            Address offset: 0x50 */
    __IO uint32_t INT_EP_CTRL;            /*!< Interrupt endpoint control,     Address offset: 0x54 */
    __IO uint32_t BUFF_STATUS;            /*!< Buffer status register,         Address offset: 0x58 */
    __IO uint32_t BUFF_CPU_SHOULD_HANDLE; /*!< Double-buffer CPU ownership,    Address offset: 0x5C */
    __IO uint32_t EP_ABORT;               /*!< Device endpoint abort,          Address offset: 0x60 */
    __IO uint32_t EP_ABORT_DONE;          /*!< Device endpoint abort done,     Address offset: 0x64 */
    __IO uint32_t EP_STALL_ARM;           /*!< Device EP0 stall arm,           Address offset: 0x68 */
    __IO uint32_t NAK_POLL;               /*!< Host NAK polling interval,      Address offset: 0x6C */
    __IO uint32_t EP_STATUS_STALL_NAK;    /*!< Device stall/NAK status,        Address offset: 0x70 */
    __IO uint32_t USB_MUXING;             /*!< PHY muxing control,             Address offset: 0x74 */
    __IO uint32_t USB_PWR;                /*!< USB power/VBUS overrides,       Address offset: 0x78 */
    __IO uint32_t USBPHY_DIRECT;          /*!< Direct PHY pin control,         Address offset: 0x7C */
    __IO uint32_t USBPHY_DIRECT_OVERRIDE; /*!< Direct PHY override enable,     Address offset: 0x80 */
    __IO uint32_t USBPHY_TRIM;            /*!< PHY pull-down trim,             Address offset: 0x84 */
    uint32_t RESERVED0;                   /*!< Reserved,                       Address offset: 0x88 */
    __I uint32_t INTR;                    /*!< Raw interrupts,                 Address offset: 0x8C */
    __IO uint32_t INTE;                   /*!< Interrupt enable,               Address offset: 0x90 */
    __IO uint32_t INTF;                   /*!< Interrupt force,                Address offset: 0x94 */
    __I uint32_t INTS;                    /*!< Interrupt status after masking, Address offset: 0x98 */
} USBCTRL_REGS_TypeDef;

/* === Peripheral Instance Pointers === */
#define SYSTICK         ((SysTick_TypeDef *) (RP2040_PPB_BASE + RP2040_PPB_SYST_CSR_OFFSET))
#define NVIC_ISER       ((__IO uint32_t *) (RP2040_PPB_BASE + RP2040_PPB_NVIC_ISER_OFFSET))
#define NVIC_ICER       ((__IO uint32_t *) (RP2040_PPB_BASE + RP2040_PPB_NVIC_ICER_OFFSET))
#define NVIC_ICPR       ((__IO uint32_t *) (RP2040_PPB_BASE + RP2040_PPB_NVIC_ICPR_OFFSET))
#define RESETS          ((RESETS_TypeDef *) (RP2040_RESETS_BASE))
#define RESETS_SET      ((RESETS_TypeDef *) (RP2040_RESETS_BASE + RP2040_REG_ALIAS_SET_OFFSET))
#define RESETS_CLR      ((RESETS_TypeDef *) (RP2040_RESETS_BASE + RP2040_REG_ALIAS_CLR_OFFSET))
#define PLL_USB         ((PLL_TypeDef *) (RP2040_PLL_USB_BASE))
#define PLL_USB_CLR     ((PLL_TypeDef *) (RP2040_PLL_USB_BASE + RP2040_REG_ALIAS_CLR_OFFSET))
#define CLK_USB_CTRL    ((__IO uint32_t *) (RP2040_CLOCKS_BASE + RP2040_CLK_USB_CTRL_OFFSET))
#define CLK_USB_DIV     ((__IO uint32_t *) (RP2040_CLOCKS_BASE + RP2040_CLK_USB_DIV_OFFSET))
#define IO_BANK0        ((IO_BANK0_TypeDef *) (RP2040_IO_BANK0_BASE))
#define IO_QSPI         ((IO_QSPI_TypeDef *) (RP2040_IO_QSPI_BASE))
#define PADS_BANK0      ((PADS_BANK0_TypeDef *) (RP2040_PADS_BANK0_BASE))
#define USBCTRL_DPRAM   ((USBCTRL_DPRAM_TypeDef *) (RP2040_USBCTRL_DPRAM_BASE))
#define USBCTRL         ((USBCTRL_REGS_TypeDef *) (RP2040_USBCTRL_REGS_BASE))
#define USBCTRL_SET     ((USBCTRL_REGS_TypeDef *) (RP2040_USBCTRL_REGS_BASE + RP2040_REG_ALIAS_SET_OFFSET))
#define USBCTRL_CLR     ((USBCTRL_REGS_TypeDef *) (RP2040_USBCTRL_REGS_BASE + RP2040_REG_ALIAS_CLR_OFFSET))
#define PIO0            ((PIO_TypeDef *) (RP2040_PIO0_BASE))
#define SIO             ((SIO_TypeDef *) (RP2040_SIO_BASE))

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

/* === PLL & CLK_USB Bitfields === */
#define PLL_CS_LOCK_BIT                 (1U << 31)
#define PLL_PWR_PD_BIT                  (1U << 0)
#define PLL_PWR_VCOPD_BIT               (1U << 3)
#define PLL_PWR_POSTDIVPD_BIT           (1U << 5)
#define PLL_PRIM_POSTDIV1_LSB           (16U)
#define PLL_PRIM_POSTDIV2_LSB           (12U)

#define CLK_USB_CTRL_ENABLE_BIT         (1U << 11)
#define CLK_USB_DIV_INT_1               (0x00000100U)

/* === USBCTRL Register & DPRAM Bitfields === */
#define USB_MAIN_CTRL_CONTROLLER_EN_BIT (1U << 0)

#define USB_SIE_CTRL_PULLUP_EN_BIT      (1U << 16)
#define USB_SIE_CTRL_EP0_INT_1BUF_BIT   (1U << 29)

#define USB_SIE_STATUS_SETUP_REC_BIT    (1U << 17)
#define USB_SIE_STATUS_BUS_RESET_BIT    (1U << 19)

#define USB_EP_STALL_ARM_EP0_IN_BIT     (1U << 0)
#define USB_EP_STALL_ARM_EP0_OUT_BIT    (1U << 1)

#define USB_MUXING_TO_PHY_BIT           (1U << 0)
#define USB_MUXING_SOFTCON_BIT          (1U << 3)

#define USB_PWR_VBUS_DETECT_BIT         (1U << 2)
#define USB_PWR_VBUS_DETECT_OVR_EN_BIT  (1U << 3)

#define USB_INTS_BUFF_STATUS_BIT        (1U << 4)
#define USB_INTS_BUS_RESET_BIT          (1U << 12)
#define USB_INTS_SETUP_REQ_BIT          (1U << 16)

#define USB_BUFF_STATUS_EP0_IN_BIT      (1U << 0)
#define USB_BUFF_STATUS_EP0_OUT_BIT     (1U << 1)
#define USB_BUFF_STATUS_EP1_IN_BIT      (1U << 2)
#define USB_BUFF_STATUS_EP2_IN_BIT      (1U << 4)

#define USB_EP_CTRL_ENABLE_BIT          (1U << 31)
#define USB_EP_CTRL_INT_PER_BUFF_BIT    (1U << 29)
#define USB_EP_CTRL_TYPE_INTERRUPT      (3U << 26)
#define USB_EP1_IN_DPRAM_OFFSET         (0x0180U)
#define USB_EP2_IN_DPRAM_OFFSET         (0x0200U)

#define USB_BUF_CTRL_LEN_MASK           (0x03FFU)
#define USB_BUF_CTRL_AVAIL_BIT          (1U << 10)
#define USB_BUF_CTRL_STALL_BIT          (1U << 11)
#define USB_BUF_CTRL_DATA1_PID_BIT      (1U << 13)
#define USB_BUF_CTRL_FULL_BIT           (1U << 15)

/* === Board-Specific Pin Assignments (Waveshare RP2040-Zero) === */
#define RP2040_ZERO_WS2812_PIN          (16U)
#define RP2040_SYS_CLK_HZ               (125000000U)

#endif // NIL_RP2040_H_
