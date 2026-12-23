/*
******************************************************************************
**  File        : STM32H743XIHx_FLASH.ld
**  Abstract    : Linker script for STM32H743XIHx (2MB Flash, 1MB RAM total)
**                  FLASH   0x08000000   2048K
**                  DTCM    0x20000000    128K
**                  RAM_D1  0x24000000    512K  (AXI SRAM, main .data/.bss/stack)
**                  RAM_D2  0x30000000    288K  (SRAM1 128K + SRAM2 128K + SRAM3 32K)
**                  RAM_D3  0x38000000     64K  (SRAM4)
**
**  Note        : 对应 Keil 工程的 stm32-v7.sct：
**                  - RW/ZI 放到 AXI SRAM (RAM_D1)，与 Keil 的 RW_IRAM2 一致
**                  - .RAM3 (以太网 DMA 描述符) 固定放在 SRAM3 0x30040000 (32K, 不可缓存)
******************************************************************************
*/

/* Entry Point */
ENTRY(Reset_Handler)

/* Highest address of the user mode stack (end of AXI SRAM) */
_estack = ORIGIN(RAM_D1) + LENGTH(RAM_D1);

_Min_Heap_Size  = 0x400;    /* required amount of heap  */
_Min_Stack_Size = 0x1000;   /* required amount of stack */

/* Specify the memory areas */
MEMORY
{
  FLASH   (rx)  : ORIGIN = 0x08000000, LENGTH = 2048K
  DTCM    (xrw) : ORIGIN = 0x20000000, LENGTH = 128K
  RAM_D1  (xrw) : ORIGIN = 0x24000000, LENGTH = 512K
  RAM_D2  (xrw) : ORIGIN = 0x30000000, LENGTH = 256K   /* SRAM1 + SRAM2 */
  ETH_RAM (xrw) : ORIGIN = 0x30040000, LENGTH = 32K    /* SRAM3, 以太网 DMA 描述符 */
  RAM_D3  (xrw) : ORIGIN = 0x38000000, LENGTH = 64K
}

/* Define output sections */
SECTIONS
{
  /* The startup code goes first into FLASH */
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector)) /* Startup code / vector table */
    . = ALIGN(4);
  } >FLASH

  /* The program code and other data goes into FLASH */
  .text :
  {
    . = ALIGN(4);
    *(.text)           /* .text sections (code) */
    *(.text*)          /* .text* sections (code) */
    *(.glue_7)         /* glue arm to thumb code */
    *(.glue_7t)        /* glue thumb to arm code */
    *(.eh_frame)

    KEEP (*(.init))
    KEEP (*(.fini))

    . = ALIGN(4);
    _etext = .;        /* define a global symbols at end of code */
  } >FLASH

  /* Constant data goes into FLASH */
  .rodata :
  {
    . = ALIGN(4);
    *(.rodata)         /* .rodata sections (constants, strings, etc.) */
    *(.rodata*)        /* .rodata* sections (constants, strings, etc.) */
    . = ALIGN(4);
  } >FLASH

  .ARM.extab (READONLY) :
  {
    . = ALIGN(4);
    *(.ARM.extab* .gnu.linkonce.armextab.*)
    . = ALIGN(4);
  } >FLASH

  .ARM (READONLY) :
  {
    . = ALIGN(4);
    __exidx_start = .;
    *(.ARM.exidx*)
    __exidx_end = .;
    . = ALIGN(4);
  } >FLASH

  .preinit_array (READONLY) :
  {
    PROVIDE_HIDDEN (__preinit_array_start = .);
    KEEP (*(.preinit_array*))
    PROVIDE_HIDDEN (__preinit_array_end = .);
  } >FLASH

  .init_array (READONLY) :
  {
    PROVIDE_HIDDEN (__init_array_start = .);
    KEEP (*(SORT(.init_array.*)))
    KEEP (*(.init_array*))
    PROVIDE_HIDDEN (__init_array_end = .);
  } >FLASH

  .fini_array (READONLY) :
  {
    PROVIDE_HIDDEN (__fini_array_start = .);
    KEEP (*(SORT(.fini_array.*)))
    KEEP (*(.fini_array*))
    PROVIDE_HIDDEN (__fini_array_end = .);
  } >FLASH

  /* Used by the startup to initialize data */
  _sidata = LOADADDR(.data);

  /* Initialized data sections goes into RAM_D1 (AXI SRAM) */
  .data :
  {
    . = ALIGN(4);
    _sdata = .;        /* create a global symbol at data start */
    *(.data)           /* .data sections */
    *(.data*)          /* .data* sections */
    . = ALIGN(4);
    _edata = .;        /* define a global symbol at data end */
  } >RAM_D1 AT> FLASH

  /* Uninitialized data section (BSS) */
  .bss (NOLOAD) :
  {
    . = ALIGN(4);
    _sbss = .;         /* define a global symbol at bss start */
    __bss_start__ = _sbss;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;         /* define a global symbol at bss end */
    __bss_end__ = _ebss;
    /* ThreadX 用该符号定位首个空闲内存 */
    __RAM_segment_used_end__ = _ebss;
  } >RAM_D1

  /* 以太网 DMA 描述符：固定放到 SRAM3 0x30040000，供 MPU 配置为不可缓存 */
  .RAM3 (NOLOAD) :
  {
    . = ALIGN(32);
    *(.RAM3)
    *(.RAM3*)
    . = ALIGN(32);
  } >ETH_RAM

  /* 供需要按名放置的缓冲使用（与 CubeMX 链接脚本一致） */
  .RAM_D2 (NOLOAD) :
  {
    . = ALIGN(4);
    *(.RAM_D2)
    *(.RAM_D2*)
    . = ALIGN(4);
  } >RAM_D2

  .RAM_D3 (NOLOAD) :
  {
    . = ALIGN(4);
    *(.RAM_D3)
    *(.RAM_D3*)
    . = ALIGN(4);
  } >RAM_D3

  /* User_heap_stack section, used to check that there is enough RAM left */
  ._user_heap_stack :
  {
    . = ALIGN(8);
    PROVIDE ( end = . );
    PROVIDE ( _end = . );
    . = . + _Min_Heap_Size;
    . = . + _Min_Stack_Size;
    . = ALIGN(8);
  } >RAM_D1

  .ARM.attributes 0 : { *(.ARM.attributes) }
}
