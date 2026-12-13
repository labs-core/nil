/*
 * Copyright (C) 2026 Manoel Augusto de Souza Serafim - Core Labs
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */
/* (C) 2026 Manoel Serafim — RP2040 Cortex-M0+ vector table @ 0x10000100 */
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
  .word 0
  .word 0
  .word 0
  .word 0
  .word 0
  .word 0
  .word 0
  .word SVC_Handler
  .word 0
  .word 0
  .word PendSV_Handler
  .word SysTick_Handler
  .word TIMER_IRQ_0_Handler     /* IRQ  0 */
  .word TIMER_IRQ_1_Handler     /* IRQ  1 */
  .word TIMER_IRQ_2_Handler     /* IRQ  2 */
  .word TIMER_IRQ_3_Handler     /* IRQ  3 */
  .word PWM_IRQ_WRAP_Handler    /* IRQ  4 */
  .word USBCTRL_IRQ_Handler     /* IRQ  5 */
  .word XIP_IRQ_Handler         /* IRQ  6 */
  .word PIO0_IRQ_0_Handler      /* IRQ  7 */
  .word PIO0_IRQ_1_Handler      /* IRQ  8 */
  .word PIO1_IRQ_0_Handler      /* IRQ  9 */
  .word PIO1_IRQ_1_Handler      /* IRQ 10 */
  .word DMA_IRQ_0_Handler       /* IRQ 11 */
  .word DMA_IRQ_1_Handler       /* IRQ 12 */
  .word IO_IRQ_BANK0_Handler    /* IRQ 13 */
  .word IO_IRQ_QSPI_Handler     /* IRQ 14 */
  .word SIO_IRQ_PROC0_Handler   /* IRQ 15 */
  .word SIO_IRQ_PROC1_Handler   /* IRQ 16 */
  .word CLOCKS_IRQ_Handler      /* IRQ 17 */
  .word SPI0_IRQ_Handler        /* IRQ 18 */
  .word SPI1_IRQ_Handler        /* IRQ 19 */
  .word UART0_IRQ_Handler       /* IRQ 20 */
  .word UART1_IRQ_Handler       /* IRQ 21 */
  .word ADC_IRQ_FIFO_Handler    /* IRQ 22 */
  .word I2C0_IRQ_Handler        /* IRQ 23 */
  .word I2C1_IRQ_Handler        /* IRQ 24 */
  .word RTC_IRQ_Handler         /* IRQ 25 */
  .word 0
  .word 0
  .word 0
  .word 0
  .word 0
  .word 0
  .size vector_table__, .-vector_table__
