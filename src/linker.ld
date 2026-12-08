/* linker.ld - Linker script for CitraOS kernel */

ENTRY(_start)

SECTIONS
{
    /* Kernel starts at 1MB physical address */
    . = 1M;
    
    /* Multiboot header must be first */
    .multiboot ALIGN(4K) : {
        *(.multiboot)
    }
    
    /* Code section */
    .text ALIGN(4K) : {
        *(.text)
    }
    
    /* Read-only data */
    .rodata ALIGN(4K) : {
        *(.rodata)
    }
    
    /* Initialized data */
    .data ALIGN(4K) : {
        *(.data)
    }
    
    /* Uninitialized data (BSS) */
    .bss ALIGN(4K) : {
        *(COMMON)
        *(.bss)
    }
}