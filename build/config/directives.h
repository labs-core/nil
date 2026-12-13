/*
 * Copyright (C) 2026 Manoel Augusto de Souza Serafim - Core Labs
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
/**
 * @file      directives.h
 * @brief     Documentation of compile-time configuration macros for `nil`.
 * @details   Reference file only (not included directly by source files).
 *            Override any directive via compiler flags (`-D<NAME>=<VAL>`).
 *
 * @copyright (C) 2026, Manoel Augusto de Souza Serafim
 *            All rights reserved.
 *
 * @author    Manoel Serafim
 * @email     manoel.serafim@proton.me
 * @github    https://github.com/manoel-serafim
 */

/**
 * @def   NIL_USB_HID_LAYOUT_ABNT2
 * @brief Selects the ASCII-to-HID translation table in `code/hal/usb/usb_hid.c`.
 * @details
 *        - `1U` (default): Brazilian Portuguese ABNT2 (`00010416`).
 *        - `0U`: Standard US-QWERTY (`00000409`).
 */
#define NIL_USB_HID_LAYOUT_ABNT2 (1U)
