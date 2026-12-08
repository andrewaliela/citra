; isr.asm - Interrupt Service Routine stubs

[BITS 32]
section .text

; External C++ function we'll call
extern timer_handler

; Global symbol for IDT
global isr_timer

; Timer interrupt handler (IRQ 0)
isr_timer:
    ; Disable interrupts (redundant but safe)
    cli
    
    ; Save all registers
    pusha
    
    ; Save segment registers
    push ds
    push es
    push fs
    push gs
    
    ; Load kernel data segment
    mov ax, 0x18        ; Your kernel data segment
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    
    ; Call C++ handler
    call timer_handler
    
    ; Restore segment registers
    pop gs
    pop fs
    pop es
    pop ds
    
    ; Restore general registers
    popa
    
    ; Send EOI (End of Interrupt) to PIC
    mov al, 0x20
    out 0x20, al
    
    ; Re-enable interrupts and return
    sti
    iret