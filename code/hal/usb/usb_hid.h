/**
 * @file      usb_hid.h
 * @brief     Bare-metal RP2040 USB 1.1 Full-Speed HID Keyboard + Consumer Control driver.
 * @details   Drives the RP2040 native USBCTRL peripheral and 4 KB Dual-Port
 *            RAM directly with zero SDK dependencies. Exposes a multi-report
 *            USB HID 1.11 interface on EP1 IN (Report ID 1: 6KRO Keyboard,
 *            Report ID 2: Consumer Control) plus passive host OS detection.
 *
 * @ref       RP2040 Datasheet Section 4.1 (USB Controller)
 * @ref       USB 2.0 Specification Chapter 9; Device Class Definition for HID 1.11
 *
 * @copyright (C) 2026, Manoel Augusto de Souza Serafim
 *            All rights reserved.
 *
 * @author    Manoel Serafim
 * @email     manoel.serafim@proton.me
 * @github    https://github.com/manoel-serafim
 */
#ifndef NIL_USB_HID_H_
#define NIL_USB_HID_H_

#include "types.h"

/* === USB HID Keyboard Modifier Bitmasks === */
#define NIL_USB_HID_MOD_NONE            (0x00U)
#define NIL_USB_HID_MOD_LCTRL           (1U << 0)
#define NIL_USB_HID_MOD_LSHIFT          (1U << 1)
#define NIL_USB_HID_MOD_LALT            (1U << 2)
#define NIL_USB_HID_MOD_LGUI            (1U << 3)
#define NIL_USB_HID_MOD_RCTRL           (1U << 4)
#define NIL_USB_HID_MOD_RSHIFT          (1U << 5)
#define NIL_USB_HID_MOD_RALT            (1U << 6)
#define NIL_USB_HID_MOD_RGUI            (1U << 7)

/* === USB HID Keyboard LED Output Bitmasks === */
#define NIL_USB_HID_LED_NUM_LOCK        (1U << 0)
#define NIL_USB_HID_LED_CAPS_LOCK       (1U << 1)
#define NIL_USB_HID_LED_SCROLL_LOCK     (1U << 2)
#define NIL_USB_HID_LED_COMPOSE         (1U << 3)
#define NIL_USB_HID_LED_KANA            (1U << 4)

/* === Keyboard Layout Selection (1 = ABNT2 PT-BR, 0 = US-QWERTY) === */
#ifndef NIL_USB_HID_LAYOUT_ABNT2
    #define NIL_USB_HID_LAYOUT_ABNT2 (1U)
#endif /* NIL_USB_HID_LAYOUT_ABNT2 */

/* === Common USB HID Usage IDs (Keyboard/Keypad Page 0x07) === */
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

/* === USB HID Consumer Control Usage IDs (Page 0x0C) === */
#define NIL_USB_HID_CONSUMER_NONE       (0x0000U)
#define NIL_USB_HID_CONSUMER_AL_BROWSER (0x0196U)
#define NIL_USB_HID_CONSUMER_AC_HOME    (0x0223U)

/**
 * @enum  NIL_USB_HID_host_os_t
 * @brief Host OS passively fingerprinted from USB enumeration descriptor lengths.
 */
typedef enum
{
    NIL_USB_HID_OS_UNKNOWN = 0U,
    NIL_USB_HID_OS_WINDOWS = 1U,
    NIL_USB_HID_OS_LINUX   = 2U,
    NIL_USB_HID_OS_MACOS   = 3U
} NIL_USB_HID_host_os_t;

typedef void (*NIL_USB_HID_web_rx_cb_t)(const uint8_t *rx_pkt,
                                        uint16_t rx_len);
typedef void (*NIL_USB_HID_web_tx_cb_t)(uint8_t *tx_pkt);

void USBCTRL_IRQ_Handler(void);
void NIL_USB_HID_init(void);
void NIL_USB_HID_disconnect(void);
void NIL_USB_HID_set_web_callbacks(NIL_USB_HID_web_rx_cb_t rx_cb,
                                   NIL_USB_HID_web_tx_cb_t tx_cb);
void NIL_USB_HID_set_layout_us(bool_t is_us);
bool_t NIL_USB_HID_get_layout_us(void);
bool_t NIL_USB_HID_is_configured(void);
bool_t NIL_USB_HID_is_ready(void);
bool_t NIL_USB_HID_send_report(uint8_t modifiers,
                               const uint8_t keycodes[6U]);
bool_t NIL_USB_HID_send_key(uint8_t modifiers,
                            uint8_t keycode);
bool_t NIL_USB_HID_send_consumer(uint16_t usage);
bool_t NIL_USB_HID_ascii_to_key(char ch,
                                uint8_t *out_mod,
                                uint8_t *out_key);
uint8_t NIL_USB_HID_get_leds(void);
NIL_USB_HID_host_os_t NIL_USB_HID_get_detected_os(void);

#endif /* NIL_USB_HID_H_ */
