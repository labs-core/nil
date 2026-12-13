/*
 * Copyright (C) 2026 Manoel Augusto de Souza Serafim - Core Labs
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
/* (C) 2026 Manoel Serafim — compiler attributes, bit/radix math, IRQ guards */
#ifndef NIL_MACRO_H_
#define NIL_MACRO_H_

#include "types.h"

#define NIL_ATTR_INLINE     static inline __attribute__((always_inline))
#define NIL_ATTR_NOINLINE   __attribute__((noinline))
#define NIL_ATTR_RAMFUNC    __attribute__((section(".ramfunc")))
#define NIL_ATTR_ALIGNED(n) __attribute__((aligned(n)))
#define NIL_ATTR_NORETURN   _Noreturn

/* Power-of-two bit, radix, and alignment helpers (Linux kernel idioms, zero runtime division) */
#define NIL_BIT(n)          (1U << (n))
#define NIL_ALIGN_UP(x, a)  (((x) + ((a) - 1U)) & ~((a) - 1U))
#define NIL_IS_ALIGNED(x, a) (((x) & ((a) - 1U)) == 0U)
#define NIL_ARRAY_SIZE(a)   (sizeof(a) / sizeof((a)[0]))
#define NIL_MIN(a, b)       (((a) < (b)) ? (a) : (b))

/* Fixed-point Q8 channel scaling: exact floor((v * (s + (s >> 7))) / 256) avoids /255 */
#define NIL_SCALE_U8(v, s)  ((uint8_t) ((((uint32_t) (v)) * ((uint32_t) (s) + ((uint32_t) (s) >> 7U))) >> 8U))

#define NIL_IRQ_SAVE(state_var) do { \
    __asm__ volatile ("mrs %0, primask\n\tcpsid i" : "=r" (state_var) :: "memory"); \
} while (0)

#define NIL_IRQ_RESTORE(state_var) do { \
    __asm__ volatile ("msr primask, %0" : : "r" (state_var) : "memory"); \
} while (0)

NIL_ATTR_INLINE uint16_t NIL_get_le16(const uint8_t *p)
{
    return (uint16_t) ((uint16_t) p[0U] | ((uint16_t) p[1U] << 8U));
}

NIL_ATTR_INLINE uint32_t NIL_get_le32(const uint8_t *p)
{
    return (uint32_t) p[0U] |
           ((uint32_t) p[1U] << 8U) |
           ((uint32_t) p[2U] << 16U) |
           ((uint32_t) p[3U] << 24U);
}

NIL_ATTR_INLINE void NIL_put_le32(uint8_t *p, uint32_t v)
{
    p[0U] = (uint8_t) (v & 0xFFU);
    p[1U] = (uint8_t) ((v >> 8U) & 0xFFU);
    p[2U] = (uint8_t) ((v >> 16U) & 0xFFU);
    p[3U] = (uint8_t) ((v >> 24U) & 0xFFU);
}

#endif /* NIL_MACRO_H_ */
