/*
 * Copyright (C) 2026 Manoel Augusto de Souza Serafim - Core Labs
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
/* (C) 2026 Manoel Serafim — RP2040 memory-mapped peripheral definitions */
#ifndef NIL_RP2040_H_
#define NIL_RP2040_H_

#include "types.h"
#include "macro.h"
#include "hal/cmsis/registers.h"

typedef struct
{
    __IO uint32_t CSR;
    __IO uint32_t RVR;
    __IO uint32_t CVR;
    __I  uint32_t CALIB;
} SysTick_TypeDef;

typedef struct
{
    __IO uint32_t RESET;
    __IO uint32_t WDSEL;
    __I  uint32_t RESET_DONE;
} RESETS_TypeDef;

typedef struct
{
    __I  uint32_t STATUS;
    __IO uint32_t CTRL;
} IO_GPIO_TypeDef;

typedef struct
{
    IO_GPIO_TypeDef GPIO[30];
} IO_BANK0_TypeDef;

typedef struct
{
    IO_GPIO_TypeDef SCLK;
    IO_GPIO_TypeDef SS;
    IO_GPIO_TypeDef SD0;
    IO_GPIO_TypeDef SD1;
    IO_GPIO_TypeDef SD2;
    IO_GPIO_TypeDef SD3;
} IO_QSPI_TypeDef;

typedef struct
{
    __IO uint32_t VOLTAGE_SELECT;
    __IO uint32_t GPIO[30];
    __IO uint32_t SWCLK;
    __IO uint32_t SWD;
} PADS_BANK0_TypeDef;

typedef struct
{
    __IO uint32_t CLKDIV;
    __IO uint32_t EXECCTRL;
    __IO uint32_t SHIFTCTRL;
    __I  uint32_t ADDR;
    __IO uint32_t INSTR;
    __IO uint32_t PINCTRL;
} PIO_SM_TypeDef;

typedef struct
{
    __IO uint32_t CTRL;
    __I  uint32_t FSTAT;
    __IO uint32_t FDEBUG;
    __I  uint32_t FLEVEL;
    __O  uint32_t TXF[4];
    __I  uint32_t RXF[4];
    __IO uint32_t IRQ;
    __O  uint32_t IRQ_FORCE;
    __IO uint32_t INPUT_SYNC_BYPASS;
    __I  uint32_t DBG_PADOUT;
    __I  uint32_t DBG_PADOE;
    __I  uint32_t DBG_CFGINFO;
    __O  uint32_t INSTR_MEM[32];
    PIO_SM_TypeDef SM[4];
} PIO_TypeDef;

typedef struct
{
    __I  uint32_t CPUID;
    __I  uint32_t GPIO_IN;
    __I  uint32_t GPIO_HI_IN;
    uint32_t      RESERVED0;
    __IO uint32_t GPIO_OUT;
    __O  uint32_t GPIO_OUT_SET;
    __O  uint32_t GPIO_OUT_CLR;
    __O  uint32_t GPIO_OUT_XOR;
    __IO uint32_t GPIO_OE;
    __O  uint32_t GPIO_OE_SET;
    __O  uint32_t GPIO_OE_CLR;
    __O  uint32_t GPIO_OE_XOR;
} SIO_TypeDef;

typedef struct
{
    __IO uint32_t CS;
    __IO uint32_t PWR;
    __IO uint32_t FBDIV_INT;
    __IO uint32_t PRIM;
} PLL_TypeDef;

typedef struct
{
    __IO uint32_t IN;
    __IO uint32_t OUT;
} USB_EP_Pair_TypeDef;

typedef struct
{
    __I  uint8_t        SETUP_PACKET[8];
    USB_EP_Pair_TypeDef EP_CTRL[15];
    USB_EP_Pair_TypeDef EP_BUF_CTRL[16];
    __IO uint8_t        EP0_BUF_A[64];
    __IO uint8_t        EP0_BUF_B[64];
    __IO uint8_t        EPX_DATA[3712];
} USBCTRL_DPRAM_TypeDef;

typedef struct
{
    __IO uint32_t ADDR_ENDP;
    __IO uint32_t ADDR_ENDP_HOST[15];
    __IO uint32_t MAIN_CTRL;
    __IO uint32_t SOF_WR;
    __I  uint32_t SOF_RD;
    __IO uint32_t SIE_CTRL;
    __IO uint32_t SIE_STATUS;
    __IO uint32_t INT_EP_CTRL;
    __IO uint32_t BUFF_STATUS;
    __IO uint32_t BUFF_CPU_SHOULD_HANDLE;
    __IO uint32_t EP_ABORT;
    __IO uint32_t EP_ABORT_DONE;
    __IO uint32_t EP_STALL_ARM;
    __IO uint32_t NAK_POLL;
    __IO uint32_t EP_STATUS_STALL_NAK;
    __IO uint32_t USB_MUXING;
    __IO uint32_t USB_PWR;
    __IO uint32_t USBPHY_DIRECT;
    __IO uint32_t USBPHY_DIRECT_OVERRIDE;
    __IO uint32_t USBPHY_TRIM;
    uint32_t      RESERVED0;
    __I  uint32_t INTR;
    __IO uint32_t INTE;
    __IO uint32_t INTF;
    __I  uint32_t INTS;
} USBCTRL_REGS_TypeDef;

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
#define IO_QSPI_SET     ((IO_QSPI_TypeDef *) (RP2040_IO_QSPI_BASE + RP2040_REG_ALIAS_SET_OFFSET))
#define IO_QSPI_CLR     ((IO_QSPI_TypeDef *) (RP2040_IO_QSPI_BASE + RP2040_REG_ALIAS_CLR_OFFSET))
#define PADS_BANK0      ((PADS_BANK0_TypeDef *) (RP2040_PADS_BANK0_BASE))
#define USBCTRL_DPRAM   ((USBCTRL_DPRAM_TypeDef *) (RP2040_USBCTRL_DPRAM_BASE))
#define USBCTRL         ((USBCTRL_REGS_TypeDef *) (RP2040_USBCTRL_REGS_BASE))
#define USBCTRL_SET     ((USBCTRL_REGS_TypeDef *) (RP2040_USBCTRL_REGS_BASE + RP2040_REG_ALIAS_SET_OFFSET))
#define USBCTRL_CLR     ((USBCTRL_REGS_TypeDef *) (RP2040_USBCTRL_REGS_BASE + RP2040_REG_ALIAS_CLR_OFFSET))
#define PIO0            ((PIO_TypeDef *) (RP2040_PIO0_BASE))
#define SIO             ((SIO_TypeDef *) (RP2040_SIO_BASE))

#define SYSTICK_CSR_ENABLE_BIT          NIL_BIT(0)
#define SYSTICK_CSR_TICKINT_BIT         NIL_BIT(1)
#define SYSTICK_CSR_CLKSOURCE_BIT       NIL_BIT(2)

#define IO_BANK0_FUNCSEL_SIO            (5U)
#define IO_BANK0_FUNCSEL_PIO0           (6U)

#define PADS_BANK0_SLEWFAST_BIT         NIL_BIT(0)
#define PADS_BANK0_SCHMITT_BIT          NIL_BIT(1)
#define PADS_BANK0_PDE_BIT              NIL_BIT(2)
#define PADS_BANK0_PUE_BIT              NIL_BIT(3)
#define PADS_BANK0_DRIVE_4MA            NIL_BIT(4)
#define PADS_BANK0_IE_BIT               NIL_BIT(6)
#define PADS_BANK0_OD_BIT               NIL_BIT(7)

#define IO_QSPI_OEOVER_LSB              (12U)
#define IO_QSPI_OEOVER_DISABLE          (2U << IO_QSPI_OEOVER_LSB)
#define IO_QSPI_OEOVER_MASK             (3U << IO_QSPI_OEOVER_LSB)
#define SIO_GPIO_HI_IN_QSPI_SS_BIT      NIL_BIT(1)

#define PIO_CTRL_SM0_ENABLE_BIT         NIL_BIT(0)
#define PIO_CTRL_SM0_RESTART_BIT        NIL_BIT(4)
#define PIO_CTRL_SM0_CLKDIV_RESTART_BIT NIL_BIT(8)

#define PIO_FSTAT_TXFULL_SM0_BIT        NIL_BIT(16)
#define PIO_FSTAT_TXEMPTY_SM0_BIT       NIL_BIT(24)

#define PIO_SM_CLKDIV_INT_LSB           (16U)
#define PIO_SM_CLKDIV_FRAC_LSB          (8U)

#define PIO_SM_EXECCTRL_WRAP_BOTTOM_LSB (7U)
#define PIO_SM_EXECCTRL_WRAP_TOP_LSB    (12U)

#define PIO_SM_SHIFTCTRL_AUTOPULL_BIT   NIL_BIT(17)
#define PIO_SM_SHIFTCTRL_OUT_SHIFTDIR_L (0U << 19)
#define PIO_SM_SHIFTCTRL_PULL_THRESH_LSB (25U)
#define PIO_SM_SHIFTCTRL_FJOIN_TX_BIT   NIL_BIT(30)

#define PIO_SM_PINCTRL_SET_BASE_LSB     (5U)
#define PIO_SM_PINCTRL_SIDESET_BASE_LSB (10U)
#define PIO_SM_PINCTRL_SET_COUNT_LSB    (26U)
#define PIO_SM_PINCTRL_SIDESET_COUNT_LSB (29U)

#define PLL_CS_LOCK_BIT                 NIL_BIT(31)
#define PLL_PWR_PD_BIT                  NIL_BIT(0)
#define PLL_PWR_VCOPD_BIT               NIL_BIT(3)
#define PLL_PWR_POSTDIVPD_BIT           NIL_BIT(5)
#define PLL_PRIM_POSTDIV1_LSB           (16U)
#define PLL_PRIM_POSTDIV2_LSB           (12U)

#define CLK_USB_CTRL_ENABLE_BIT         NIL_BIT(11)
#define CLK_USB_DIV_INT_1               (0x00000100U)

#define USB_MAIN_CTRL_CONTROLLER_EN_BIT NIL_BIT(0)

#define USB_SIE_CTRL_PULLUP_EN_BIT      NIL_BIT(16)
#define USB_SIE_CTRL_EP0_INT_1BUF_BIT   NIL_BIT(29)

#define USB_SIE_STATUS_SETUP_REC_BIT    NIL_BIT(17)
#define USB_SIE_STATUS_BUS_RESET_BIT    NIL_BIT(19)

#define USB_EP_STALL_ARM_EP0_IN_BIT     NIL_BIT(0)
#define USB_EP_STALL_ARM_EP0_OUT_BIT    NIL_BIT(1)

#define USB_MUXING_TO_PHY_BIT           NIL_BIT(0)
#define USB_MUXING_SOFTCON_BIT          NIL_BIT(3)

#define USB_PWR_VBUS_DETECT_BIT         NIL_BIT(2)
#define USB_PWR_VBUS_DETECT_OVR_EN_BIT  NIL_BIT(3)

#define USB_INTS_BUFF_STATUS_BIT        NIL_BIT(4)
#define USB_INTS_BUS_RESET_BIT          NIL_BIT(12)
#define USB_INTS_SETUP_REQ_BIT          NIL_BIT(16)

#define USB_BUFF_STATUS_EP0_IN_BIT      NIL_BIT(0)
#define USB_BUFF_STATUS_EP0_OUT_BIT     NIL_BIT(1)
#define USB_BUFF_STATUS_EP1_IN_BIT      NIL_BIT(2)
#define USB_BUFF_STATUS_EP2_IN_BIT      NIL_BIT(4)

#define USB_EP_CTRL_ENABLE_BIT          NIL_BIT(31)
#define USB_EP_CTRL_INT_PER_BUFF_BIT    NIL_BIT(29)
#define USB_EP_CTRL_TYPE_INTERRUPT      (3U << 26)
#define USB_EP1_IN_DPRAM_OFFSET         (0x0180U)
#define USB_EP2_IN_DPRAM_OFFSET         (0x0200U)

#define USB_BUF_CTRL_LEN_MASK           (0x03FFU)
#define USB_BUF_CTRL_AVAIL_BIT          NIL_BIT(10)
#define USB_BUF_CTRL_STALL_BIT          NIL_BIT(11)
#define USB_BUF_CTRL_DATA1_PID_BIT      NIL_BIT(13)
#define USB_BUF_CTRL_FULL_BIT           NIL_BIT(15)

#define RP2040_ZERO_WS2812_PIN          (16U)
#define RP2040_SYS_CLK_HZ               (125000000U)

#endif /* NIL_RP2040_H_ */
