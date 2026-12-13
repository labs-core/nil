/*
 * Copyright (C) 2026 Manoel Augusto de Souza Serafim - Core Labs
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
/* (C) 2026 Manoel Serafim — freestanding fixed-width types and MMIO qualifiers */
#ifndef NIL_TYPES_H_
#define NIL_TYPES_H_

#ifndef NULL
    #define NULL ((void *) 0)
#endif

#define __I  volatile const
#define __O  volatile
#define __IO volatile

typedef signed char    int8_t;
typedef unsigned char  uint8_t;
typedef signed short   int16_t;
typedef unsigned short uint16_t;
typedef signed int     int32_t;
typedef unsigned int   uint32_t;
typedef uint8_t        bool_t;

#define NIL_FALSE ((bool_t) 0U)
#define NIL_TRUE  ((bool_t) 1U)

_Static_assert(sizeof(uint8_t) == 1U, "uint8_t != 1B");
_Static_assert(sizeof(uint16_t) == 2U, "uint16_t != 2B");
_Static_assert(sizeof(uint32_t) == 4U, "uint32_t != 4B");

#endif /* NIL_TYPES_H_ */
