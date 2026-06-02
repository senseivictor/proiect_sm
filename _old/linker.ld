MEMORY {
  FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 128K
  RAM (rwx)  : ORIGIN = 0x20000000, LENGTH = 128K
}

SECTIONS {
  .isr_vector : { *(.isr_vector) } > FLASH
  .text       : { *(.text) }       > FLASH
  .data       : { _sdata = .; *(.data) ; _edata = .; } > RAM AT > FLASH
  _sidata = LOADADDR(.data);
  .bss        : { _sbss = .; *(.bss) ; _ebss = .; } > RAM
}