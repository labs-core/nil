/**
 * @file      hook.h
 * @brief     Application entry hook and system tick ISR declarations.
 * @details   Declares the `hook()` entry point invoked by `reset_` after
 *            bare-metal clock and memory bringup completes, along with the
 *            `SysTick_Handler()` override for the Cortex-M0+ vector table.
 *
 * @copyright  (C) 2026, Manoel Augusto de Souza Serafim
 *             All rights reserved.
 *
 * @author     Manoel Serafim
 * @email      manoel.serafim@proton.me
 * @github     https://github.com/manoel-serafim
 */
#ifndef NIL_HOOK_H_
#define NIL_HOOK_H_

void SysTick_Handler(void);
void hook(void);

#endif // NIL_HOOK_H_
