; gdt.asm - flat 32-bit Global Descriptor Table for CitraOS
;
; The table has three descriptors. There is no TSS and there are no ring-3
; descriptors, because the kernel has no user mode and runs entirely in ring 0.
;
;   index  selector  descriptor
;   -----  --------  --------------------------------------------------------
;   0      0x00      null descriptor, required by the architecture
;   1      0x08      ring-0 code: base 0, limit 0xFFFFF, 4 KiB granularity,
;                     32-bit, readable, present
;   2      0x10      ring-0 data: base 0, limit 0xFFFFF, 4 KiB granularity,
;                     32-bit, writable, present
;
; Each present descriptor covers the full 4 GiB flat address space:
;   limit 0xFFFFF with G=1 expands to 4 GiB in 4 KiB pages.
;   base 0 keeps the flat model, so an offset is the physical address.
; The access bytes are 0x9A (code) and 0x92 (data); the flags nibble is 0xC
; (G=1, D/B=1, L=0, AVL=0).

[BITS 32]

%define KERNEL_CODE_SELECTOR 0x08
%define KERNEL_DATA_SELECTOR 0x10

section .data
align 8
global gdt_start
gdt_start:
    dq 0x0000000000000000       ; 0x00 null
    dq 0x00CF9A000000FFFF       ; 0x08 ring-0 code
    dq 0x00CF92000000FFFF       ; 0x10 ring-0 data
gdt_end:

gdt_pointer:
    dw gdt_end - gdt_start - 1  ; limit: size in bytes minus one
    dd gdt_start                ; linear base address

section .text
global gdt_load
; void gdt_load(void);
; Loads the table, reloads every data segment from selector 0x10 and reloads
; CS with a far return through selector 0x08.
gdt_load:
    lgdt [gdt_pointer]

    mov ax, KERNEL_DATA_SELECTOR
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    push dword KERNEL_CODE_SELECTOR
    push dword .reload_cs
    retf

.reload_cs:
    ret
