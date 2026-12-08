[BITS 32]
section .text

extern keyboard_irq_handler
global isr_keyboard

isr_keyboard:
    cli
    pusha

    push ds
    push es
    push fs
    push gs

    mov ax, 0x18
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    call keyboard_irq_handler

    pop gs
    pop fs
    pop es
    pop ds

    popa

    mov al, 0x20
    out 0x20, al

    sti
    iret
