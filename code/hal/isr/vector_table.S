/*******************************************************************************
 * @file       vector_table.S
 * @brief      Vector table definition for the RP2040 microcontroller.
 * @details    This file defines the interrupt vector table for the Raspberry Pi
 *             RP2040 microcontroller. Each exception/interrupt vector references
 *             a handler symbol whose weak fallback alias to `default_` is
 *             provided in `default.S`, allowing application code to override
 *             any handler simply by defining a strong function with the same
 *             name.
 *
 *             The vector table is placed at 0x10000100 immediately after the
 *             256-byte stage-2 bootloader (.boot2), aligned on a 256-byte
 *             boundary as required by the ARM Cortex-M0+ VTOR register.
 *
 * @note       Ensure that the application provides proper implementations for
 *             required exception handlers and interrupt service routines as needed.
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

  .section .isr_vector,"a",%progbits
  .type vector_table__, %object
vector_table__:
  .word _estack
  .word reset_
  .word NMI_Handler
  .word HardFault_Handler
  .word 0                               /* Reserved                                             */
  .word 0                               /* Reserved                                             */
  .word 0                               /* Reserved                                             */
  .word 0                               /* Reserved                                             */
  .word 0                               /* Reserved                                             */
  .word 0                               /* Reserved                                             */
  .word 0                               /* Reserved                                             */
  .word SVC_Handler
  .word 0                               /* Reserved                                             */
  .word 0                               /* Reserved                                             */
  .word PendSV_Handler
  .word SysTick_Handler
  .word TIMER_IRQ_0_Handler             /* IRQ  0: Timer alarm 0 interrupt                      */
  .word TIMER_IRQ_1_Handler             /* IRQ  1: Timer alarm 1 interrupt                      */
  .word TIMER_IRQ_2_Handler             /* IRQ  2: Timer alarm 2 interrupt                      */
  .word TIMER_IRQ_3_Handler             /* IRQ  3: Timer alarm 3 interrupt                      */
  .word PWM_IRQ_WRAP_Handler            /* IRQ  4: PWM wrap interrupt                           */
  .word USBCTRL_IRQ_Handler             /* IRQ  5: USB controller interrupt                     */
  .word XIP_IRQ_Handler                 /* IRQ  6: XIP interface interrupt                      */
  .word PIO0_IRQ_0_Handler              /* IRQ  7: PIO0 interrupt 0                             */
  .word PIO0_IRQ_1_Handler              /* IRQ  8: PIO0 interrupt 1                             */
  .word PIO1_IRQ_0_Handler              /* IRQ  9: PIO1 interrupt 0                             */
  .word PIO1_IRQ_1_Handler              /* IRQ 10: PIO1 interrupt 1                             */
  .word DMA_IRQ_0_Handler               /* IRQ 11: DMA interrupt 0                              */
  .word DMA_IRQ_1_Handler               /* IRQ 12: DMA interrupt 1                              */
  .word IO_IRQ_BANK0_Handler            /* IRQ 13: GPIO Bank 0 interrupt                        */
  .word IO_IRQ_QSPI_Handler             /* IRQ 14: QSPI IO Bank interrupt                       */
  .word SIO_IRQ_PROC0_Handler           /* IRQ 15: SIO Core 0 FIFO interrupt                    */
  .word SIO_IRQ_PROC1_Handler           /* IRQ 16: SIO Core 1 FIFO interrupt                    */
  .word CLOCKS_IRQ_Handler              /* IRQ 17: Clocks interrupt                             */
  .word SPI0_IRQ_Handler                /* IRQ 18: SPI0 global interrupt                        */
  .word SPI1_IRQ_Handler                /* IRQ 19: SPI1 global interrupt                        */
  .word UART0_IRQ_Handler               /* IRQ 20: UART0 global interrupt                       */
  .word UART1_IRQ_Handler               /* IRQ 21: UART1 global interrupt                       */
  .word ADC_IRQ_FIFO_Handler            /* IRQ 22: ADC FIFO interrupt                           */
  .word I2C0_IRQ_Handler                /* IRQ 23: I2C0 global interrupt                        */
  .word I2C1_IRQ_Handler                /* IRQ 24: I2C1 global interrupt                        */
  .word RTC_IRQ_Handler                 /* IRQ 25: Real-Time Clock interrupt                    */
  .word 0                               /* IRQ 26: Reserved (Software IRQ)                      */
  .word 0                               /* IRQ 27: Reserved (Software IRQ)                      */
  .word 0                               /* IRQ 28: Reserved (Software IRQ)                      */
  .word 0                               /* IRQ 29: Reserved (Software IRQ)                      */
  .word 0                               /* IRQ 30: Reserved (Software IRQ)                      */
  .word 0                               /* IRQ 31: Reserved (Software IRQ)                      */
  .size vector_table__, .-vector_table__
