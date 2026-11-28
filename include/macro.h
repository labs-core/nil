/**
 * @file      macro.h
 * @brief     Compiler attribute and critical-section abstraction macros.
 * @details   Defines portable compiler attribute macros (inlining, noinline,
 *            SRAM placement, noreturn) and ARMv6-M PRIMASK-preserving
 *            critical-section helpers across toolchains.
 *
 * @copyright (C) 2026, Manoel Augusto de Souza Serafim
 *            All rights reserved.
 *
 * @author    Manoel Serafim
 * @email     manoel.serafim@proton.me
 * @github    https://github.com/manoel-serafim
 */
#ifndef NIL_MACRO_H_
#define NIL_MACRO_H_

/**
 * @brief   Force the compiler to inline the decorated function.
 */
#define NIL_ATTR_INLINE     inline __attribute__((always_inline))

/**
 * @brief   Prevent the compiler from inlining the decorated function.
 * @details Bounds .text growth and preserves predictable XIP instruction cache
 *          footprint across repeated call sites on Cortex-M0+.
 */
#define NIL_ATTR_NOINLINE   __attribute__((noinline))

/**
 * @brief   Place the decorated function in SRAM (.ramfunc) instead of XIP flash.
 * @details Required for routines that temporarily tri-state QSPI flash signals
 *          (e.g., sampling the onboard BOOTSEL button on QSPI_SS_N).
 */
#define NIL_ATTR_RAMFUNC    __attribute__((section(".ramfunc")))

/**
 * @brief   Indicate to the compiler that the decorated function never returns.
 */
#define NIL_ATTR_NORETURN   _Noreturn

/**
 * @brief   Save the current Cortex-M0+ PRIMASK state and mask IRQs.
 * @param   state_var Local uint32_t variable receiving the previous PRIMASK value.
 */
#define NIL_IRQ_SAVE(state_var) do { \
            __asm__ volatile ("mrs %0, primask\n\tcpsid i" : "=r" (state_var) :: "memory"); \
} while (0)

/**
 * @brief   Restore a previously saved Cortex-M0+ PRIMASK state.
 * @param   state_var Local uint32_t variable populated by NIL_IRQ_SAVE().
 */
#define NIL_IRQ_RESTORE(state_var) do { \
            __asm__ volatile ("msr primask, %0" : : "r" (state_var) : "memory"); \
} while (0)

#endif /* NIL_MACRO_H_ */
