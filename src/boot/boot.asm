; boot.asm - Multiboot entry point for CitraOS
;
; GRUB loads this image with the Multiboot protocol and jumps to _start.
; The entry code disables interrupts, installs a flat 32-bit GDT, sets up the
; stack, and hands control to kernel_main.

; Multiboot header constants
MBOOT_MAGIC         equ 0x1BADB002      ; Multiboot magic number
MBOOT_FLAGS         equ 0x00000003      ; Align modules, provide memory map
MBOOT_CHECKSUM      equ -(MBOOT_MAGIC + MBOOT_FLAGS)

; The header must sit in the first 8 KiB of the kernel image.
section .multiboot
align 4
    dd MBOOT_MAGIC
    dd MBOOT_FLAGS
    dd MBOOT_CHECKSUM

; 16 KiB kernel stack. The CPU grows the stack downwards from stack_top.
section .bss
align 16
stack_bottom:
    resb 16384
stack_top:

section .text
global _start
extern kernel_main
extern gdt_load

_start:
    cli                         ; GRUB leaves interrupts in an unknown state
    mov esp, stack_top

    ; Install the flat GDT and reload CS, DS, ES, FS, GS and SS from it.
    call gdt_load

    ; Pass the Multiboot magic and information pointer to kernel_main.
    push ebx
    push eax
    call kernel_main

    ; kernel_main does not return. If it does, stop the CPU.
    cli
.hang:
    hlt
    jmp .hang
