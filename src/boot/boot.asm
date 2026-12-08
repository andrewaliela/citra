; boot.asm - Multiboot boot code for CitraOS
; This is the entry point when GRUB loads your kernel

; Multiboot header constants
MBOOT_MAGIC         equ 0x1BADB002      ; Multiboot magic number
MBOOT_FLAGS         equ 0x00000003      ; Align modules, provide memory map
MBOOT_CHECKSUM      equ -(MBOOT_MAGIC + MBOOT_FLAGS)

; Multiboot header (must be in first 8KB of kernel file)
section .multiboot
align 4
    dd MBOOT_MAGIC
    dd MBOOT_FLAGS
    dd MBOOT_CHECKSUM

; Reserve stack space (16KB)
section .bss
align 16
stack_bottom:
    resb 16384      ; 16 KB stack
stack_top:

; Entry point
section .text
global _start
extern kernel_main  ; C++ function we'll call

_start:
    ; Set up stack pointer
    mov esp, stack_top
    
    ; Push multiboot info (we'll use this later)
    push ebx        ; Multiboot info structure
    push eax        ; Multiboot magic number
    
    ; Call C++ kernel
    call kernel_main
    
    ; If kernel returns, hang
    cli             ; Disable interrupts
.hang:
    hlt             ; Halt CPU
    jmp .hang       ; Loop forever