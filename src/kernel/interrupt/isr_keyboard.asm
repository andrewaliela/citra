; isr_keyboard.asm - keyboard interrupt stub (IRQ 1, IDT vector 33)
;
; Segment registers are flat and never changed after the boot path loads the
; GDT, so this stub saves and restores them without a selector constant.

[BITS 32]
section .text

extern keyboard_irq_handler
global isr_keyboard

isr_keyboard:
    pusha

    push ds
    push es
    push fs
    push gs

    call keyboard_irq_handler

    pop gs
    pop fs
    pop es
    pop ds

    popa

    ; End of interrupt to the master PIC (IRQ 1)
    mov al, 0x20
    out 0x20, al

    iret
