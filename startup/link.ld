OUTPUT_ARCH( "riscv" )
ENTRY(_start)

MEMORY {
  DRAM(rwx): ORIGIN = 0x80000000, LENGTH = 4096M
}

SECTIONS
{
  .text.init : {
    *(.text.init)
  }> DRAM
  .text ALIGN (0x1000) : {
	  *(.text)
  }> DRAM
  .rodata : {
    __global_pointer = .;
    *(.rodata)
    *(.srodata)
  }> DRAM
  .data ALIGN (0x1000) : {
    _sstack = .;
    . += 2048K;
    _estack = .;
	  *(.data)
  }> DRAM
  .bss ALIGN (0x1000) : {
    _bss_start = .;
	  *(.bss)
    *(COMMON)
    . = ALIGN (0x8);
    _bss_end = .;
  }> DRAM
  .xdata ALIGN (0x1000) : {
    *(.xdata)
  }> DRAM
  .scratch : ALIGN(0x1000) {
    _mscratch = .;
    . += (32 * 64);
    _sscratch = .;
    . += (32 * 64);
  }> DRAM
}
