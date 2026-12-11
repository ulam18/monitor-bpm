ENTRY(reset_handler)

MEMORY
{
  FLASH(rx): ORIGIN = 0x08000000, LENGTH = 512K
  SRAM(rwx): ORIGIN = 0x20000000, LENGTH = 128K
}

SECTIONS
{
  .text :
  {
    KEEP(*(.isr_vectors))
    /* Com curinga: o GCC pode gerar .text.* e .rodata.* (strings, tabelas const, fonte do OLED).
       Sem ele essas secoes ficariam fora do binario. */
    *(.text*)
    *(.rodata*)
    . = ALIGN(4);

    _la_data = .;
  }> FLASH

  .data :
  {
    _sdata = .;

    *(.data*)
    . = ALIGN(4);

    _edata = .;
  }> SRAM AT> FLASH

  .bss :
  {
    _sbss = .;

    *(.bss*)
    *(COMMON)          /* globais nao inicializadas, se o compilador as colocar em COMMON */
    . = ALIGN(4);

    _ebss = .;
  }>SRAM
}