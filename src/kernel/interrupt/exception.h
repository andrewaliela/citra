#pragma once

#include <stdint.h>

namespace Interrupt {

// Exact layout of the stack frame built by isr_common in isr_exceptions.asm:
// pusha followed by DS, ES, FS and GS. The CPU has already pushed EIP, CS,
// EFLAGS and, on some vectors, an error code.
struct ExceptionFrame {
    uint32_t gs;
    uint32_t fs;
    uint32_t es;
    uint32_t ds;
    uint32_t edi;
    uint32_t esi;
    uint32_t ebp;
    uint32_t esp_dummy;
    uint32_t ebx;
    uint32_t edx;
    uint32_t ecx;
    uint32_t eax;
    uint32_t vector;
    uint32_t error;
    uint32_t eip;
    uint32_t cs;
    uint32_t eflags;
};

} // namespace Interrupt

// Implemented in exception.cpp with C linkage so the assembly stub can call it.
extern "C" void isr_exception_dispatch(Interrupt::ExceptionFrame *frame);
