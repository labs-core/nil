/**
 * @file      usb_hid.c
 * @brief     Bare-metal RP2040 USB 1.1 Full-Speed HID Keyboard + Consumer Control driver.
 * @details   Configures PLL_USB and clk_usb to 48 MHz, initializes the RP2040
 *            USBCTRL peripheral in Device mode, handles USB 2.0 Chapter 9 and
 *            HID 1.11 control requests on EP0, and transmits multi-report HID
 *            input packets (Report ID 1: 9-byte 6KRO Keyboard, Report ID 2:
 *            3-byte Consumer Control) on interrupt endpoint EP1 IN.
 *
 * @ref       RP2040 Datasheet Sections 2.15, 2.18, and 4.1
 * @ref       USB 2.0 Specification Chapters 8 and 9; HID 1.11 Sections 7.1-7.2
 *
 * @copyright (C) 2026, Manoel Augusto de Souza Serafim
 *            All rights reserved.
 *
 * @author    Manoel Serafim
 * @email     manoel.serafim@proton.me
 * @github    https://github.com/manoel-serafim
 */
#include "hal/usb/usb_hid.h"
#include "hal/cmsis/rp2040.h"
#include "macro.h"

/* === Compile-Time Hardware Register Offset Verification === */
_Static_assert(__builtin_offsetof(USBCTRL_DPRAM_TypeDef, EP_CTRL) == 0x008U, "DPRAM EP_CTRL offset mismatch");
_Static_assert(__builtin_offsetof(USBCTRL_DPRAM_TypeDef, EP_BUF_CTRL) == 0x080U, "DPRAM EP_BUF_CTRL offset mismatch");
_Static_assert(__builtin_offsetof(USBCTRL_DPRAM_TypeDef, EP0_BUF_A) == 0x100U, "DPRAM EP0_BUF_A offset mismatch");
_Static_assert(__builtin_offsetof(USBCTRL_DPRAM_TypeDef, EPX_DATA) == 0x180U, "DPRAM EPX_DATA offset mismatch");
_Static_assert(__builtin_offsetof(USBCTRL_REGS_TypeDef, MAIN_CTRL) == 0x40U, "USBCTRL MAIN_CTRL offset mismatch");
_Static_assert(__builtin_offsetof(USBCTRL_REGS_TypeDef, SIE_CTRL) == 0x4CU, "USBCTRL SIE_CTRL offset mismatch");
_Static_assert(__builtin_offsetof(USBCTRL_REGS_TypeDef, BUFF_STATUS) == 0x58U, "USBCTRL BUFF_STATUS offset mismatch");
_Static_assert(__builtin_offsetof(USBCTRL_REGS_TypeDef, EP_STALL_ARM) == 0x68U, "USBCTRL EP_STALL_ARM offset mismatch");
_Static_assert(__builtin_offsetof(USBCTRL_REGS_TypeDef, USB_MUXING) == 0x74U, "USBCTRL USB_MUXING offset mismatch");
_Static_assert(__builtin_offsetof(USBCTRL_REGS_TypeDef, USB_PWR) == 0x78U, "USBCTRL USB_PWR offset mismatch");
_Static_assert(__builtin_offsetof(USBCTRL_REGS_TypeDef, INTR) == 0x8CU, "USBCTRL INTR offset mismatch");
_Static_assert(__builtin_offsetof(USBCTRL_REGS_TypeDef, INTE) == 0x90U, "USBCTRL INTE offset mismatch");
_Static_assert(__builtin_offsetof(USBCTRL_REGS_TypeDef, INTS) == 0x98U, "USBCTRL INTS offset mismatch");

/* === USB Protocol Constants === */
#define NIL_USB_HID_EP0_MAX_PACKET_SIZE  (64U)
#define NIL_USB_HID_EP1_IN_ADDRESS       (0x81U)
#define NIL_USB_HID_EP2_IN_ADDRESS       (0x82U)
#define NIL_USB_HID_WEB_PACKET_SIZE      (64U)
#define NIL_USB_HID_REPORT_ID_KBD        (0x01U)
#define NIL_USB_HID_REPORT_ID_CONSUMER   (0x02U)
#define NIL_USB_HID_KBD_REPORT_SIZE      (9U) /* 1 byte Report ID + 8 bytes payload */
#define NIL_USB_HID_CONSUMER_REPORT_SIZE (3U) /* 1 byte Report ID + 2 bytes usage   */

#define NIL_USB_HID_REQ_DIR_IN           (0x80U)
#define NIL_USB_HID_REQ_TYPE_MASK        (0x60U)
#define NIL_USB_HID_REQ_TYPE_STANDARD    (0x00U)
#define NIL_USB_HID_REQ_TYPE_CLASS       (0x20U)
#define NIL_USB_HID_REQ_RECIP_MASK       (0x1FU)
#define NIL_USB_HID_REQ_RECIP_DEVICE     (0x00U)
#define NIL_USB_HID_REQ_RECIP_INTERFACE  (0x01U)
#define NIL_USB_HID_REQ_RECIP_ENDPOINT   (0x02U)

/* Standard USB Requests (USB 2.0 Table 9-4) */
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

/* HID Class Requests (HID 1.11 Section 7.2) */
#define NIL_USB_HID_CREQ_GET_REPORT      (0x01U)
#define NIL_USB_HID_CREQ_GET_IDLE        (0x02U)
#define NIL_USB_HID_CREQ_GET_PROTOCOL    (0x03U)
#define NIL_USB_HID_CREQ_SET_REPORT      (0x09U)
#define NIL_USB_HID_CREQ_SET_IDLE        (0x0AU)
#define NIL_USB_HID_CREQ_SET_PROTOCOL    (0x0BU)

/* USB Descriptor Types */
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

/* === USB HID Multi-Report Descriptor: Keyboard (ID 1) + Consumer Control (ID 2) === */
static const uint8_t NIL_USB_HID_report_desc[90U] = {
    /* Report ID 1: Standard 6KRO Keyboard (9 bytes incl. Report ID) */
    0x05U, 0x01U,        /* Usage Page (Generic Desktop)      */
    0x09U, 0x06U,        /* Usage (Keyboard)                  */
    0xA1U, 0x01U,        /* Collection (Application)          */
    0x85U, 0x01U,        /*   Report ID (1)                   */
    0x05U, 0x07U,        /*   Usage Page (Keyboard/Keypad)    */
    0x19U, 0xE0U,        /*   Usage Minimum (224 / LCtrl)     */
    0x29U, 0xE7U,        /*   Usage Maximum (231 / RGui)      */
    0x15U, 0x00U,        /*   Logical Minimum (0)             */
    0x25U, 0x01U,        /*   Logical Maximum (1)             */
    0x75U, 0x01U,        /*   Report Size (1)                 */
    0x95U, 0x08U,        /*   Report Count (8)                */
    0x81U, 0x02U,        /*   Input (Data, Variable, Abs)     */
    0x95U, 0x01U,        /*   Report Count (1)                */
    0x75U, 0x08U,        /*   Report Size (8)                 */
    0x81U, 0x01U,        /*   Input (Constant)                */
    0x95U, 0x05U,        /*   Report Count (5)                */
    0x75U, 0x01U,        /*   Report Size (1)                 */
    0x05U, 0x08U,        /*   Usage Page (LEDs)               */
    0x19U, 0x01U,        /*   Usage Minimum (Num Lock)        */
    0x29U, 0x05U,        /*   Usage Maximum (Kana)            */
    0x91U, 0x02U,        /*   Output (Data, Variable, Abs)    */
    0x95U, 0x01U,        /*   Report Count (1)                */
    0x75U, 0x03U,        /*   Report Size (3)                 */
    0x91U, 0x01U,        /*   Output (Constant)               */
    0x95U, 0x06U,        /*   Report Count (6)                */
    0x75U, 0x08U,        /*   Report Size (8)                 */
    0x15U, 0x00U,        /*   Logical Minimum (0)             */
    0x25U, 0x65U,        /*   Logical Maximum (101)           */
    0x05U, 0x07U,        /*   Usage Page (Keyboard/Keypad)    */
    0x19U, 0x00U,        /*   Usage Minimum (0)               */
    0x29U, 0x65U,        /*   Usage Maximum (101)           */
    0x81U, 0x00U,        /*   Input (Data, Array)             */
    0xC0U,               /* End Collection                    */

    /* Report ID 2: Consumer Control (3 bytes incl. Report ID) */
    0x05U, 0x0CU,        /* Usage Page (Consumer)             */
    0x09U, 0x01U,        /* Usage (Consumer Control)          */
    0xA1U, 0x01U,        /* Collection (Application)          */
    0x85U, 0x02U,        /*   Report ID (2)                   */
    0x15U, 0x00U,        /*   Logical Minimum (0)             */
    0x26U, 0xFFU, 0x03U, /*   Logical Maximum (0x03FF)        */
    0x19U, 0x00U,        /*   Usage Minimum (0x0000)          */
    0x2AU, 0xFFU, 0x03U, /*   Usage Maximum (0x03FF)          */
    0x75U, 0x10U,        /*   Report Size (16)                */
    0x95U, 0x01U,        /*   Report Count (1)                */
    0x81U, 0x00U,        /*   Input (Data, Array)             */
    0xC0U                /* End Collection                    */
};

_Static_assert(sizeof(NIL_USB_HID_report_desc) == 90U, "HID report descriptor size mismatch");

/* === USB HID Vendor-Defined WebHID Descriptor (Interface 1, 29 bytes) === */
static const uint8_t NIL_USB_HID_web_report_desc[29U] = {
    0x06U, 0x00U, 0xFFU, /* Usage Page (Vendor Defined 0xFF00) */
    0x09U, 0x01U,        /* Usage (Vendor Usage 0x01)           */
    0xA1U, 0x01U,        /* Collection (Application)            */
    0x15U, 0x00U,        /*   Logical Minimum (0)               */
    0x26U, 0xFFU, 0x00U, /*   Logical Maximum (255)             */
    0x75U, 0x08U,        /*   Report Size (8 bits)              */
    0x95U, 0x40U,        /*   Report Count (64 bytes)           */
    0x09U, 0x02U,        /*   Usage (Vendor Input)              */
    0x81U, 0x02U,        /*   Input (Data, Var, Abs)            */
    0x09U, 0x03U,        /*   Usage (Vendor Output)             */
    0x91U, 0x02U,        /*   Output (Data, Var, Abs)           */
    0x09U, 0x04U,        /*   Usage (Vendor Feature)            */
    0xB1U, 0x02U,        /*   Feature (Data, Var, Abs)          */
    0xC0U                /* End Collection                      */
};

_Static_assert(sizeof(NIL_USB_HID_web_report_desc) == 29U, "WebHID report descriptor size mismatch");

/* === USB Device Descriptor (18 bytes) === */
static const uint8_t NIL_USB_HID_device_desc[18U] = {
    18U,          /* bLength                           */
    0x01U,        /* bDescriptorType (Device)          */
    0x10U, 0x01U, /* bcdUSB (1.10 Full-Speed)          */
    0x00U,        /* bDeviceClass (per-interface)      */
    0x00U,        /* bDeviceSubClass                   */
    0x00U,        /* bDeviceProtocol                   */
    64U,          /* bMaxPacketSize0                   */
    0x8AU, 0x2EU, /* idVendor  (0x2E8A)                */
    0x49U, 0x4EU, /* idProduct (0x4E49 "NI")           */
    0x01U, 0x01U, /* bcdDevice (1.01)                  */
    1U,           /* iManufacturer                     */
    2U,           /* iProduct                          */
    3U,           /* iSerialNumber                     */
    1U            /* bNumConfigurations                */
};

/* === USB Configuration + Composite Dual-HID Descriptor Bundle (59 bytes) === */
static const uint8_t NIL_USB_HID_config_desc[59U] = {
    /* Configuration Descriptor (9 bytes) */
    9U,           /* bLength                           */
    0x02U,        /* bDescriptorType (Configuration)   */
    59U, 0x00U,   /* wTotalLength                      */
    2U,           /* bNumInterfaces                    */
    1U,           /* bConfigurationValue               */
    0U,           /* iConfiguration                    */
    0x80U,        /* bmAttributes (Bus-powered)        */
    50U,          /* bMaxPower (100 mA)                */

    /* Interface 0 Descriptor: Keyboard + Consumer Control (9 bytes) */
    9U,           /* bLength                           */
    0x04U,        /* bDescriptorType (Interface)       */
    0U,           /* bInterfaceNumber                  */
    0U,           /* bAlternateSetting                 */
    1U,           /* bNumEndpoints (EP1 IN)            */
    0x03U,        /* bInterfaceClass (HID)             */
    0x00U,        /* bInterfaceSubClass (None)         */
    0x00U,        /* bInterfaceProtocol (None)         */
    0U,           /* iInterface                        */

    /* HID Descriptor 0 (9 bytes, offset 18) */
    9U,           /* bLength                           */
    0x21U,        /* bDescriptorType (HID)             */
    0x11U, 0x01U, /* bcdHID (1.11)                     */
    0x00U,        /* bCountryCode                      */
    1U,           /* bNumDescriptors                   */
    0x22U,        /* bDescriptorType (Report)          */
    90U, 0x00U,   /* wDescriptorLength (90 bytes)      */

    /* Endpoint Descriptor: EP1 IN Interrupt (7 bytes) */
    7U,           /* bLength                           */
    0x05U,        /* bDescriptorType (Endpoint)        */
    0x81U,        /* bEndpointAddress (EP1 IN)         */
    0x03U,        /* bmAttributes (Interrupt)          */
    16U, 0x00U,   /* wMaxPacketSize (16 bytes)         */
    10U,          /* bInterval (10 ms)                 */

    /* Interface 1 Descriptor: Vendor-Defined WebHID (9 bytes) */
    9U,           /* bLength                           */
    0x04U,        /* bDescriptorType (Interface)       */
    1U,           /* bInterfaceNumber                  */
    0U,           /* bAlternateSetting                 */
    1U,           /* bNumEndpoints (EP2 IN)            */
    0x03U,        /* bInterfaceClass (HID)             */
    0x00U,        /* bInterfaceSubClass (None)         */
    0x00U,        /* bInterfaceProtocol (None)         */
    0U,           /* iInterface                        */

    /* HID Descriptor 1 (9 bytes, offset 43) */
    9U,           /* bLength                           */
    0x21U,        /* bDescriptorType (HID)             */
    0x11U, 0x01U, /* bcdHID (1.11)                     */
    0x00U,        /* bCountryCode                      */
    1U,           /* bNumDescriptors                   */
    0x22U,        /* bDescriptorType (Report)          */
    29U, 0x00U,   /* wDescriptorLength (29 bytes)      */

    /* Endpoint Descriptor: EP2 IN Interrupt (7 bytes) */
    7U,           /* bLength                           */
    0x05U,        /* bDescriptorType (Endpoint)        */
    0x82U,        /* bEndpointAddress (EP2 IN)         */
    0x03U,        /* bmAttributes (Interrupt)          */
    64U, 0x00U,   /* wMaxPacketSize (64 bytes)         */
    10U           /* bInterval (10 ms)                 */
};

/* === Language ID String Descriptor (English US: 0x0409) === */
static const uint8_t NIL_USB_HID_string_lang_id[4U] = {
    4U, 0x03U, 0x09U, 0x04U
};

static const char *const NIL_USB_HID_strings[3U] = {
    "nil",
    "nil",
    "NIL-0001"
};

/* === Driver State (.bss) === */
static volatile bool_t NIL_USB_HID_configured;
static volatile bool_t NIL_USB_HID_desc_sent;
static volatile bool_t NIL_USB_HID_ep1_in_busy;
static volatile bool_t NIL_USB_HID_ep1_in_halted;
static volatile bool_t NIL_USB_HID_ep2_in_halted;
static volatile uint8_t NIL_USB_HID_leds;
static volatile NIL_USB_HID_host_os_t NIL_USB_HID_detected_os;
static volatile uint8_t NIL_USB_HID_last_report[NIL_USB_HID_KBD_REPORT_SIZE];

static NIL_USB_HID_ep0_stage_t NIL_USB_HID_ep0_stage;
static const uint8_t *NIL_USB_HID_ep0_tx_ptr;
static uint16_t NIL_USB_HID_ep0_tx_rem;
static bool_t NIL_USB_HID_ep0_send_zlp;
static uint8_t NIL_USB_HID_ep0_in_pid;
static uint8_t NIL_USB_HID_ep1_in_pid;
static uint8_t NIL_USB_HID_ep0_out_iface;

static bool_t NIL_USB_HID_set_addr_pending;
static uint8_t NIL_USB_HID_pending_addr;
static uint8_t NIL_USB_HID_idle_rate[2U];
static uint8_t NIL_USB_HID_protocol[2U];
static uint8_t NIL_USB_HID_ep0_scratch[64U];
static uint8_t NIL_USB_HID_web_tx_buf[NIL_USB_HID_WEB_PACKET_SIZE];
static bool_t NIL_USB_HID_layout_us = (NIL_USB_HID_LAYOUT_ABNT2 == 0U) ? NIL_TRUE : NIL_FALSE;
static NIL_USB_HID_web_rx_cb_t NIL_USB_HID_web_rx_cb;
static NIL_USB_HID_web_tx_cb_t NIL_USB_HID_web_tx_cb;

/**
 * @internal
 * @ref        RP2040 Datasheet Section 4.1.2.5.1 (Buffer Control Register)
 * @brief      Arm a DPRAM EP_BUF_CTRL register across the clk_sys/clk_usb domain.
 * @details    Writes all non-AVAIL fields first, delays >= 3 clk_sys cycles,
 *             then asserts AVAIL. Marked noinline to prevent duplicating the
 *             delay barrier across all EP0/EP1 call sites.
 * @param[out] buf_ctrl_reg Pointer to target EP_BUF_CTRL register in DPRAM.
 * @param[in]  val          Control value without USB_BUF_CTRL_AVAIL_BIT.
 */
NIL_ATTR_NOINLINE
static void NIL_USB_HID_arm_buf_ctrl(volatile uint32_t *buf_ctrl_reg,
                                     uint32_t val)
{
    *buf_ctrl_reg = val;
    __asm__ volatile ("nop\n\tnop\n\tnop\n\tnop" ::: "memory");
    *buf_ctrl_reg = val | USB_BUF_CTRL_AVAIL_BIT;
}

/**
 * @internal
 * @ref     RP2040 Datasheet Sections 2.15 and 2.18
 * @brief   Configure PLL_USB to 48 MHz from 12 MHz XOSC and enable clk_usb.
 * @details 12 MHz / 1 * 100 = 1200 MHz VCO; 1200 MHz / 5 / 5 = 48 MHz.
 */
static void NIL_USB_HID_clock_init(void)
{
    /* Disable clk_usb before reconfiguring PLL_USB */
    *CLK_USB_CTRL = 0U;
    for (volatile uint32_t wait = 0U; wait < 16U; ++wait)
    {
    }

    /* Reset and release PLL_USB */
    RESETS_SET->RESET = (uint32_t) RP2040_RESET_PLL_USB_BIT;
    RESETS_CLR->RESET = (uint32_t) RP2040_RESET_PLL_USB_BIT;
    while ((RESETS->RESET_DONE & (uint32_t) RP2040_RESET_PLL_USB_BIT) == 0U)
    {
    }

    /* Program REFDIV=1, FBDIV_INT=100 -> 1200 MHz VCO */
    PLL_USB->CS = 1U;
    PLL_USB->FBDIV_INT = 100U;

    /* Power up main PLL and VCO and wait for LOCK */
    PLL_USB_CLR->PWR = PLL_PWR_PD_BIT | PLL_PWR_VCOPD_BIT;
    while ((PLL_USB->CS & PLL_CS_LOCK_BIT) == 0U)
    {
    }

    /* Program POSTDIV1=5, POSTDIV2=5 -> 48 MHz and power up post-dividers */
    PLL_USB->PRIM = (5U << PLL_PRIM_POSTDIV1_LSB) | (5U << PLL_PRIM_POSTDIV2_LSB);
    PLL_USB_CLR->PWR = PLL_PWR_POSTDIVPD_BIT;

    /* Route clk_usb to clksrc_pll_usb (AUXSRC=0) with 1.0 divider and enable */
    *CLK_USB_DIV = CLK_USB_DIV_INT_1;
    *CLK_USB_CTRL = CLK_USB_CTRL_ENABLE_BIT;
}

/**
 * @internal
 * @brief      Encode an ASCII string into a USB UTF-16LE string descriptor.
 * @param[in]  text    NUL-terminated ASCII string (max 30 chars).
 * @param[out] out_buf Destination buffer of at least 64 bytes.
 * @return     Total descriptor length in bytes.
 */
static uint16_t NIL_USB_HID_build_string_desc(const char *text,
                                              uint8_t *out_buf)
{
    uint16_t char_count = 0U;

    while ((text[char_count] != '\0') && (char_count < 30U))
    {
        out_buf[2U + (char_count * 2U)] = (uint8_t) text[char_count];
        out_buf[3U + (char_count * 2U)] = 0x00U;
        char_count = (uint16_t) (char_count + 1U);
    }

    const uint16_t total_len = (uint16_t) (2U + (char_count * 2U));
    out_buf[0U] = (uint8_t) total_len;
    out_buf[1U] = NIL_USB_HID_DESC_STRING;
    return total_len;
}

/**
 * @internal
 * @brief   Stall EP0 IN and EP0 OUT on an unsupported control request.
 */
NIL_ATTR_NOINLINE
static void NIL_USB_HID_ep0_stall(void)
{
    NIL_USB_HID_ep0_stage = NIL_USB_HID_EP0_STAGE_IDLE;
    USBCTRL_SET->EP_STALL_ARM = USB_EP_STALL_ARM_EP0_IN_BIT | USB_EP_STALL_ARM_EP0_OUT_BIT;
    USBCTRL_DPRAM->EP_BUF_CTRL[0U].IN = USB_BUF_CTRL_STALL_BIT;
    USBCTRL_DPRAM->EP_BUF_CTRL[0U].OUT = USB_BUF_CTRL_STALL_BIT;
}

/**
 * @internal
 * @brief   Transmit the next chunk (or ZLP) on EP0 IN.
 */
NIL_ATTR_NOINLINE
static void NIL_USB_HID_ep0_send_next_chunk(void)
{
    uint16_t chunk_len = NIL_USB_HID_ep0_tx_rem;
    if (chunk_len > NIL_USB_HID_EP0_MAX_PACKET_SIZE)
    {
        chunk_len = NIL_USB_HID_EP0_MAX_PACKET_SIZE;
    }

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
    NIL_USB_HID_ep0_in_pid = (uint8_t) (NIL_USB_HID_ep0_in_pid ^ 1U);

    NIL_USB_HID_arm_buf_ctrl(&USBCTRL_DPRAM->EP_BUF_CTRL[0U].IN, ctrl);
}

/**
 * @internal
 * @brief   Arm EP0 OUT to receive the 0-byte DATA1 status ZLP from the host.
 */
NIL_ATTR_NOINLINE
static void NIL_USB_HID_ep0_expect_status_out(void)
{
    NIL_USB_HID_ep0_stage = NIL_USB_HID_EP0_STAGE_STATUS_OUT;
    NIL_USB_HID_arm_buf_ctrl(&USBCTRL_DPRAM->EP_BUF_CTRL[0U].OUT, USB_BUF_CTRL_DATA1_PID_BIT);
}

/**
 * @internal
 * @ref     USB 2.0 Specification Section 8.5.3 (Control Transfers)
 * @brief   Begin a Device-to-Host control IN data transfer on EP0.
 */
NIL_ATTR_NOINLINE
static void NIL_USB_HID_ep0_start_in(const uint8_t *data,
                                     uint16_t len,
                                     uint16_t req_len)
{
    if (req_len == 0U)
    {
        NIL_USB_HID_ep0_expect_status_out();
        return;
    }

    const uint16_t xfer_len = (len < req_len) ? len : req_len;

    NIL_USB_HID_ep0_tx_ptr = data;
    NIL_USB_HID_ep0_tx_rem = xfer_len;
    NIL_USB_HID_ep0_send_zlp = ((xfer_len < req_len) && ((xfer_len % NIL_USB_HID_EP0_MAX_PACKET_SIZE) == 0U))
                               ? NIL_TRUE
                               : NIL_FALSE;
    NIL_USB_HID_ep0_stage = NIL_USB_HID_EP0_STAGE_DATA_IN;
    NIL_USB_HID_ep0_in_pid = 1U;

    NIL_USB_HID_ep0_send_next_chunk();
}

/**
 * @internal
 * @brief   Send a 0-byte DATA1 status ACK on EP0 IN.
 */
NIL_ATTR_NOINLINE
static void NIL_USB_HID_ep0_ack_in(void)
{
    NIL_USB_HID_ep0_stage = NIL_USB_HID_EP0_STAGE_STATUS_IN;
    NIL_USB_HID_ep0_in_pid = 1U;
    NIL_USB_HID_arm_buf_ctrl(&USBCTRL_DPRAM->EP_BUF_CTRL[0U].IN,
                             USB_BUF_CTRL_FULL_BIT | USB_BUF_CTRL_DATA1_PID_BIT);
}

/**
 * @internal
 * @brief   Configure EP1 IN (16-byte Interrupt) and EP2 IN (64-byte Interrupt) in USB DPRAM.
 */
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

/**
 * @internal
 * @brief   Clear cached keyboard report payload to all keys released.
 */
static void NIL_USB_HID_clear_last_report(void)
{
    NIL_USB_HID_last_report[0U] = NIL_USB_HID_REPORT_ID_KBD;
    for (uint32_t idx = 1U; idx < NIL_USB_HID_KBD_REPORT_SIZE; ++idx)
    {
        NIL_USB_HID_last_report[idx] = 0U;
    }
}

/**
 * @internal
 * @brief   Reset USB device state and hardware flags after a USB Bus Reset.
 */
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

/**
 * @internal
 * @ref     USB 2.0 Section 9.4.3; HID 1.11 Section 7.1.1
 * @brief   Handle Standard GET_DESCRIPTOR requests and passively fingerprint
 *          the host OS from its descriptor wLength request pattern.
 * @details Enumeration signatures:
 *            - Windows: Config wLength == 255 or HID Report wLength == len + 64
 *            - macOS  : String wLength == 2 probe before exact length
 *            - Linux  : String wLength == 255 with exact Config & HID Report len
 */
NIL_ATTR_NOINLINE
static void NIL_USB_HID_handle_get_descriptor(uint8_t recipient,
                                              uint16_t w_value,
                                              uint16_t w_index,
                                              uint16_t w_length)
{
    const uint8_t desc_type = (uint8_t) (w_value >> 8);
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

            if (desc_idx == 0U)
            {
                NIL_USB_HID_ep0_start_in(NIL_USB_HID_string_lang_id,
                                         (uint16_t) sizeof(NIL_USB_HID_string_lang_id),
                                         w_length);
            }
            else if (desc_idx <= 3U)
            {
                const uint16_t len = NIL_USB_HID_build_string_desc(NIL_USB_HID_strings[desc_idx - 1U],
                                                                   NIL_USB_HID_ep0_scratch);
                NIL_USB_HID_ep0_start_in(NIL_USB_HID_ep0_scratch, len, w_length);
            }
            else
            {
                NIL_USB_HID_ep0_stall();
            }
            break;

        case NIL_USB_HID_DESC_HID:
            if ((recipient != NIL_USB_HID_REQ_RECIP_INTERFACE) || (w_index > 1U))
            {
                NIL_USB_HID_ep0_stall();
            }
            else if (w_index == 1U)
            {
                NIL_USB_HID_ep0_start_in(&NIL_USB_HID_config_desc[43U], 9U, w_length);
            }
            else
            {
                NIL_USB_HID_ep0_start_in(&NIL_USB_HID_config_desc[18U], 9U, w_length);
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

/**
 * @internal
 * @ref     USB 2.0 Chapter 9; HID 1.11 Section 7.2
 * @brief   Parse and dispatch an 8-byte USB SETUP packet from DPRAM.
 */
NIL_ATTR_NOINLINE
static void NIL_USB_HID_handle_setup_packet(void)
{
    uint8_t setup[8U];
    for (uint32_t idx = 0U; idx < 8U; ++idx)
    {
        setup[idx] = USBCTRL_DPRAM->SETUP_PACKET[idx];
    }

    const uint8_t req_type = setup[0U];
    const uint8_t recipient = (uint8_t) (req_type & NIL_USB_HID_REQ_RECIP_MASK);
    const uint8_t request = setup[1U];
    const uint16_t w_value = (uint16_t) ((uint16_t) setup[2U] | ((uint16_t) setup[3U] << 8));
    const uint16_t w_index = (uint16_t) ((uint16_t) setup[4U] | ((uint16_t) setup[5U] << 8));
    const uint16_t w_length = (uint16_t) ((uint16_t) setup[6U] | ((uint16_t) setup[7U] << 8));

    /* Clear any stale EP0 buffer control state before starting the new transfer */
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
                        volatile uint8_t *const tx_dst = NIL_USB_HID_web_tx_buf;
                        for (uint32_t idx = 0U; idx < NIL_USB_HID_WEB_PACKET_SIZE; ++idx)
                        {
                            tx_dst[idx] = 0U;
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
                    NIL_USB_HID_idle_rate[iface] = (uint8_t) (w_value >> 8);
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

/**
 * @internal
 * @brief   Handle completed endpoint buffer transfers reported in BUFF_STATUS.
 */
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
                    const uint16_t copy_len = (rx_len > NIL_USB_HID_WEB_PACKET_SIZE)
                                              ? NIL_USB_HID_WEB_PACKET_SIZE
                                              : rx_len;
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

/**
 * @brief   RP2040 USB Controller ISR (NVIC IRQ 5).
 */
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

/**
 * @brief   Initialize 48 MHz USB clock, RP2040 USBCTRL peripheral, and attach
 *          as a Full-Speed USB HID Keyboard + Consumer Control device.
 */
void NIL_USB_HID_init(void)
{
    NIL_USB_HID_clock_init();

    /* Reset and release USBCTRL peripheral */
    RESETS_SET->RESET = (uint32_t) RP2040_RESET_USBCTRL_BIT;
    RESETS_CLR->RESET = (uint32_t) RP2040_RESET_USBCTRL_BIT;
    while ((RESETS->RESET_DONE & (uint32_t) RP2040_RESET_USBCTRL_BIT) == 0U)
    {
    }

    /* Zero all 4 KB of USB Dual-Port RAM */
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

    /* Route internal PHY and force VBUS detect (no dedicated VBUS sense pin) */
    USBCTRL->USB_MUXING = USB_MUXING_TO_PHY_BIT | USB_MUXING_SOFTCON_BIT;
    USBCTRL->USB_PWR = USB_PWR_VBUS_DETECT_BIT | USB_PWR_VBUS_DETECT_OVR_EN_BIT;

    /* Enable controller in Device mode */
    USBCTRL->MAIN_CTRL = USB_MAIN_CTRL_CONTROLLER_EN_BIT;

    /* Single-buffered EP0 interrupts; enable BUFF_STATUS, BUS_RESET, SETUP_REQ */
    USBCTRL->SIE_CTRL = USB_SIE_CTRL_EP0_INT_1BUF_BIT;
    USBCTRL->INTE = USB_INTS_BUFF_STATUS_BIT |
                    USB_INTS_BUS_RESET_BIT |
                    USB_INTS_SETUP_REQ_BIT;

    /* Clear any pending IRQ 5 and enable USBCTRL interrupt in NVIC */
    *NVIC_ICPR = (uint32_t) RP2040_IRQ_USBCTRL_BIT;
    *NVIC_ISER = (uint32_t) RP2040_IRQ_USBCTRL_BIT;

    /* Enable 1.5 kOhm D+ pull-up to signal Full-Speed device attachment */
    USBCTRL_SET->SIE_CTRL = USB_SIE_CTRL_PULLUP_EN_BIT;
}

/**
 * @brief   Detach the USB 1.5 kOhm D+ pull-up and mask USBCTRL IRQ.
 */
void NIL_USB_HID_disconnect(void)
{
    *NVIC_ICER = (uint32_t) RP2040_IRQ_USBCTRL_BIT;
    USBCTRL_CLR->SIE_CTRL = USB_SIE_CTRL_PULLUP_EN_BIT;
    NIL_USB_HID_configured = NIL_FALSE;
}

/**
 * @brief      Register callbacks for Vendor WebHID Interface 1 reports.
 */
void NIL_USB_HID_set_web_callbacks(NIL_USB_HID_web_rx_cb_t rx_cb,
                                   NIL_USB_HID_web_tx_cb_t tx_cb)
{
    NIL_USB_HID_web_rx_cb = rx_cb;
    NIL_USB_HID_web_tx_cb = tx_cb;
}

/**
 * @brief      Select keyboard layout at runtime (NIL_TRUE = US-QWERTY, NIL_FALSE = ABNT2).
 */
void NIL_USB_HID_set_layout_us(bool_t is_us)
{
    NIL_USB_HID_layout_us = (is_us == NIL_TRUE) ? NIL_TRUE : NIL_FALSE;
}

/**
 * @brief      Return active runtime keyboard layout (NIL_TRUE = US-QWERTY).
 */
bool_t NIL_USB_HID_get_layout_us(void)
{
    return NIL_USB_HID_layout_us;
}

/**
 * @brief   Return NIL_TRUE once the host has completed SET_CONFIGURATION.
 */
bool_t NIL_USB_HID_is_configured(void)
{
    return NIL_USB_HID_configured;
}

/**
 * @brief   Return NIL_TRUE when enumerated (including HID report descriptor)
 *          and EP1 IN is idle and not halted.
 */
bool_t NIL_USB_HID_is_ready(void)
{
    return ((NIL_USB_HID_configured == NIL_TRUE) &&
            (NIL_USB_HID_desc_sent == NIL_TRUE) &&
            (NIL_USB_HID_ep1_in_busy == NIL_FALSE) &&
            (NIL_USB_HID_ep1_in_halted == NIL_FALSE))
           ? NIL_TRUE
           : NIL_FALSE;
}

/**
 * @brief      Transmit a 9-byte USB HID Keyboard report (Report ID 1) on EP1 IN.
 * @param[in]  modifiers Modifier bitmask (NIL_USB_HID_MOD_*).
 * @param[in]  keycodes  Up to 6 simultaneous HID keycodes (0x00 for empty slots).
 * @return     NIL_TRUE if queued for transmission, NIL_FALSE if invalid/busy/unconfigured.
 */
bool_t NIL_USB_HID_send_report(uint8_t modifiers,
                               const uint8_t keycodes[6U])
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
        NIL_USB_HID_ep1_in_pid = (uint8_t) (NIL_USB_HID_ep1_in_pid ^ 1U);

        NIL_USB_HID_arm_buf_ctrl(&USBCTRL_DPRAM->EP_BUF_CTRL[1U].IN, ctrl);
        queued = NIL_TRUE;
    }

    NIL_IRQ_RESTORE(primask);

    return queued;
}

/**
 * @brief      Convenience helper to transmit a single key (or release with 0, 0).
 * @param[in]  modifiers Modifier bitmask (NIL_USB_HID_MOD_*).
 * @param[in]  keycode   HID Usage ID (NIL_USB_HID_KEY_*).
 * @return     NIL_TRUE if queued, NIL_FALSE otherwise.
 */
bool_t NIL_USB_HID_send_key(uint8_t modifiers,
                            uint8_t keycode)
{
    const uint8_t keys[6U] = { keycode, 0U, 0U, 0U, 0U, 0U };
    return NIL_USB_HID_send_report(modifiers, keys);
}

/**
 * @brief      Transmit a 3-byte USB HID Consumer Control report (Report ID 2)
 *             on EP1 IN (e.g., NIL_USB_HID_CONSUMER_AC_HOME or NONE).
 * @param[in]  usage 16-bit Consumer Page (0x0C) usage ID.
 * @return     NIL_TRUE if queued, NIL_FALSE otherwise.
 */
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
        USBCTRL_DPRAM->EPX_DATA[2U] = (uint8_t) (usage >> 8);

        uint32_t ctrl = NIL_USB_HID_CONSUMER_REPORT_SIZE | USB_BUF_CTRL_FULL_BIT;
        if (NIL_USB_HID_ep1_in_pid != 0U)
        {
            ctrl |= USB_BUF_CTRL_DATA1_PID_BIT;
        }
        NIL_USB_HID_ep1_in_pid = (uint8_t) (NIL_USB_HID_ep1_in_pid ^ 1U);

        NIL_USB_HID_arm_buf_ctrl(&USBCTRL_DPRAM->EP_BUF_CTRL[1U].IN, ctrl);
        queued = NIL_TRUE;
    }

    NIL_IRQ_RESTORE(primask);

    return queued;
}

/**
 * @brief      Translate a printable ASCII character into a USB HID modifier
 *             mask and Usage ID for the active layout (NIL_USB_HID_LAYOUT_ABNT2).
 * @param[in]  ch      ASCII character to translate.
 * @param[out] out_mod Destination for HID modifier bitmask.
 * @param[out] out_key Destination for HID Usage ID.
 * @return     NIL_TRUE if mapped, NIL_FALSE for unsupported characters or NULL pointers.
 */
bool_t NIL_USB_HID_ascii_to_key(char ch,
                                uint8_t *out_mod,
                                uint8_t *out_key)
{
    uint8_t mod = NIL_USB_HID_MOD_NONE;
    uint8_t key = NIL_USB_HID_KEY_NONE;

    if ((out_mod == NULL) || (out_key == NULL))
    {
        return NIL_FALSE;
    }

    if ((ch >= 'a') && (ch <= 'z'))
    {
        key = (uint8_t) (NIL_USB_HID_KEY_A + (uint8_t) (ch - 'a'));
    }
    else if ((ch >= 'A') && (ch <= 'Z'))
    {
        mod = NIL_USB_HID_MOD_LSHIFT;
        key = (uint8_t) (NIL_USB_HID_KEY_A + (uint8_t) (ch - 'A'));
    }
    else if ((ch >= '1') && (ch <= '9'))
    {
        key = (uint8_t) (NIL_USB_HID_KEY_1 + (uint8_t) (ch - '1'));
    }
    else
    {
        switch (ch)
        {
            case '0':  key = NIL_USB_HID_KEY_0;     break;
            case ' ':  key = NIL_USB_HID_KEY_SPACE; break;
            case '\n':
            case '\r': key = NIL_USB_HID_KEY_ENTER; break;
            case '\t': key = NIL_USB_HID_KEY_TAB;   break;
            case '-':  key = 0x2DU;                 break;
            case '_':  mod = NIL_USB_HID_MOD_LSHIFT; key = 0x2DU; break;
            case '=':  key = 0x2EU;                 break;
            case '+':  mod = NIL_USB_HID_MOD_LSHIFT; key = 0x2EU; break;
            case '[':
                key = (NIL_USB_HID_layout_us == NIL_TRUE) ? 0x2FU : 0x30U;
                break;
            case '{':
                mod = NIL_USB_HID_MOD_LSHIFT;
                key = (NIL_USB_HID_layout_us == NIL_TRUE) ? 0x2FU : 0x30U;
                break;
            case ']':
                key = (NIL_USB_HID_layout_us == NIL_TRUE) ? 0x30U : 0x32U;
                break;
            case '}':
                mod = NIL_USB_HID_MOD_LSHIFT;
                key = (NIL_USB_HID_layout_us == NIL_TRUE) ? 0x30U : 0x32U;
                break;
            case '\\':
                key = (NIL_USB_HID_layout_us == NIL_TRUE) ? 0x31U : 0x64U;
                break;
            case '|':
                mod = NIL_USB_HID_MOD_LSHIFT;
                key = (NIL_USB_HID_layout_us == NIL_TRUE) ? 0x31U : 0x64U;
                break;
            case ';':
                key = (NIL_USB_HID_layout_us == NIL_TRUE) ? 0x33U : 0x38U;
                break;
            case ':':
                mod = NIL_USB_HID_MOD_LSHIFT;
                key = (NIL_USB_HID_layout_us == NIL_TRUE) ? 0x33U : 0x38U;
                break;
            case '\'':
                key = (NIL_USB_HID_layout_us == NIL_TRUE) ? 0x34U : 0x35U;
                break;
            case '"':
                mod = NIL_USB_HID_MOD_LSHIFT;
                key = (NIL_USB_HID_layout_us == NIL_TRUE) ? 0x34U : 0x35U;
                break;
            case '`':
                if (NIL_USB_HID_layout_us == NIL_FALSE)
                {
                    return NIL_FALSE;
                }
                key = 0x35U;
                break;
            case '~':
                if (NIL_USB_HID_layout_us == NIL_FALSE)
                {
                    return NIL_FALSE;
                }
                mod = NIL_USB_HID_MOD_LSHIFT;
                key = 0x35U;
                break;
            case '/':
                key = (NIL_USB_HID_layout_us == NIL_TRUE) ? 0x38U : NIL_USB_HID_KEY_KP_SLASH;
                break;
            case '?':
                if (NIL_USB_HID_layout_us == NIL_TRUE)
                {
                    mod = NIL_USB_HID_MOD_LSHIFT;
                    key = 0x38U;
                }
                else
                {
                    mod = NIL_USB_HID_MOD_RALT;
                    key = NIL_USB_HID_KEY_W;
                }
                break;
            case ',':  key = 0x36U;                 break;
            case '<':  mod = NIL_USB_HID_MOD_LSHIFT; key = 0x36U; break;
            case '.':  key = 0x37U;                 break;
            case '>':  mod = NIL_USB_HID_MOD_LSHIFT; key = 0x37U; break;
            case '!':  mod = NIL_USB_HID_MOD_LSHIFT; key = NIL_USB_HID_KEY_1; break;
            case '@':  mod = NIL_USB_HID_MOD_LSHIFT; key = NIL_USB_HID_KEY_2; break;
            case '#':  mod = NIL_USB_HID_MOD_LSHIFT; key = NIL_USB_HID_KEY_3; break;
            case '$':  mod = NIL_USB_HID_MOD_LSHIFT; key = NIL_USB_HID_KEY_4; break;
            case '%':  mod = NIL_USB_HID_MOD_LSHIFT; key = NIL_USB_HID_KEY_5; break;
            case '^':  mod = NIL_USB_HID_MOD_LSHIFT; key = NIL_USB_HID_KEY_6; break;
            case '&':  mod = NIL_USB_HID_MOD_LSHIFT; key = NIL_USB_HID_KEY_7; break;
            case '*':  mod = NIL_USB_HID_MOD_LSHIFT; key = NIL_USB_HID_KEY_8; break;
            case '(':  mod = NIL_USB_HID_MOD_LSHIFT; key = NIL_USB_HID_KEY_9; break;
            case ')':  mod = NIL_USB_HID_MOD_LSHIFT; key = NIL_USB_HID_KEY_0; break;
            default:
                return NIL_FALSE;
        }
    }

    *out_mod = mod;
    *out_key = key;
    return NIL_TRUE;
}

/**
 * @brief   Return the latest keyboard LED bitmask received via SET_REPORT.
 */
uint8_t NIL_USB_HID_get_leds(void)
{
    return NIL_USB_HID_leds;
}

/**
 * @brief   Return the host OS passively fingerprinted during USB enumeration.
 */
NIL_USB_HID_host_os_t NIL_USB_HID_get_detected_os(void)
{
    return NIL_USB_HID_detected_os;
}
