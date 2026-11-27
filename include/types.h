/**
 * @file      types.h
 * @brief     Common type definitions for the entire project.
 * @details   This header defines fundamental data types, structures, and aliases
 *            to promote consistency and portability across the codebase. It serves
 *            as a central location for type declarations used by multiple modules.
 *
 * @copyright  (C) 2026, Manoel Augusto de Souza Serafim
 *             All rights reserved.
 *
 * @author     Manoel Serafim
 * @email      manoel.serafim@proton.me
 * @github     https://github.com/manoel-serafim
 */
#ifndef NIL_TYPES_H_
#define NIL_TYPES_H_

#define __I  volatile const /*!< Defines 'read only' permissions                 */
#define __O  volatile       /*!< Defines 'write only' permissions                */
#define __IO volatile       /*!< Defines 'read / write' permissions              */

typedef signed char        int8_t;
typedef unsigned char      uint8_t;
typedef signed short       int16_t;
typedef unsigned short     uint16_t;
typedef signed int         int32_t;
typedef unsigned int       uint32_t;

typedef uint8_t            bool_t;

#define NIL_FALSE          ((bool_t)0U)
#define NIL_TRUE           ((bool_t)1U)

#endif // NIL_TYPES_H_
