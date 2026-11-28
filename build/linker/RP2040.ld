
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
