/*
 * Copyright (C) 2026 Manoel Augusto de Souza Serafim - Core Labs
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
/* (C) 2026 Manoel Serafim — RP2040 USB 1.1 Full-Speed Dual-HID driver */
#include "hal/usb/usb_hid.h"
#include "hal/cmsis/rp2040.h"
#include "macro.h"

_Static_assert(__builtin_offsetof(USBCTRL_DPRAM_TypeDef, EP_CTRL) == 0x008U, "DPRAM EP_CTRL");
_Static_assert(__builtin_offsetof(USBCTRL_DPRAM_TypeDef, EP_BUF_CTRL) == 0x080U, "DPRAM EP_BUF_CTRL");
_Static_assert(__builtin_offsetof(USBCTRL_DPRAM_TypeDef, EP0_BUF_A) == 0x100U, "DPRAM EP0_BUF_A");
_Static_assert(__builtin_offsetof(USBCTRL_DPRAM_TypeDef, EPX_DATA) == 0x180U, "DPRAM EPX_DATA");
_Static_assert(__builtin_offsetof(USBCTRL_REGS_TypeDef, MAIN_CTRL) == 0x40U, "USBCTRL MAIN_CTRL");
_Static_assert(__builtin_offsetof(USBCTRL_REGS_TypeDef, SIE_CTRL) == 0x4CU, "USBCTRL SIE_CTRL");
_Static_assert(__builtin_offsetof(USBCTRL_REGS_TypeDef, BUFF_STATUS) == 0x58U, "USBCTRL BUFF_STATUS");
_Static_assert(__builtin_offsetof(USBCTRL_REGS_TypeDef, EP_STALL_ARM) == 0x68U, "USBCTRL EP_STALL_ARM");
_Static_assert(__builtin_offsetof(USBCTRL_REGS_TypeDef, USB_MUXING) == 0x74U, "USBCTRL USB_MUXING");
_Static_assert(__builtin_offsetof(USBCTRL_REGS_TypeDef, USB_PWR) == 0x78U, "USBCTRL USB_PWR");
_Static_assert(__builtin_offsetof(USBCTRL_REGS_TypeDef, INTR) == 0x8CU, "USBCTRL INTR");
_Static_assert(__builtin_offsetof(USBCTRL_REGS_TypeDef, INTE) == 0x90U, "USBCTRL INTE");
_Static_assert(__builtin_offsetof(USBCTRL_REGS_TypeDef, INTS) == 0x98U, "USBCTRL INTS");

#define NIL_USB_HID_EP0_MAX_PACKET_SIZE  (64U)
#define NIL_USB_HID_EP1_IN_ADDRESS       (0x81U)
#define NIL_USB_HID_EP2_IN_ADDRESS       (0x82U)
#define NIL_USB_HID_WEB_PACKET_SIZE      (64U)
#define NIL_USB_HID_REPORT_ID_KBD        (0x01U)
#define NIL_USB_HID_REPORT_ID_CONSUMER   (0x02U)
#define NIL_USB_HID_KBD_REPORT_SIZE      (9U)
#define NIL_USB_HID_CONSUMER_REPORT_SIZE (3U)

#define NIL_USB_HID_REQ_DIR_IN           (0x80U)
#define NIL_USB_HID_REQ_TYPE_MASK        (0x60U)
#define NIL_USB_HID_REQ_TYPE_STANDARD    (0x00U)
#define NIL_USB_HID_REQ_TYPE_CLASS       (0x20U)
#define NIL_USB_HID_REQ_RECIP_MASK       (0x1FU)
#define NIL_USB_HID_REQ_RECIP_DEVICE     (0x00U)
#define NIL_USB_HID_REQ_RECIP_INTERFACE  (0x01U)
#define NIL_USB_HID_REQ_RECIP_ENDPOINT   (0x02U)

#define NIL_USB_HID_REQ_GET_STATUS       (0x00U)
#define NIL_USB_HID_REQ_CLEAR_FEATURE    (0x01U)
#define NIL_USB_HID_REQ_SET_FEATURE      (0x03U)
#define NIL_USB_HID_REQ_SET_ADDRESS      (0x05U)
#define NIL_USB_HID_REQ_GET_DESCRIPTOR   (0x06U)
#define NIL_USB_HID_REQ_GET_CONFIG       (0x08U)
#define NIL_USB_HID_REQ_SET_CONFIG       (0x09U)
#define NIL_USB_HID_REQ_GET_INTERFACE    (0x0AU)
#define NIL_USB_HID_REQ_SET_INTERFACE    (0x0BU)

#define NIL_USB_HID_FEATURE_EP_HALT      (0x00U)

#define NIL_USB_HID_CREQ_GET_REPORT      (0x01U)
#define NIL_USB_HID_CREQ_GET_IDLE        (0x02U)
#define NIL_USB_HID_CREQ_GET_PROTOCOL    (0x03U)
#define NIL_USB_HID_CREQ_SET_REPORT      (0x09U)
#define NIL_USB_HID_CREQ_SET_IDLE        (0x0AU)
#define NIL_USB_HID_CREQ_SET_PROTOCOL    (0x0BU)

#define NIL_USB_HID_DESC_DEVICE          (0x01U)
#define NIL_USB_HID_DESC_CONFIGURATION   (0x02U)
#define NIL_USB_HID_DESC_STRING          (0x03U)
#define NIL_USB_HID_DESC_HID             (0x21U)
#define NIL_USB_HID_DESC_HID_REPORT      (0x22U)

typedef enum
{
    NIL_USB_HID_EP0_STAGE_IDLE       = 0U,
    NIL_USB_HID_EP0_STAGE_DATA_IN    = 1U,
    NIL_USB_HID_EP0_STAGE_DATA_OUT   = 2U,
    NIL_USB_HID_EP0_STAGE_STATUS_IN  = 3U,
    NIL_USB_HID_EP0_STAGE_STATUS_OUT = 4U
} NIL_USB_HID_ep0_stage_t;

/* Interface 0: Report ID 1 (6KRO Keyboard, 9B) + Report ID 2 (Consumer Control, 3B) */
static const uint8_t NIL_USB_HID_report_desc[90U] = {
    0x05U, 0x01U, 0x09U, 0x06U, 0xA1U, 0x01U, 0x85U, 0x01U,
    0x05U, 0x07U, 0x19U, 0xE0U, 0x29U, 0xE7U, 0x15U, 0x00U,
    0x25U, 0x01U, 0x75U, 0x01U, 0x95U, 0x08U, 0x81U, 0x02U,
    0x95U, 0x01U, 0x75U, 0x08U, 0x81U, 0x01U, 0x95U, 0x05U,
    0x75U, 0x01U, 0x05U, 0x08U, 0x19U, 0x01U, 0x29U, 0x05U,
    0x91U, 0x02U, 0x95U, 0x01U, 0x75U, 0x03U, 0x91U, 0x01U,
    0x95U, 0x06U, 0x75U, 0x08U, 0x15U, 0x00U, 0x25U, 0x65U,
    0x05U, 0x07U, 0x19U, 0x00U, 0x29U, 0x65U, 0x81U, 0x00U,
    0xC0U,
    0x05U, 0x0CU, 0x09U, 0x01U, 0xA1U, 0x01U, 0x85U, 0x02U,
    0x15U, 0x00U, 0x26U, 0xFFU, 0x03U, 0x19U, 0x00U, 0x2AU,
    0xFFU, 0x03U, 0x75U, 0x10U, 0x95U, 0x01U, 0x81U, 0x00U,
    0xC0U
};

/* Interface 1: Vendor WebHID (Usage Page 0xFF00, 64B In/Out/Feature) */
static const uint8_t NIL_USB_HID_web_report_desc[29U] = {
    0x06U, 0x00U, 0xFFU, 0x09U, 0x01U, 0xA1U, 0x01U,
    0x15U, 0x00U, 0x26U, 0xFFU, 0x00U, 0x75U, 0x08U,
    0x95U, 0x40U, 0x09U, 0x02U, 0x81U, 0x02U, 0x09U,
    0x03U, 0x91U, 0x02U, 0x09U, 0x04U, 0xB1U, 0x02U,
    0xC0U
};

static const uint8_t NIL_USB_HID_device_desc[18U] = {
    18U, 0x01U, 0x10U, 0x01U, 0x00U, 0x00U, 0x00U, 64U,
    0x8AU, 0x2EU, 0x49U, 0x4EU, 0x01U, 0x01U, 1U, 2U, 3U, 1U
};

/* Config (9) + IF0 (9) + HID0 @18 (9) + EP1 (7) + IF1 (9) + HID1 @43 (9) + EP2 (7) */
static const uint8_t NIL_USB_HID_config_desc[59U] = {
    9U, 0x02U, 59U, 0x00U, 2U, 1U, 0U, 0x80U, 50U,
    9U, 0x04U, 0U, 0U, 1U, 0x03U, 0x00U, 0x00U, 0U,
    9U, 0x21U, 0x11U, 0x01U, 0x00U, 1U, 0x22U, 90U, 0x00U,
    7U, 0x05U, 0x81U, 0x03U, 16U, 0x00U, 10U,
    9U, 0x04U, 1U, 0U, 1U, 0x03U, 0x00U, 0x00U, 0U,
    9U, 0x21U, 0x11U, 0x01U, 0x00U, 1U, 0x22U, 29U, 0x00U,
    7U, 0x05U, 0x82U, 0x03U, 64U, 0x00U, 10U
};

/* Compile-time UTF-16LE USB string descriptors (zero runtime encoding) */
static const uint8_t NIL_USB_HID_str_lang_id[4U] = {
    4U, 0x03U, 0x09U, 0x04U
};
static const uint8_t NIL_USB_HID_str_nil[8U] = {
    8U, 0x03U, 'n', 0U, 'i', 0U, 'l', 0U
};
static const uint8_t NIL_USB_HID_str_serial[18U] = {
    18U, 0x03U, 'N', 0U, 'I', 0U, 'L', 0U, '-', 0U, '0', 0U, '0', 0U, '0', 0U, '1', 0U
};

/* Compile-time O(1) ASCII -> (mod << 8) | keycode LUT: [0]=ABNT2, [1]=US-QWERTY */
#define K(code)         ((uint16_t) (code))
#define KS(code)        ((uint16_t) (((uint16_t) NIL_USB_HID_MOD_LSHIFT << 8U) | (uint16_t) (code)))
#define KR(code)        ((uint16_t) (((uint16_t) NIL_USB_HID_MOD_RALT << 8U) | (uint16_t) (code)))

#define NIL_ASCII_COMMON_ENTRIES \
    ['\t'] = K(NIL_USB_HID_KEY_TAB),   ['\n'] = K(NIL_USB_HID_KEY_ENTER), \
    ['\r'] = K(NIL_USB_HID_KEY_ENTER), [' ']  = K(NIL_USB_HID_KEY_SPACE), \
    ['!']  = KS(NIL_USB_HID_KEY_1),    ['#']  = KS(NIL_USB_HID_KEY_3),    \
    ['$']  = KS(NIL_USB_HID_KEY_4),    ['%']  = KS(NIL_USB_HID_KEY_5),    \
    ['&']  = KS(NIL_USB_HID_KEY_7),    ['(']  = KS(NIL_USB_HID_KEY_9),    \
    [')']  = KS(NIL_USB_HID_KEY_0),    ['*']  = KS(NIL_USB_HID_KEY_8),    \
    ['+']  = KS(0x2EU),                [',']  = K(0x36U),                 \
    ['-']  = K(0x2DU),                 ['.']  = K(0x37U),                 \
    ['0']  = K(NIL_USB_HID_KEY_0),     ['1']  = K(NIL_USB_HID_KEY_1),     \
    ['2']  = K(NIL_USB_HID_KEY_2),     ['3']  = K(NIL_USB_HID_KEY_3),     \
    ['4']  = K(NIL_USB_HID_KEY_4),     ['5']  = K(NIL_USB_HID_KEY_5),     \
    ['6']  = K(NIL_USB_HID_KEY_6),     ['7']  = K(NIL_USB_HID_KEY_7),     \
    ['8']  = K(NIL_USB_HID_KEY_8),     ['9']  = K(NIL_USB_HID_KEY_9),     \
    ['<']  = KS(0x36U),                ['=']  = K(0x2EU),                 \
    ['>']  = KS(0x37U),                ['@']  = KS(NIL_USB_HID_KEY_2),    \
    ['A']  = KS(NIL_USB_HID_KEY_A),    ['B']  = KS(NIL_USB_HID_KEY_B),    \
    ['C']  = KS(NIL_USB_HID_KEY_C),    ['D']  = KS(NIL_USB_HID_KEY_D),    \
    ['E']  = KS(NIL_USB_HID_KEY_E),    ['F']  = KS(NIL_USB_HID_KEY_F),    \
    ['G']  = KS(NIL_USB_HID_KEY_G),    ['H']  = KS(NIL_USB_HID_KEY_H),    \
    ['I']  = KS(NIL_USB_HID_KEY_I),    ['J']  = KS(NIL_USB_HID_KEY_J),    \
    ['K']  = KS(NIL_USB_HID_KEY_K),    ['L']  = KS(NIL_USB_HID_KEY_L),    \
    ['M']  = KS(NIL_USB_HID_KEY_M),    ['N']  = KS(NIL_USB_HID_KEY_N),    \
    ['O']  = KS(NIL_USB_HID_KEY_O),    ['P']  = KS(NIL_USB_HID_KEY_P),    \
    ['Q']  = KS(NIL_USB_HID_KEY_Q),    ['R']  = KS(NIL_USB_HID_KEY_R),    \
    ['S']  = KS(NIL_USB_HID_KEY_S),    ['T']  = KS(NIL_USB_HID_KEY_T),    \
    ['U']  = KS(NIL_USB_HID_KEY_U),    ['V']  = KS(NIL_USB_HID_KEY_V),    \
    ['W']  = KS(NIL_USB_HID_KEY_W),    ['X']  = KS(NIL_USB_HID_KEY_X),    \
    ['Y']  = KS(NIL_USB_HID_KEY_Y),    ['Z']  = KS(NIL_USB_HID_KEY_Z),    \
    ['^']  = KS(NIL_USB_HID_KEY_6),    ['_']  = KS(0x2DU),                \
    ['a']  = K(NIL_USB_HID_KEY_A),     ['b']  = K(NIL_USB_HID_KEY_B),     \
    ['c']  = K(NIL_USB_HID_KEY_C),     ['d']  = K(NIL_USB_HID_KEY_D),     \
    ['e']  = K(NIL_USB_HID_KEY_E),     ['f']  = K(NIL_USB_HID_KEY_F),     \
    ['g']  = K(NIL_USB_HID_KEY_G),     ['h']  = K(NIL_USB_HID_KEY_H),     \
    ['i']  = K(NIL_USB_HID_KEY_I),     ['j']  = K(NIL_USB_HID_KEY_J),     \
    ['k']  = K(NIL_USB_HID_KEY_K),     ['l']  = K(NIL_USB_HID_KEY_L),     \
    ['m']  = K(NIL_USB_HID_KEY_M),     ['n']  = K(NIL_USB_HID_KEY_N),     \
    ['o']  = K(NIL_USB_HID_KEY_O),     ['p']  = K(NIL_USB_HID_KEY_P),     \
    ['q']  = K(NIL_USB_HID_KEY_Q),     ['r']  = K(NIL_USB_HID_KEY_R),     \
    ['s']  = K(NIL_USB_HID_KEY_S),     ['t']  = K(NIL_USB_HID_KEY_T),     \
    ['u']  = K(NIL_USB_HID_KEY_U),     ['v']  = K(NIL_USB_HID_KEY_V),     \
    ['w']  = K(NIL_USB_HID_KEY_W),     ['x']  = K(NIL_USB_HID_KEY_X),     \
    ['y']  = K(NIL_USB_HID_KEY_Y),     ['z']  = K(NIL_USB_HID_KEY_Z)

static const uint16_t NIL_USB_HID_ascii_lut[2U][128U] = {
    [0U] = {
        NIL_ASCII_COMMON_ENTRIES,
        ['"']  = KS(0x35U), ['\''] = K(0x35U),
        ['/']  = K(NIL_USB_HID_KEY_KP_SLASH),
        [':']  = KS(0x38U), [';']  = K(0x38U),
        ['?']  = KR(NIL_USB_HID_KEY_W),
        ['[']  = K(0x30U),  ['\\'] = K(0x64U),  [']'] = K(0x32U),
        ['{']  = KS(0x30U), ['|']  = KS(0x64U), ['}'] = KS(0x32U)
    },
    [1U] = {
        NIL_ASCII_COMMON_ENTRIES,
        ['"']  = KS(0x34U), ['\''] = K(0x34U),
        ['/']  = K(0x38U),  ['?']  = KS(0x38U),
        [':']  = KS(0x33U), [';']  = K(0x33U),
        ['[']  = K(0x2FU),  ['\\'] = K(0x31U),  [']'] = K(0x30U),
        ['`']  = K(0x35U),
        ['{']  = KS(0x2FU), ['|']  = KS(0x31U), ['}'] = KS(0x30U),
        ['~']  = KS(0x35U)
    }
};

#undef K
#undef KS
#undef KR
#undef NIL_ASCII_COMMON_ENTRIES

volatile bool_t                NIL_USB_HID_configured;
volatile bool_t                NIL_USB_HID_desc_sent;
volatile bool_t                NIL_USB_HID_ep1_in_busy;
volatile bool_t                NIL_USB_HID_ep1_in_halted;
volatile uint8_t               NIL_USB_HID_leds;
volatile NIL_USB_HID_host_os_t NIL_USB_HID_detected_os;
volatile bool_t                NIL_USB_HID_layout_us = (NIL_USB_HID_LAYOUT_ABNT2 == 0U) ? NIL_TRUE : NIL_FALSE;

static volatile bool_t  NIL_USB_HID_ep2_in_halted;
static volatile uint8_t NIL_USB_HID_last_report[NIL_USB_HID_KBD_REPORT_SIZE];

static NIL_USB_HID_ep0_stage_t NIL_USB_HID_ep0_stage;
static const uint8_t          *NIL_USB_HID_ep0_tx_ptr;
static uint16_t                NIL_USB_HID_ep0_tx_rem;
static bool_t                  NIL_USB_HID_ep0_send_zlp;
static uint8_t                 NIL_USB_HID_ep0_in_pid;
static uint8_t                 NIL_USB_HID_ep1_in_pid;
static uint8_t                 NIL_USB_HID_ep0_out_iface;

static bool_t                  NIL_USB_HID_set_addr_pending;
static uint8_t                 NIL_USB_HID_pending_addr;
static uint8_t                 NIL_USB_HID_idle_rate[2U];
static uint8_t                 NIL_USB_HID_protocol[2U];
static uint8_t                 NIL_USB_HID_ep0_scratch[16U];
static uint8_t                 NIL_USB_HID_web_tx_buf[NIL_USB_HID_WEB_PACKET_SIZE] NIL_ATTR_ALIGNED(4);
static NIL_USB_HID_web_rx_cb_t NIL_USB_HID_web_rx_cb;
static NIL_USB_HID_web_tx_cb_t NIL_USB_HID_web_tx_cb;

/* RP2040 4.1.2.5.1: write non-AVAIL fields, wait >= 3 clk_sys cycles, then assert AVAIL */
NIL_ATTR_NOINLINE
static void NIL_USB_HID_arm_buf_ctrl(volatile uint32_t *buf_ctrl_reg, uint32_t val)
{
    *buf_ctrl_reg = val;
    __asm__ volatile ("nop\n\tnop\n\tnop\n\tnop" ::: "memory");
    *buf_ctrl_reg = val | USB_BUF_CTRL_AVAIL_BIT;
}

/* PLL_USB: 12 MHz / 1 * 100 = 1200 MHz VCO; / 5 / 5 = 48 MHz */
static void NIL_USB_HID_clock_init(void)
{
    *CLK_USB_CTRL = 0U;
    for (volatile uint32_t wait = 0U; wait < 16U; ++wait)
    {
    }

    RESETS_SET->RESET = (uint32_t) RP2040_RESET_PLL_USB_BIT;
    RESETS_CLR->RESET = (uint32_t) RP2040_RESET_PLL_USB_BIT;
    while ((RESETS->RESET_DONE & (uint32_t) RP2040_RESET_PLL_USB_BIT) == 0U)
    {
    }

    PLL_USB->CS = 1U;
    PLL_USB->FBDIV_INT = 100U;
    PLL_USB_CLR->PWR = PLL_PWR_PD_BIT | PLL_PWR_VCOPD_BIT;
    while ((PLL_USB->CS & PLL_CS_LOCK_BIT) == 0U)
    {
    }

    PLL_USB->PRIM = (5U << PLL_PRIM_POSTDIV1_LSB) | (5U << PLL_PRIM_POSTDIV2_LSB);
    PLL_USB_CLR->PWR = PLL_PWR_POSTDIVPD_BIT;

    *CLK_USB_DIV = CLK_USB_DIV_INT_1;
    *CLK_USB_CTRL = CLK_USB_CTRL_ENABLE_BIT;
}

NIL_ATTR_NOINLINE
static void NIL_USB_HID_ep0_stall(void)
{
    NIL_USB_HID_ep0_stage = NIL_USB_HID_EP0_STAGE_IDLE;
    USBCTRL_SET->EP_STALL_ARM = USB_EP_STALL_ARM_EP0_IN_BIT | USB_EP_STALL_ARM_EP0_OUT_BIT;
    USBCTRL_DPRAM->EP_BUF_CTRL[0U].IN = USB_BUF_CTRL_STALL_BIT;
    USBCTRL_DPRAM->EP_BUF_CTRL[0U].OUT = USB_BUF_CTRL_STALL_BIT;
}

NIL_ATTR_NOINLINE
static void NIL_USB_HID_ep0_send_next_chunk(void)
{
    const uint16_t chunk_len = NIL_MIN(NIL_USB_HID_ep0_tx_rem, (uint16_t) NIL_USB_HID_EP0_MAX_PACKET_SIZE);

    for (uint16_t idx = 0U; idx < chunk_len; ++idx)
    {
        USBCTRL_DPRAM->EP0_BUF_A[idx] = NIL_USB_HID_ep0_tx_ptr[idx];
    }

    NIL_USB_HID_ep0_tx_ptr += chunk_len;
    NIL_USB_HID_ep0_tx_rem = (uint16_t) (NIL_USB_HID_ep0_tx_rem - chunk_len);

    uint32_t ctrl = ((uint32_t) chunk_len & USB_BUF_CTRL_LEN_MASK) | USB_BUF_CTRL_FULL_BIT;
    if (NIL_USB_HID_ep0_in_pid != 0U)
    {
        ctrl |= USB_BUF_CTRL_DATA1_PID_BIT;
    }
    NIL_USB_HID_ep0_in_pid ^= 1U;

    NIL_USB_HID_arm_buf_ctrl(&USBCTRL_DPRAM->EP_BUF_CTRL[0U].IN, ctrl);
}

NIL_ATTR_NOINLINE
static void NIL_USB_HID_ep0_expect_status_out(void)
{
    NIL_USB_HID_ep0_stage = NIL_USB_HID_EP0_STAGE_STATUS_OUT;
    NIL_USB_HID_arm_buf_ctrl(&USBCTRL_DPRAM->EP_BUF_CTRL[0U].OUT, USB_BUF_CTRL_DATA1_PID_BIT);
}

NIL_ATTR_NOINLINE
static void NIL_USB_HID_ep0_start_in(const uint8_t *data, uint16_t len, uint16_t req_len)
{
    if (req_len == 0U)
    {
        NIL_USB_HID_ep0_expect_status_out();
        return;
    }

    const uint16_t xfer_len = NIL_MIN(len, req_len);

    NIL_USB_HID_ep0_tx_ptr = data;
    NIL_USB_HID_ep0_tx_rem = xfer_len;
    NIL_USB_HID_ep0_send_zlp = ((xfer_len < req_len) && NIL_IS_ALIGNED(xfer_len, NIL_USB_HID_EP0_MAX_PACKET_SIZE))
                               ? NIL_TRUE
                               : NIL_FALSE;
    NIL_USB_HID_ep0_stage = NIL_USB_HID_EP0_STAGE_DATA_IN;
    NIL_USB_HID_ep0_in_pid = 1U;

    NIL_USB_HID_ep0_send_next_chunk();
}

NIL_ATTR_NOINLINE
static void NIL_USB_HID_ep0_ack_in(void)
{
    NIL_USB_HID_ep0_stage = NIL_USB_HID_EP0_STAGE_STATUS_IN;
    NIL_USB_HID_ep0_in_pid = 1U;
    NIL_USB_HID_arm_buf_ctrl(&USBCTRL_DPRAM->EP_BUF_CTRL[0U].IN,
                             USB_BUF_CTRL_FULL_BIT | USB_BUF_CTRL_DATA1_PID_BIT);
}

static void NIL_USB_HID_ep1_configure(void)
{
    USBCTRL_DPRAM->EP_CTRL[0U].IN = USB_EP_CTRL_ENABLE_BIT |
                                    USB_EP_CTRL_INT_PER_BUFF_BIT |
                                    USB_EP_CTRL_TYPE_INTERRUPT |
                                    USB_EP1_IN_DPRAM_OFFSET;
    USBCTRL_DPRAM->EP_BUF_CTRL[1U].IN = 0U;
    NIL_USB_HID_ep1_in_pid = 0U;
    NIL_USB_HID_ep1_in_busy = NIL_FALSE;
    NIL_USB_HID_ep1_in_halted = NIL_FALSE;

    USBCTRL_DPRAM->EP_CTRL[1U].IN = USB_EP_CTRL_ENABLE_BIT |
                                    USB_EP_CTRL_INT_PER_BUFF_BIT |
                                    USB_EP_CTRL_TYPE_INTERRUPT |
                                    USB_EP2_IN_DPRAM_OFFSET;
    USBCTRL_DPRAM->EP_BUF_CTRL[2U].IN = 0U;
    NIL_USB_HID_ep2_in_halted = NIL_FALSE;
}

static void NIL_USB_HID_clear_last_report(void)
{
    NIL_USB_HID_last_report[0U] = NIL_USB_HID_REPORT_ID_KBD;
    for (uint32_t idx = 1U; idx < NIL_USB_HID_KBD_REPORT_SIZE; ++idx)
    {
        NIL_USB_HID_last_report[idx] = 0U;
    }
}

NIL_ATTR_NOINLINE
static void NIL_USB_HID_handle_bus_reset(void)
{
    USBCTRL->ADDR_ENDP = 0U;
    USBCTRL->EP_STALL_ARM = 0U;
    USBCTRL_CLR->BUFF_STATUS = USBCTRL->BUFF_STATUS;
    USBCTRL_DPRAM->EP_BUF_CTRL[0U].IN = 0U;
    USBCTRL_DPRAM->EP_BUF_CTRL[0U].OUT = 0U;
    USBCTRL_DPRAM->EP_BUF_CTRL[1U].IN = 0U;
    USBCTRL_DPRAM->EP_BUF_CTRL[2U].IN = 0U;
    USBCTRL_DPRAM->EP_CTRL[0U].IN = 0U;
    USBCTRL_DPRAM->EP_CTRL[1U].IN = 0U;

    NIL_USB_HID_clear_last_report();

    NIL_USB_HID_configured = NIL_FALSE;
    NIL_USB_HID_desc_sent = NIL_FALSE;
    NIL_USB_HID_ep1_in_busy = NIL_FALSE;
    NIL_USB_HID_ep1_in_halted = NIL_FALSE;
    NIL_USB_HID_ep2_in_halted = NIL_FALSE;
    NIL_USB_HID_ep1_in_pid = 0U;
    NIL_USB_HID_ep0_stage = NIL_USB_HID_EP0_STAGE_IDLE;
    NIL_USB_HID_ep0_tx_rem = 0U;
    NIL_USB_HID_ep0_send_zlp = NIL_FALSE;
    NIL_USB_HID_ep0_out_iface = 0U;
    NIL_USB_HID_set_addr_pending = NIL_FALSE;
    NIL_USB_HID_pending_addr = 0U;
    NIL_USB_HID_leds = 0U;
    NIL_USB_HID_detected_os = NIL_USB_HID_OS_UNKNOWN;
    NIL_USB_HID_idle_rate[0U] = 0U;
    NIL_USB_HID_idle_rate[1U] = 0U;
    NIL_USB_HID_protocol[0U] = 1U;
    NIL_USB_HID_protocol[1U] = 1U;
}

/* Passive OS fingerprint: Windows (cfg=255 or report=+64), macOS (str=2), Linux (str=255) */
NIL_ATTR_NOINLINE
static void NIL_USB_HID_handle_get_descriptor(uint8_t recipient,
                                              uint16_t w_value,
                                              uint16_t w_index,
                                              uint16_t w_length)
{
    const uint8_t desc_type = (uint8_t) (w_value >> 8U);
    const uint8_t desc_idx = (uint8_t) (w_value & 0xFFU);

    switch (desc_type)
    {
        case NIL_USB_HID_DESC_DEVICE:
            if (recipient != NIL_USB_HID_REQ_RECIP_DEVICE)
            {
                NIL_USB_HID_ep0_stall();
            }
            else
            {
                NIL_USB_HID_ep0_start_in(NIL_USB_HID_device_desc,
                                         (uint16_t) sizeof(NIL_USB_HID_device_desc),
                                         w_length);
            }
            break;

        case NIL_USB_HID_DESC_CONFIGURATION:
            if (recipient != NIL_USB_HID_REQ_RECIP_DEVICE)
            {
                NIL_USB_HID_ep0_stall();
            }
            else
            {
                if (w_length == 255U)
                {
                    NIL_USB_HID_detected_os = NIL_USB_HID_OS_WINDOWS;
                }
                NIL_USB_HID_ep0_start_in(NIL_USB_HID_config_desc,
                                         (uint16_t) sizeof(NIL_USB_HID_config_desc),
                                         w_length);
            }
            break;

        case NIL_USB_HID_DESC_STRING:
            if (recipient != NIL_USB_HID_REQ_RECIP_DEVICE)
            {
                NIL_USB_HID_ep0_stall();
                break;
            }

            if ((w_length == 2U) && (NIL_USB_HID_detected_os != NIL_USB_HID_OS_WINDOWS))
            {
                NIL_USB_HID_detected_os = NIL_USB_HID_OS_MACOS;
            }
            else if ((w_length == 255U) && (NIL_USB_HID_detected_os == NIL_USB_HID_OS_UNKNOWN))
            {
                NIL_USB_HID_detected_os = NIL_USB_HID_OS_LINUX;
            }

            switch (desc_idx)
            {
                case 0U:
                    NIL_USB_HID_ep0_start_in(NIL_USB_HID_str_lang_id,
                                             (uint16_t) sizeof(NIL_USB_HID_str_lang_id),
                                             w_length);
                    break;
                case 1U:
                case 2U:
                    NIL_USB_HID_ep0_start_in(NIL_USB_HID_str_nil,
                                             (uint16_t) sizeof(NIL_USB_HID_str_nil),
                                             w_length);
                    break;
                case 3U:
                    NIL_USB_HID_ep0_start_in(NIL_USB_HID_str_serial,
                                             (uint16_t) sizeof(NIL_USB_HID_str_serial),
                                             w_length);
                    break;
                default:
                    NIL_USB_HID_ep0_stall();
                    break;
            }
            break;

        case NIL_USB_HID_DESC_HID:
            if ((recipient != NIL_USB_HID_REQ_RECIP_INTERFACE) || (w_index > 1U))
            {
                NIL_USB_HID_ep0_stall();
            }
            else
            {
                const uint8_t *const desc = (w_index == 1U)
                                            ? &NIL_USB_HID_config_desc[43U]
                                            : &NIL_USB_HID_config_desc[18U];
                NIL_USB_HID_ep0_start_in(desc, 9U, w_length);
            }
            break;

        case NIL_USB_HID_DESC_HID_REPORT:
            if ((recipient != NIL_USB_HID_REQ_RECIP_INTERFACE) || (w_index > 1U))
            {
                NIL_USB_HID_ep0_stall();
            }
            else if (w_index == 1U)
            {
                NIL_USB_HID_ep0_start_in(NIL_USB_HID_web_report_desc,
                                         (uint16_t) sizeof(NIL_USB_HID_web_report_desc),
                                         w_length);
            }
            else
            {
                if (w_length == (uint16_t) (sizeof(NIL_USB_HID_report_desc) + 64U))
                {
                    NIL_USB_HID_detected_os = NIL_USB_HID_OS_WINDOWS;
                }
                NIL_USB_HID_desc_sent = NIL_TRUE;
                NIL_USB_HID_ep0_start_in(NIL_USB_HID_report_desc,
                                         (uint16_t) sizeof(NIL_USB_HID_report_desc),
                                         w_length);
            }
            break;

        default:
            NIL_USB_HID_ep0_stall();
            break;
    }
}

NIL_ATTR_NOINLINE
static void NIL_USB_HID_handle_setup_packet(void)
{
    uint8_t setup[8U];
    for (uint32_t idx = 0U; idx < 8U; ++idx)
    {
        setup[idx] = USBCTRL_DPRAM->SETUP_PACKET[idx];
    }

    const uint8_t  req_type  = setup[0U];
    const uint8_t  recipient = (uint8_t) (req_type & NIL_USB_HID_REQ_RECIP_MASK);
    const uint8_t  request   = setup[1U];
    const uint16_t w_value   = NIL_get_le16(&setup[2U]);
    const uint16_t w_index   = NIL_get_le16(&setup[4U]);
    const uint16_t w_length  = NIL_get_le16(&setup[6U]);

    USBCTRL_DPRAM->EP_BUF_CTRL[0U].IN = 0U;
    USBCTRL_DPRAM->EP_BUF_CTRL[0U].OUT = 0U;
    NIL_USB_HID_ep0_stage = NIL_USB_HID_EP0_STAGE_IDLE;

    if ((req_type & NIL_USB_HID_REQ_TYPE_MASK) == NIL_USB_HID_REQ_TYPE_STANDARD)
    {
        if ((req_type & NIL_USB_HID_REQ_DIR_IN) != 0U)
        {
            switch (request)
            {
                case NIL_USB_HID_REQ_GET_DESCRIPTOR:
                    NIL_USB_HID_handle_get_descriptor(recipient, w_value, w_index, w_length);
                    break;

                case NIL_USB_HID_REQ_GET_STATUS:
                    NIL_USB_HID_ep0_scratch[0U] = 0x00U;
                    NIL_USB_HID_ep0_scratch[1U] = 0x00U;
                    if (recipient == NIL_USB_HID_REQ_RECIP_ENDPOINT)
                    {
                        if (w_index == NIL_USB_HID_EP1_IN_ADDRESS)
                        {
                            NIL_USB_HID_ep0_scratch[0U] = (NIL_USB_HID_ep1_in_halted == NIL_TRUE) ? 0x01U : 0x00U;
                        }
                        else if (w_index == NIL_USB_HID_EP2_IN_ADDRESS)
                        {
                            NIL_USB_HID_ep0_scratch[0U] = (NIL_USB_HID_ep2_in_halted == NIL_TRUE) ? 0x01U : 0x00U;
                        }
                        else if ((w_index & 0x7FU) != 0U)
                        {
                            NIL_USB_HID_ep0_stall();
                            break;
                        }
                    }
                    else if ((recipient == NIL_USB_HID_REQ_RECIP_INTERFACE) && (w_index > 1U))
                    {
                        NIL_USB_HID_ep0_stall();
                        break;
                    }
                    NIL_USB_HID_ep0_start_in(NIL_USB_HID_ep0_scratch, 2U, w_length);
                    break;

                case NIL_USB_HID_REQ_GET_CONFIG:
                    NIL_USB_HID_ep0_scratch[0U] = (NIL_USB_HID_configured == NIL_TRUE) ? 1U : 0U;
                    NIL_USB_HID_ep0_start_in(NIL_USB_HID_ep0_scratch, 1U, w_length);
                    break;

                case NIL_USB_HID_REQ_GET_INTERFACE:
                    if ((recipient != NIL_USB_HID_REQ_RECIP_INTERFACE) || (w_index > 1U))
                    {
                        NIL_USB_HID_ep0_stall();
                    }
                    else
                    {
                        NIL_USB_HID_ep0_scratch[0U] = 0U;
                        NIL_USB_HID_ep0_start_in(NIL_USB_HID_ep0_scratch, 1U, w_length);
                    }
                    break;

                default:
                    NIL_USB_HID_ep0_stall();
                    break;
            }
        }
        else
        {
            switch (request)
            {
                case NIL_USB_HID_REQ_SET_ADDRESS:
                    NIL_USB_HID_pending_addr = (uint8_t) (w_value & 0x7FU);
                    NIL_USB_HID_set_addr_pending = NIL_TRUE;
                    NIL_USB_HID_ep0_ack_in();
                    break;

                case NIL_USB_HID_REQ_SET_CONFIG:
                    if ((w_value & 0xFFU) == 1U)
                    {
                        NIL_USB_HID_ep1_configure();
                        NIL_USB_HID_configured = NIL_TRUE;
                        NIL_USB_HID_ep0_ack_in();
                    }
                    else if ((w_value & 0xFFU) == 0U)
                    {
                        NIL_USB_HID_configured = NIL_FALSE;
                        NIL_USB_HID_desc_sent = NIL_FALSE;
                        NIL_USB_HID_ep1_in_busy = NIL_FALSE;
                        NIL_USB_HID_ep1_in_halted = NIL_FALSE;
                        NIL_USB_HID_ep2_in_halted = NIL_FALSE;
                        USBCTRL_DPRAM->EP_BUF_CTRL[1U].IN = 0U;
                        USBCTRL_DPRAM->EP_BUF_CTRL[2U].IN = 0U;
                        USBCTRL_DPRAM->EP_CTRL[0U].IN = 0U;
                        USBCTRL_DPRAM->EP_CTRL[1U].IN = 0U;
                        NIL_USB_HID_ep0_ack_in();
                    }
                    else
                    {
                        NIL_USB_HID_ep0_stall();
                    }
                    break;

                case NIL_USB_HID_REQ_SET_INTERFACE:
                    if ((recipient == NIL_USB_HID_REQ_RECIP_INTERFACE) && (w_index <= 1U) && (w_value == 0U))
                    {
                        NIL_USB_HID_ep0_ack_in();
                    }
                    else
                    {
                        NIL_USB_HID_ep0_stall();
                    }
                    break;

                case NIL_USB_HID_REQ_CLEAR_FEATURE:
                    if ((recipient == NIL_USB_HID_REQ_RECIP_ENDPOINT) &&
                        (w_value == NIL_USB_HID_FEATURE_EP_HALT) &&
                        (w_index == NIL_USB_HID_EP1_IN_ADDRESS))
                    {
                        NIL_USB_HID_ep1_in_halted = NIL_FALSE;
                        NIL_USB_HID_ep1_in_busy = NIL_FALSE;
                        NIL_USB_HID_ep1_in_pid = 0U;
                        USBCTRL_DPRAM->EP_BUF_CTRL[1U].IN = 0U;
                        NIL_USB_HID_ep0_ack_in();
                    }
                    else if ((recipient == NIL_USB_HID_REQ_RECIP_ENDPOINT) &&
                             (w_value == NIL_USB_HID_FEATURE_EP_HALT) &&
                             (w_index == NIL_USB_HID_EP2_IN_ADDRESS))
                    {
                        NIL_USB_HID_ep2_in_halted = NIL_FALSE;
                        USBCTRL_DPRAM->EP_BUF_CTRL[2U].IN = 0U;
                        NIL_USB_HID_ep0_ack_in();
                    }
                    else
                    {
                        NIL_USB_HID_ep0_stall();
                    }
                    break;

                case NIL_USB_HID_REQ_SET_FEATURE:
                    if ((recipient == NIL_USB_HID_REQ_RECIP_ENDPOINT) &&
                        (w_value == NIL_USB_HID_FEATURE_EP_HALT) &&
                        (w_index == NIL_USB_HID_EP1_IN_ADDRESS))
                    {
                        NIL_USB_HID_ep1_in_halted = NIL_TRUE;
                        USBCTRL_DPRAM->EP_BUF_CTRL[1U].IN = USB_BUF_CTRL_STALL_BIT;
                        NIL_USB_HID_ep0_ack_in();
                    }
                    else if ((recipient == NIL_USB_HID_REQ_RECIP_ENDPOINT) &&
                             (w_value == NIL_USB_HID_FEATURE_EP_HALT) &&
                             (w_index == NIL_USB_HID_EP2_IN_ADDRESS))
                    {
                        NIL_USB_HID_ep2_in_halted = NIL_TRUE;
                        USBCTRL_DPRAM->EP_BUF_CTRL[2U].IN = USB_BUF_CTRL_STALL_BIT;
                        NIL_USB_HID_ep0_ack_in();
                    }
                    else
                    {
                        NIL_USB_HID_ep0_stall();
                    }
                    break;

                default:
                    NIL_USB_HID_ep0_stall();
                    break;
            }
        }
    }
    else if ((req_type & NIL_USB_HID_REQ_TYPE_MASK) == NIL_USB_HID_REQ_TYPE_CLASS)
    {
        if ((recipient != NIL_USB_HID_REQ_RECIP_INTERFACE) || (w_index > 1U))
        {
            NIL_USB_HID_ep0_stall();
            return;
        }

        const uint8_t iface = (uint8_t) w_index;

        if ((req_type & NIL_USB_HID_REQ_DIR_IN) != 0U)
        {
            switch (request)
            {
                case NIL_USB_HID_CREQ_GET_REPORT:
                    if (iface == 1U)
                    {
                        volatile uint32_t *const tx_words = (volatile uint32_t *) (void *) NIL_USB_HID_web_tx_buf;
                        for (uint32_t idx = 0U; idx < (NIL_USB_HID_WEB_PACKET_SIZE >> 2U); ++idx)
                        {
                            tx_words[idx] = 0U;
                        }
                        if (NIL_USB_HID_web_tx_cb != NULL)
                        {
                            NIL_USB_HID_web_tx_cb(NIL_USB_HID_web_tx_buf);
                        }
                        NIL_USB_HID_ep0_start_in(NIL_USB_HID_web_tx_buf,
                                                 NIL_USB_HID_WEB_PACKET_SIZE,
                                                 w_length);
                    }
                    else if ((w_value & 0xFFU) == NIL_USB_HID_REPORT_ID_CONSUMER)
                    {
                        NIL_USB_HID_ep0_scratch[0U] = NIL_USB_HID_REPORT_ID_CONSUMER;
                        NIL_USB_HID_ep0_scratch[1U] = 0x00U;
                        NIL_USB_HID_ep0_scratch[2U] = 0x00U;
                        NIL_USB_HID_ep0_start_in(NIL_USB_HID_ep0_scratch,
                                                 NIL_USB_HID_CONSUMER_REPORT_SIZE,
                                                 w_length);
                    }
                    else
                    {
                        NIL_USB_HID_ep0_scratch[0U] = NIL_USB_HID_REPORT_ID_KBD;
                        for (uint32_t idx = 1U; idx < NIL_USB_HID_KBD_REPORT_SIZE; ++idx)
                        {
                            NIL_USB_HID_ep0_scratch[idx] = NIL_USB_HID_last_report[idx];
                        }
                        NIL_USB_HID_ep0_start_in(NIL_USB_HID_ep0_scratch,
                                                 NIL_USB_HID_KBD_REPORT_SIZE,
                                                 w_length);
                    }
                    break;

                case NIL_USB_HID_CREQ_GET_IDLE:
                    NIL_USB_HID_ep0_scratch[0U] = NIL_USB_HID_idle_rate[iface];
                    NIL_USB_HID_ep0_start_in(NIL_USB_HID_ep0_scratch, 1U, w_length);
                    break;

                case NIL_USB_HID_CREQ_GET_PROTOCOL:
                    NIL_USB_HID_ep0_scratch[0U] = NIL_USB_HID_protocol[iface];
                    NIL_USB_HID_ep0_start_in(NIL_USB_HID_ep0_scratch, 1U, w_length);
                    break;

                default:
                    NIL_USB_HID_ep0_stall();
                    break;
            }
        }
        else
        {
            switch (request)
            {
                case NIL_USB_HID_CREQ_SET_IDLE:
                    NIL_USB_HID_idle_rate[iface] = (uint8_t) (w_value >> 8U);
                    NIL_USB_HID_ep0_ack_in();
                    break;

                case NIL_USB_HID_CREQ_SET_PROTOCOL:
                    NIL_USB_HID_protocol[iface] = (uint8_t) (w_value & 0xFFU);
                    NIL_USB_HID_ep0_ack_in();
                    break;

                case NIL_USB_HID_CREQ_SET_REPORT:
                    if (w_length > NIL_USB_HID_EP0_MAX_PACKET_SIZE)
                    {
                        NIL_USB_HID_ep0_stall();
                    }
                    else if (w_length > 0U)
                    {
                        NIL_USB_HID_ep0_out_iface = iface;
                        NIL_USB_HID_ep0_stage = NIL_USB_HID_EP0_STAGE_DATA_OUT;
                        NIL_USB_HID_arm_buf_ctrl(&USBCTRL_DPRAM->EP_BUF_CTRL[0U].OUT,
                                                 ((uint32_t) w_length & USB_BUF_CTRL_LEN_MASK) |
                                                 USB_BUF_CTRL_DATA1_PID_BIT);
                    }
                    else
                    {
                        NIL_USB_HID_ep0_ack_in();
                    }
                    break;

                default:
                    NIL_USB_HID_ep0_stall();
                    break;
            }
        }
    }
    else
    {
        NIL_USB_HID_ep0_stall();
    }
}

NIL_ATTR_NOINLINE
static void NIL_USB_HID_handle_buff_status(void)
{
    const uint32_t buffers = USBCTRL->BUFF_STATUS;
    USBCTRL_CLR->BUFF_STATUS = buffers;

    if ((buffers & USB_BUFF_STATUS_EP0_IN_BIT) != 0U)
    {
        if (NIL_USB_HID_ep0_stage == NIL_USB_HID_EP0_STAGE_DATA_IN)
        {
            if (NIL_USB_HID_ep0_tx_rem > 0U)
            {
                NIL_USB_HID_ep0_send_next_chunk();
            }
            else if (NIL_USB_HID_ep0_send_zlp == NIL_TRUE)
            {
                NIL_USB_HID_ep0_send_zlp = NIL_FALSE;
                NIL_USB_HID_ep0_send_next_chunk();
            }
            else
            {
                NIL_USB_HID_ep0_expect_status_out();
            }
        }
        else if (NIL_USB_HID_ep0_stage == NIL_USB_HID_EP0_STAGE_STATUS_IN)
        {
            if (NIL_USB_HID_set_addr_pending == NIL_TRUE)
            {
                USBCTRL->ADDR_ENDP = (uint32_t) NIL_USB_HID_pending_addr;
                NIL_USB_HID_set_addr_pending = NIL_FALSE;
            }
            NIL_USB_HID_ep0_stage = NIL_USB_HID_EP0_STAGE_IDLE;
        }
    }

    if ((buffers & USB_BUFF_STATUS_EP0_OUT_BIT) != 0U)
    {
        if (NIL_USB_HID_ep0_stage == NIL_USB_HID_EP0_STAGE_DATA_OUT)
        {
            const uint16_t rx_len = (uint16_t) (USBCTRL_DPRAM->EP_BUF_CTRL[0U].OUT & USB_BUF_CTRL_LEN_MASK);
            if (NIL_USB_HID_ep0_out_iface == 1U)
            {
                if (NIL_USB_HID_web_rx_cb != NULL)
                {
                    uint8_t rx_copy[NIL_USB_HID_WEB_PACKET_SIZE];
                    const uint16_t copy_len = NIL_MIN(rx_len, (uint16_t) NIL_USB_HID_WEB_PACKET_SIZE);
                    for (uint16_t idx = 0U; idx < copy_len; ++idx)
                    {
                        rx_copy[idx] = USBCTRL_DPRAM->EP0_BUF_A[idx];
                    }
                    NIL_USB_HID_web_rx_cb(rx_copy, copy_len);
                }
            }
            else if ((rx_len >= 2U) && (USBCTRL_DPRAM->EP0_BUF_A[0U] == NIL_USB_HID_REPORT_ID_KBD))
            {
                NIL_USB_HID_leds = USBCTRL_DPRAM->EP0_BUF_A[1U];
            }
            else if (rx_len >= 1U)
            {
                NIL_USB_HID_leds = USBCTRL_DPRAM->EP0_BUF_A[0U];
            }
            NIL_USB_HID_ep0_out_iface = 0U;
            NIL_USB_HID_ep0_ack_in();
        }
        else
        {
            NIL_USB_HID_ep0_out_iface = 0U;
            NIL_USB_HID_ep0_stage = NIL_USB_HID_EP0_STAGE_IDLE;
        }
    }

    if ((buffers & USB_BUFF_STATUS_EP1_IN_BIT) != 0U)
    {
        NIL_USB_HID_ep1_in_busy = NIL_FALSE;
    }
}

void USBCTRL_IRQ_Handler(void)
{
    const uint32_t status = USBCTRL->INTS;

    if ((status & USB_INTS_BUS_RESET_BIT) != 0U)
    {
        USBCTRL_CLR->SIE_STATUS = USB_SIE_STATUS_BUS_RESET_BIT;
        NIL_USB_HID_handle_bus_reset();
        return;
    }

    if ((status & USB_INTS_BUFF_STATUS_BIT) != 0U)
    {
        NIL_USB_HID_handle_buff_status();
    }

    if ((status & USB_INTS_SETUP_REQ_BIT) != 0U)
    {
        USBCTRL_CLR->SIE_STATUS = USB_SIE_STATUS_SETUP_REC_BIT;
        NIL_USB_HID_handle_setup_packet();
    }
}

void NIL_USB_HID_init(void)
{
    NIL_USB_HID_clock_init();

    RESETS_SET->RESET = (uint32_t) RP2040_RESET_USBCTRL_BIT;
    RESETS_CLR->RESET = (uint32_t) RP2040_RESET_USBCTRL_BIT;
    while ((RESETS->RESET_DONE & (uint32_t) RP2040_RESET_USBCTRL_BIT) == 0U)
    {
    }

    volatile uint32_t *const dpram_words = (volatile uint32_t *) RP2040_USBCTRL_DPRAM_BASE;
    for (uint32_t word_idx = 0U; word_idx < 1024U; ++word_idx)
    {
        dpram_words[word_idx] = 0U;
    }

    NIL_USB_HID_clear_last_report();

    NIL_USB_HID_configured = NIL_FALSE;
    NIL_USB_HID_desc_sent = NIL_FALSE;
    NIL_USB_HID_ep1_in_busy = NIL_FALSE;
    NIL_USB_HID_ep1_in_halted = NIL_FALSE;
    NIL_USB_HID_ep2_in_halted = NIL_FALSE;
    NIL_USB_HID_leds = 0U;
    NIL_USB_HID_detected_os = NIL_USB_HID_OS_UNKNOWN;
    NIL_USB_HID_ep0_stage = NIL_USB_HID_EP0_STAGE_IDLE;
    NIL_USB_HID_ep0_out_iface = 0U;
    NIL_USB_HID_set_addr_pending = NIL_FALSE;
    NIL_USB_HID_pending_addr = 0U;
    NIL_USB_HID_idle_rate[0U] = 0U;
    NIL_USB_HID_idle_rate[1U] = 0U;
    NIL_USB_HID_protocol[0U] = 1U;
    NIL_USB_HID_protocol[1U] = 1U;

    USBCTRL->USB_MUXING = USB_MUXING_TO_PHY_BIT | USB_MUXING_SOFTCON_BIT;
    USBCTRL->USB_PWR = USB_PWR_VBUS_DETECT_BIT | USB_PWR_VBUS_DETECT_OVR_EN_BIT;
    USBCTRL->MAIN_CTRL = USB_MAIN_CTRL_CONTROLLER_EN_BIT;
    USBCTRL->SIE_CTRL = USB_SIE_CTRL_EP0_INT_1BUF_BIT;
    USBCTRL->INTE = USB_INTS_BUFF_STATUS_BIT |
                    USB_INTS_BUS_RESET_BIT |
                    USB_INTS_SETUP_REQ_BIT;

    *NVIC_ICPR = (uint32_t) RP2040_IRQ_USBCTRL_BIT;
    *NVIC_ISER = (uint32_t) RP2040_IRQ_USBCTRL_BIT;
    USBCTRL_SET->SIE_CTRL = USB_SIE_CTRL_PULLUP_EN_BIT;
}

void NIL_USB_HID_disconnect(void)
{
    *NVIC_ICER = (uint32_t) RP2040_IRQ_USBCTRL_BIT;
    USBCTRL_CLR->SIE_CTRL = USB_SIE_CTRL_PULLUP_EN_BIT;
    NIL_USB_HID_configured = NIL_FALSE;
}

void NIL_USB_HID_set_web_callbacks(NIL_USB_HID_web_rx_cb_t rx_cb,
                                   NIL_USB_HID_web_tx_cb_t tx_cb)
{
    NIL_USB_HID_web_rx_cb = rx_cb;
    NIL_USB_HID_web_tx_cb = tx_cb;
}

bool_t NIL_USB_HID_send_report(uint8_t modifiers, const uint8_t keycodes[6U])
{
    bool_t queued = NIL_FALSE;
    uint32_t primask;

    if (keycodes == NULL)
    {
        return NIL_FALSE;
    }

    NIL_IRQ_SAVE(primask);

    if ((NIL_USB_HID_configured == NIL_TRUE) &&
        (NIL_USB_HID_ep1_in_busy == NIL_FALSE) &&
        (NIL_USB_HID_ep1_in_halted == NIL_FALSE))
    {
        NIL_USB_HID_ep1_in_busy = NIL_TRUE;

        USBCTRL_DPRAM->EPX_DATA[0U] = NIL_USB_HID_REPORT_ID_KBD;
        USBCTRL_DPRAM->EPX_DATA[1U] = modifiers;
        USBCTRL_DPRAM->EPX_DATA[2U] = 0x00U;
        NIL_USB_HID_last_report[0U] = NIL_USB_HID_REPORT_ID_KBD;
        NIL_USB_HID_last_report[1U] = modifiers;
        NIL_USB_HID_last_report[2U] = 0x00U;

        for (uint32_t idx = 0U; idx < 6U; ++idx)
        {
            const uint8_t key = keycodes[idx];
            USBCTRL_DPRAM->EPX_DATA[3U + idx] = key;
            NIL_USB_HID_last_report[3U + idx] = key;
        }

        uint32_t ctrl = NIL_USB_HID_KBD_REPORT_SIZE | USB_BUF_CTRL_FULL_BIT;
        if (NIL_USB_HID_ep1_in_pid != 0U)
        {
            ctrl |= USB_BUF_CTRL_DATA1_PID_BIT;
        }
        NIL_USB_HID_ep1_in_pid ^= 1U;

        NIL_USB_HID_arm_buf_ctrl(&USBCTRL_DPRAM->EP_BUF_CTRL[1U].IN, ctrl);
        queued = NIL_TRUE;
    }

    NIL_IRQ_RESTORE(primask);
    return queued;
}

bool_t NIL_USB_HID_send_key(uint8_t modifiers, uint8_t keycode)
{
    bool_t queued = NIL_FALSE;
    uint32_t primask;

    NIL_IRQ_SAVE(primask);

    if ((NIL_USB_HID_configured == NIL_TRUE) &&
        (NIL_USB_HID_ep1_in_busy == NIL_FALSE) &&
        (NIL_USB_HID_ep1_in_halted == NIL_FALSE))
    {
        NIL_USB_HID_ep1_in_busy = NIL_TRUE;

        USBCTRL_DPRAM->EPX_DATA[0U] = NIL_USB_HID_REPORT_ID_KBD;
        USBCTRL_DPRAM->EPX_DATA[1U] = modifiers;
        USBCTRL_DPRAM->EPX_DATA[2U] = 0x00U;
        USBCTRL_DPRAM->EPX_DATA[3U] = keycode;
        USBCTRL_DPRAM->EPX_DATA[4U] = 0x00U;
        USBCTRL_DPRAM->EPX_DATA[5U] = 0x00U;
        USBCTRL_DPRAM->EPX_DATA[6U] = 0x00U;
        USBCTRL_DPRAM->EPX_DATA[7U] = 0x00U;
        USBCTRL_DPRAM->EPX_DATA[8U] = 0x00U;

        NIL_USB_HID_last_report[0U] = NIL_USB_HID_REPORT_ID_KBD;
        NIL_USB_HID_last_report[1U] = modifiers;
        NIL_USB_HID_last_report[2U] = 0x00U;
        NIL_USB_HID_last_report[3U] = keycode;
        NIL_USB_HID_last_report[4U] = 0x00U;
        NIL_USB_HID_last_report[5U] = 0x00U;
        NIL_USB_HID_last_report[6U] = 0x00U;
        NIL_USB_HID_last_report[7U] = 0x00U;
        NIL_USB_HID_last_report[8U] = 0x00U;

        uint32_t ctrl = NIL_USB_HID_KBD_REPORT_SIZE | USB_BUF_CTRL_FULL_BIT;
        if (NIL_USB_HID_ep1_in_pid != 0U)
        {
            ctrl |= USB_BUF_CTRL_DATA1_PID_BIT;
        }
        NIL_USB_HID_ep1_in_pid ^= 1U;

        NIL_USB_HID_arm_buf_ctrl(&USBCTRL_DPRAM->EP_BUF_CTRL[1U].IN, ctrl);
        queued = NIL_TRUE;
    }

    NIL_IRQ_RESTORE(primask);
    return queued;
}

bool_t NIL_USB_HID_send_consumer(uint16_t usage)
{
    bool_t queued = NIL_FALSE;
    uint32_t primask;

    NIL_IRQ_SAVE(primask);

    if ((NIL_USB_HID_configured == NIL_TRUE) &&
        (NIL_USB_HID_ep1_in_busy == NIL_FALSE) &&
        (NIL_USB_HID_ep1_in_halted == NIL_FALSE))
    {
        NIL_USB_HID_ep1_in_busy = NIL_TRUE;

        USBCTRL_DPRAM->EPX_DATA[0U] = NIL_USB_HID_REPORT_ID_CONSUMER;
        USBCTRL_DPRAM->EPX_DATA[1U] = (uint8_t) (usage & 0xFFU);
        USBCTRL_DPRAM->EPX_DATA[2U] = (uint8_t) (usage >> 8U);

        uint32_t ctrl = NIL_USB_HID_CONSUMER_REPORT_SIZE | USB_BUF_CTRL_FULL_BIT;
        if (NIL_USB_HID_ep1_in_pid != 0U)
        {
            ctrl |= USB_BUF_CTRL_DATA1_PID_BIT;
        }
        NIL_USB_HID_ep1_in_pid ^= 1U;

        NIL_USB_HID_arm_buf_ctrl(&USBCTRL_DPRAM->EP_BUF_CTRL[1U].IN, ctrl);
        queued = NIL_TRUE;
    }

    NIL_IRQ_RESTORE(primask);
    return queued;
}

bool_t NIL_USB_HID_ascii_to_key(char ch, uint8_t *out_mod, uint8_t *out_key)
{
    const uint8_t u = (uint8_t) ch;

    if ((out_mod == NULL) || (out_key == NULL) || (u >= 128U))
    {
        return NIL_FALSE;
    }

    const uint32_t layout_idx = (NIL_USB_HID_layout_us == NIL_TRUE) ? 1U : 0U;
    const uint16_t entry = NIL_USB_HID_ascii_lut[layout_idx][u];
    if (entry == 0U)
    {
        return NIL_FALSE;
    }

    *out_mod = (uint8_t) (entry >> 8U);
    *out_key = (uint8_t) (entry & 0xFFU);
    return NIL_TRUE;
}
