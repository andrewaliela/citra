; isr_exceptions.asm - stubs for CPU exception vectors 0-31
;
; Each stub pushes a vector number and a 32-bit error code (zero for vectors
; that do not push one) and jumps to a common frame builder. The common code
; saves the general and segment registers, passes a pointer to the frame to
; isr_exception_dispatch, and would restore the frame if the handler returned.
; CitraOS treats every CPU exception as fatal, so the handler halts.

[BITS 32]
section .text

extern isr_exception_dispatch

%macro ISR_NOERR 1
global isr%1
isr%1:
    cli
    push dword 0
    push dword %1
    jmp isr_common
%endmacro

%macro ISR_ERR 1
global isr%1
isr%1:
    cli
    push dword %1
    jmp isr_common
%endmacro

; Vectors without a hardware error code.
ISR_NOERR 0    ; divide error
ISR_NOERR 1    ; debug
ISR_NOERR 2    ; non-maskable interrupt
ISR_NOERR 3    ; breakpoint
ISR_NOERR 4    ; overflow
ISR_NOERR 5    ; bound range exceeded
ISR_NOERR 6    ; invalid opcode
ISR_NOERR 7    ; device not available
ISR_ERR   8    ; double fault
ISR_NOERR 9    ; coprocessor segment overrun (reserved on modern CPUs)
ISR_ERR   10   ; invalid TSS
ISR_ERR   11   ; segment not present
ISR_ERR   12   ; stack-segment fault
ISR_ERR   13   ; general protection fault
ISR_ERR   14   ; page fault
ISR_NOERR 15   ; reserved
ISR_NOERR 16   ; x87 floating-point exception
ISR_ERR   17   ; alignment check
ISR_NOERR 18   ; machine check
ISR_NOERR 19   ; SIMD floating-point exception
ISR_NOERR 20   ; virtualization exception
ISR_ERR   21   ; control protection exception
ISR_NOERR 22   ; reserved
ISR_NOERR 23   ; reserved
ISR_NOERR 24   ; reserved
ISR_NOERR 25   ; reserved
ISR_NOERR 26   ; reserved
ISR_NOERR 27   ; reserved
ISR_NOERR 28   ; reserved
ISR_ERR   29   ; VMM communication exception
ISR_ERR   30   ; security exception
ISR_NOERR 31   ; reserved

isr_common:
    pusha
    push ds
    push es
    push fs
    push gs

    mov eax, esp
    push eax
    call isr_exception_dispatch
    add esp, 4

    ; Unreachable: the dispatcher halts. The restore path is kept so a future
    ; recoverable exception can return through this frame without changing the
    ; stub layout.
    pop gs
    pop fs
    pop es
    pop ds
    popa
    add esp, 8
    iret

section .rodata
align 4
global isr_stub_table
isr_stub_table:
%assign vector 0
%rep 32
    dd isr%+vector
%assign vector vector+1
%endrep
