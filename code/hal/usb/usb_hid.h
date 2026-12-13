/*
 * Copyright (C) 2026 Manoel Augusto de Souza Serafim - Core Labs
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
/* (C) 2026 Manoel Serafim — RP2040 Full-Speed USB HID Keyboard + Consumer + WebHID */
#ifndef NIL_USB_HID_H_
#define NIL_USB_HID_H_

#include "types.h"
#include "macro.h"

#define NIL_USB_HID_MOD_NONE            (0x00U)
#define NIL_USB_HID_MOD_LCTRL           NIL_BIT(0)
#define NIL_USB_HID_MOD_LSHIFT          NIL_BIT(1)
#define NIL_USB_HID_MOD_LALT            NIL_BIT(2)
#define NIL_USB_HID_MOD_LGUI            NIL_BIT(3)
#define NIL_USB_HID_MOD_RCTRL           NIL_BIT(4)
#define NIL_USB_HID_MOD_RSHIFT          NIL_BIT(5)
#define NIL_USB_HID_MOD_RALT            NIL_BIT(6)
#define NIL_USB_HID_MOD_RGUI            NIL_BIT(7)

#define NIL_USB_HID_LED_NUM_LOCK        NIL_BIT(0)
#define NIL_USB_HID_LED_CAPS_LOCK       NIL_BIT(1)
#define NIL_USB_HID_LED_SCROLL_LOCK     NIL_BIT(2)
#define NIL_USB_HID_LED_COMPOSE         NIL_BIT(3)
#define NIL_USB_HID_LED_KANA            NIL_BIT(4)

#ifndef NIL_USB_HID_LAYOUT_ABNT2
    #define NIL_USB_HID_LAYOUT_ABNT2    (1U)
#endif

#define NIL_USB_HID_KEY_NONE            (0x00U)
#define NIL_USB_HID_KEY_A               (0x04U)
#define NIL_USB_HID_KEY_B               (0x05U)
#define NIL_USB_HID_KEY_C               (0x06U)
#define NIL_USB_HID_KEY_D               (0x07U)
#define NIL_USB_HID_KEY_E               (0x08U)
#define NIL_USB_HID_KEY_F               (0x09U)
#define NIL_USB_HID_KEY_G               (0x0AU)
#define NIL_USB_HID_KEY_H               (0x0BU)
#define NIL_USB_HID_KEY_I               (0x0CU)
#define NIL_USB_HID_KEY_J               (0x0DU)
#define NIL_USB_HID_KEY_K               (0x0EU)
#define NIL_USB_HID_KEY_L               (0x0FU)
#define NIL_USB_HID_KEY_M               (0x10U)
#define NIL_USB_HID_KEY_N               (0x11U)
#define NIL_USB_HID_KEY_O               (0x12U)
#define NIL_USB_HID_KEY_P               (0x13U)
#define NIL_USB_HID_KEY_Q               (0x14U)
#define NIL_USB_HID_KEY_R               (0x15U)
#define NIL_USB_HID_KEY_S               (0x16U)
#define NIL_USB_HID_KEY_T               (0x17U)
#define NIL_USB_HID_KEY_U               (0x18U)
#define NIL_USB_HID_KEY_V               (0x19U)
#define NIL_USB_HID_KEY_W               (0x1AU)
#define NIL_USB_HID_KEY_X               (0x1BU)
#define NIL_USB_HID_KEY_Y               (0x1CU)
#define NIL_USB_HID_KEY_Z               (0x1DU)
#define NIL_USB_HID_KEY_1               (0x1EU)
#define NIL_USB_HID_KEY_2               (0x1FU)
#define NIL_USB_HID_KEY_3               (0x20U)
#define NIL_USB_HID_KEY_4               (0x21U)
#define NIL_USB_HID_KEY_5               (0x22U)
#define NIL_USB_HID_KEY_6               (0x23U)
#define NIL_USB_HID_KEY_7               (0x24U)
#define NIL_USB_HID_KEY_8               (0x25U)
#define NIL_USB_HID_KEY_9               (0x26U)
#define NIL_USB_HID_KEY_0               (0x27U)
#define NIL_USB_HID_KEY_ENTER           (0x28U)
#define NIL_USB_HID_KEY_ESC             (0x29U)
#define NIL_USB_HID_KEY_BACKSPACE       (0x2AU)
#define NIL_USB_HID_KEY_TAB             (0x2BU)
#define NIL_USB_HID_KEY_SPACE           (0x2CU)
#define NIL_USB_HID_KEY_KP_SLASH        (0x54U)

#define NIL_USB_HID_CONSUMER_NONE       (0x0000U)
#define NIL_USB_HID_CONSUMER_AL_BROWSER (0x0196U)
#define NIL_USB_HID_CONSUMER_AC_HOME    (0x0223U)

typedef enum
{
    NIL_USB_HID_OS_UNKNOWN = 0U,
    NIL_USB_HID_OS_WINDOWS = 1U,
    NIL_USB_HID_OS_LINUX   = 2U,
    NIL_USB_HID_OS_MACOS   = 3U
} NIL_USB_HID_host_os_t;

typedef void (*NIL_USB_HID_web_rx_cb_t)(const uint8_t *rx_pkt, uint16_t rx_len);
typedef void (*NIL_USB_HID_web_tx_cb_t)(uint8_t *tx_pkt);

/* Direct driver state references (zero call overhead for status queries) */
extern volatile bool_t                NIL_USB_HID_configured;
extern volatile bool_t                NIL_USB_HID_desc_sent;
extern volatile bool_t                NIL_USB_HID_ep1_in_busy;
extern volatile bool_t                NIL_USB_HID_ep1_in_halted;
extern volatile uint8_t               NIL_USB_HID_leds;
extern volatile NIL_USB_HID_host_os_t NIL_USB_HID_detected_os;
extern volatile bool_t                NIL_USB_HID_layout_us;

NIL_ATTR_INLINE void NIL_USB_HID_set_layout_us(bool_t is_us)
{
    NIL_USB_HID_layout_us = (is_us == NIL_TRUE) ? NIL_TRUE : NIL_FALSE;
}

NIL_ATTR_INLINE bool_t NIL_USB_HID_get_layout_us(void)
{
    return NIL_USB_HID_layout_us;
}

NIL_ATTR_INLINE bool_t NIL_USB_HID_is_configured(void)
{
    return NIL_USB_HID_configured;
}

NIL_ATTR_INLINE bool_t NIL_USB_HID_is_ready(void)
{
    return ((NIL_USB_HID_configured == NIL_TRUE) &&
            (NIL_USB_HID_desc_sent == NIL_TRUE) &&
            (NIL_USB_HID_ep1_in_busy == NIL_FALSE) &&
            (NIL_USB_HID_ep1_in_halted == NIL_FALSE))
           ? NIL_TRUE
           : NIL_FALSE;
}

NIL_ATTR_INLINE uint8_t NIL_USB_HID_get_leds(void)
{
    return NIL_USB_HID_leds;
}

NIL_ATTR_INLINE NIL_USB_HID_host_os_t NIL_USB_HID_get_detected_os(void)
{
    return NIL_USB_HID_detected_os;
}

void USBCTRL_IRQ_Handler(void);
void NIL_USB_HID_init(void);
void NIL_USB_HID_disconnect(void);
void NIL_USB_HID_set_web_callbacks(NIL_USB_HID_web_rx_cb_t rx_cb,
                                   NIL_USB_HID_web_tx_cb_t tx_cb);
bool_t NIL_USB_HID_send_report(uint8_t modifiers, const uint8_t keycodes[6U]);
bool_t NIL_USB_HID_send_key(uint8_t modifiers, uint8_t keycode);
bool_t NIL_USB_HID_send_consumer(uint16_t usage);
bool_t NIL_USB_HID_ascii_to_key(char ch, uint8_t *out_mod, uint8_t *out_key);

#endif /* NIL_USB_HID_H_ */
