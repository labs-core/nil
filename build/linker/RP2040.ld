/*
 * Copyright (C) 2026 Manoel Augusto de Souza Serafim - Core Labs
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

ENTRY(reset_)


MEMORY
{
   FLASH_BOOT(RX) : ORIGIN = 0x10000000, LENGTH = 2048K
   SRAM(XRW) : ORIGIN = 0x20000000, LENGTH = 264K
}
_estack = ORIGIN(SRAM) + LENGTH(SRAM);

SECTIONS
{
   .boot2 :
   {
      KEEP(*(.boot2))
   } > FLASH_BOOT

   .isr_vector :
   {
      . = ALIGN(256);
      KEEP(*(.isr_vector))
      . = ALIGN(4);
   } > FLASH_BOOT

   .text :
   {
      . = ALIGN(4);
      *(.text)
      *(.text*)
      *(.rodata)
      *(.rodata*)
      . = ALIGN(4);
   } > FLASH_BOOT

   _sidata = LOADADDR(.data);
   .data :
   {
      . = ALIGN(4);
      _sdata = .;
      *(.ramfunc)
      *(.ramfunc*)
      *(.data)
      *(.data*)
      . = ALIGN(4);
      _edata = .;
   } > SRAM AT> FLASH_BOOT

   .bss :
   {
      . = ALIGN(4);
      _sbss = .;
      __bss_start__ = _sbss;
      *(.bss)
      *(.bss*)
      *(COMMON)
      . = ALIGN(4);
      _ebss = .;
      __bss_end__ = _ebss;
   } > SRAM

   _stack_size = 8K;
   _stack_bottom = _estack - _stack_size;

   .dump_stage (NOLOAD) :
   {
      . = ALIGN(4);
      __dump_stage_start = .;
      __dump_stage_size = ((_stack_bottom - __dump_stage_start) & ~4095);
      . = __dump_stage_start + __dump_stage_size;
      __dump_stage_end = .;
   } > SRAM

   /DISCARD/ :
   {
      *(.ARM.exidx*)
      *(.ARM.extab*)
   }
}

ASSERT(SIZEOF(.boot2) == 256, "LINKING ERROR: .boot2 section must be exactly 256 bytes (252 bytes code + 4 bytes CRC-32).")
ASSERT(ADDR(.isr_vector) == 0x10000100, "LINKING ERROR: .isr_vector must be placed at 0x10000100 immediately following .boot2.")
ASSERT(_edata > _sdata, "LINKING ERROR: .data section is empty or misconfigured — no global initialized variables found or section incorrectly defined.")
ASSERT(_ebss > _sbss, "LINKING ERROR: .bss section is empty or misconfigured — no zero-initialized global variables found or section incorrectly defined.")
ASSERT((_sidata + (_edata - _sdata)) <= 0x10008000, "LINKING ERROR: firmware image overlaps reserved config flash sector at 0x10008000.")
ASSERT(__dump_stage_size >= 4096, "LINKING ERROR: insufficient SRAM for dump offload buffer (need >= 4096 bytes).")
ASSERT(__dump_stage_end <= _stack_bottom, "LINKING ERROR: .dump_stage overlaps reserved stack region.")
ASSERT((0x10009000 + __dump_stage_size) <= (ORIGIN(FLASH_BOOT) + LENGTH(FLASH_BOOT)), "LINKING ERROR: dump region exceeds 2 MB external flash.")
