ENTRY(kmain)
SECTIONS {
  . = 0x10000;
  .text : { *(.entry) *(.text*) *(.rodata*) *(.data*) }
  _end_load = .;
  . = 0x100000;
  .bss : { bss_start = .; *(.bss*) *(COMMON) . = ALIGN(16); bss_end = .; }
  /DISCARD/ : { *(.note*) *(.comment*) *(.eh_frame*) }
}
