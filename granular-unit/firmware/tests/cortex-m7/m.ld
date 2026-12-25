MEMORY
{
 F (rx) : ORIGIN = 0x00000000, LENGTH = 4M
 R (rwx) : ORIGIN = 0x20000000, LENGTH = 4M
 P (rwx) : ORIGIN = 0x21000000, LENGTH = 16M
}
ENTRY(rst)
_st = 0x20400000;
SECTIONS
{
 .text : { KEEP(*(.vec)) *(.text*) *(.rodata*) KEEP(*(.init_array*)) . = ALIGN(8); } > F
 .ARM.exidx : { *(.ARM.exidx*) . = ALIGN(8); } > F
 .data : { _sd = .; *(.data*) . = ALIGN(8); _ed = .; } > R AT > F
 _ld = LOADADDR(.data);
 .bss : { _sb = .; *(.bss*) *(COMMON) . = ALIGN(8); _eb = .; end = .; } > R
 .big (NOLOAD) : { *(.big*) } > P
}
