; isr.asm - timer interrupt stub (IRQ 0, IDT vector 32)
;
; The boot path installs flat ring-0 selectors and nothing changes DS, ES, FS
; or GS afterwards, so this stub saves and restores them without reloading a
; selector constant. The CPU already cleared IF when it entered the interrupt
; gate; iret restores the saved EFLAGS, so no explicit sti is needed.

[BITS 32]
section .text

extern timer_handler
global isr_timer

isr_timer:
    pusha

    push ds
    push es
    push fs
    push gs

    call timer_handler

    pop gs
    pop fs
    pop es
    pop ds

    popa

    ; End of interrupt to the master PIC (IRQ 0)
    mov al, 0x20
    out 0x20, al

    iret
