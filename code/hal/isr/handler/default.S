/*******************************************************************************
 * @file       default.S
 * @brief      Default interrupt handler implementation for ARM Cortex-M processors.
 * @details    This file defines the default interrupt handler that gets invoked
 *             when an unexpected interrupt occurs. The handler enters an infinite
 *             loop, preserving the system state for debugging purposes.
 *
 *             Weak `.thumb_set` aliases for all Cortex-M0+ core exceptions and
 *             RP2040 external IRQs are co-located here with `default_` so the
 *             LLVM integrated assembler emits proper weak symbols that strong
 *             application handlers can override cleanly at link time.
 *
 * @note       This implementation ensures that unhandled interrupts do not result
 *             in undefined behavior. Applications should define handlers for all
 *             required interrupts to avoid relying on this default implementation.
 *
 * @copyright  (C) 2026, Manoel Augusto de Souza Serafim
 *             All rights reserved.
 *
 * @author     Manoel Serafim
 * @email      manoel.serafim@proton.me
 * @github     https://github.com/manoel-serafim
 ******************************************************************************/
.syntax unified
.cpu cortex-m0plus
.thumb

.global default_
/**
 * @brief  This is the code that gets called when the processor receives an
 *         unexpected interrupt. This simply enters an infinite loop, preserving
 *         the system state for examination by a debugger.
 *
 * @param  None
 * @return None
 */
  .section .text.default_,"ax",%progbits
  .type default_, %function
default_:
loop__default_:
  b loop__default_
  .size default_, .-default_


  .weak NMI_Handler
  .thumb_set NMI_Handler,default_

  .weak HardFault_Handler
  .thumb_set HardFault_Handler,default_

  .weak SVC_Handler
  .thumb_set SVC_Handler,default_

  .weak PendSV_Handler
  .thumb_set PendSV_Handler,default_

  .weak SysTick_Handler
  .thumb_set SysTick_Handler,default_

  .weak TIMER_IRQ_0_Handler
  .thumb_set TIMER_IRQ_0_Handler,default_

  .weak TIMER_IRQ_1_Handler
  .thumb_set TIMER_IRQ_1_Handler,default_

  .weak TIMER_IRQ_2_Handler
  .thumb_set TIMER_IRQ_2_Handler,default_

  .weak TIMER_IRQ_3_Handler
  .thumb_set TIMER_IRQ_3_Handler,default_

  .weak PWM_IRQ_WRAP_Handler
  .thumb_set PWM_IRQ_WRAP_Handler,default_

  .weak USBCTRL_IRQ_Handler
  .thumb_set USBCTRL_IRQ_Handler,default_

  .weak XIP_IRQ_Handler
  .thumb_set XIP_IRQ_Handler,default_

  .weak PIO0_IRQ_0_Handler
  .thumb_set PIO0_IRQ_0_Handler,default_

  .weak PIO0_IRQ_1_Handler
  .thumb_set PIO0_IRQ_1_Handler,default_

  .weak PIO1_IRQ_0_Handler
  .thumb_set PIO1_IRQ_0_Handler,default_

  .weak PIO1_IRQ_1_Handler
  .thumb_set PIO1_IRQ_1_Handler,default_

  .weak DMA_IRQ_0_Handler
  .thumb_set DMA_IRQ_0_Handler,default_

  .weak DMA_IRQ_1_Handler
  .thumb_set DMA_IRQ_1_Handler,default_

  .weak IO_IRQ_BANK0_Handler
  .thumb_set IO_IRQ_BANK0_Handler,default_

  .weak IO_IRQ_QSPI_Handler
  .thumb_set IO_IRQ_QSPI_Handler,default_

  .weak SIO_IRQ_PROC0_Handler
  .thumb_set SIO_IRQ_PROC0_Handler,default_

  .weak SIO_IRQ_PROC1_Handler
  .thumb_set SIO_IRQ_PROC1_Handler,default_

  .weak CLOCKS_IRQ_Handler
  .thumb_set CLOCKS_IRQ_Handler,default_

  .weak SPI0_IRQ_Handler
  .thumb_set SPI0_IRQ_Handler,default_

  .weak SPI1_IRQ_Handler
  .thumb_set SPI1_IRQ_Handler,default_

  .weak UART0_IRQ_Handler
  .thumb_set UART0_IRQ_Handler,default_

  .weak UART1_IRQ_Handler
  .thumb_set UART1_IRQ_Handler,default_

  .weak ADC_IRQ_FIFO_Handler
  .thumb_set ADC_IRQ_FIFO_Handler,default_

  .weak I2C0_IRQ_Handler
  .thumb_set I2C0_IRQ_Handler,default_

  .weak I2C1_IRQ_Handler
  .thumb_set I2C1_IRQ_Handler,default_

  .weak RTC_IRQ_Handler
  .thumb_set RTC_IRQ_Handler,default_
