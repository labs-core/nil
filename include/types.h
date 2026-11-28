/**
 * @file      types.h
 * @brief     Common freestanding type definitions for the entire project.
 * @details   Defines fixed-width integer types, boolean constants, NULL, and
 *            CMSIS-compatible MMIO access qualifiers without libc dependencies.
 *
 * @copyright (C) 2026, Manoel Augusto de Souza Serafim
 *            All rights reserved.
 *
 * @author    Manoel Serafim
 * @email     manoel.serafim@proton.me
 * @github    https://github.com/manoel-serafim
 */
#ifndef NIL_TYPES_H_
#define NIL_TYPES_H_

#ifndef NULL
    #define NULL ((void *) 0)
#endif /* NULL */

#define __I  volatile const /*!< Defines 'read only' permissions                 */
#define __O  volatile       /*!< Defines 'write only' permissions                */
#define __IO volatile       /*!< Defines 'read / write' permissions              */

typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef signed short int16_t;
typedef unsigned short uint16_t;
typedef signed int int32_t;
typedef unsigned int uint32_t;

typedef uint8_t bool_t;

#define NIL_FALSE ((bool_t) 0U)
#define NIL_TRUE  ((bool_t) 1U)

_Static_assert(sizeof(uint8_t) == 1U, "uint8_t must be 1 byte");
_Static_assert(sizeof(uint16_t) == 2U, "uint16_t must be 2 bytes");
_Static_assert(sizeof(uint32_t) == 4U, "uint32_t must be 4 bytes");

#endif /* NIL_TYPES_H_ */
