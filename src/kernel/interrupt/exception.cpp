#include "exception.h"

#include <stddef.h>
#include <stdint.h>

// Serial helpers live in kernel.cpp. They are declared here rather than in a
// header because only boot and panic paths use them.
void serial_write(char c);
void serial_writestring(const char *str);

namespace {

constexpr size_t VGA_WIDTH = 80;
constexpr size_t VGA_HEIGHT = 25;
uint16_t *const VGA_MEMORY = (uint16_t *) 0xB8000;
constexpr uint8_t PANIC_COLOR = 0x4F; // white on red

const char *const exception_names[32] = {
    "divide error",
    "debug exception",
    "non-maskable interrupt",
    "breakpoint",
    "overflow",
    "bound range exceeded",
    "invalid opcode",
    "device not available",
    "double fault",
    "coprocessor segment overrun",
    "invalid TSS",
    "segment not present",
    "stack-segment fault",
    "general protection fault",
    "page fault",
    "reserved (15)",
    "x87 floating-point exception",
    "alignment check",
    "machine check",
    "SIMD floating-point exception",
    "virtualization exception",
    "control protection exception",
    "reserved (22)",
    "reserved (23)",
    "reserved (24)",
    "reserved (25)",
    "reserved (26)",
    "reserved (27)",
    "reserved (28)",
    "VMM communication exception",
    "security exception",
    "reserved (31)",
};

uint16_t vga_entry(char c) {
    return (uint16_t) (uint8_t) c | (uint16_t) PANIC_COLOR << 8;
}

void vga_fill() {
    for (size_t i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        VGA_MEMORY[i] = vga_entry(' ');
    }
}

void vga_text(size_t row, size_t col, const char *text) {
    if (row >= VGA_HEIGHT) {
        return;
    }
    size_t index = row * VGA_WIDTH + col;
    while (*text && col < VGA_WIDTH) {
        VGA_MEMORY[index++] = vga_entry(*text++);
        col++;
    }
}

void vga_hex_line(size_t row, size_t col, const char *label, uint32_t value) {
    vga_text(row, col, label);
    size_t used = 0;
    while (label[used]) {
        used++;
    }
    size_t index = row * VGA_WIDTH + col + used;
    static const char digits[] = "0123456789ABCDEF";
    VGA_MEMORY[index++] = vga_entry('0');
    VGA_MEMORY[index++] = vga_entry('x');
    for (int shift = 28; shift >= 0; shift -= 4) {
        VGA_MEMORY[index++] = vga_entry(digits[(value >> shift) & 0xF]);
    }
}

void serial_hex(uint32_t value) {
    static const char digits[] = "0123456789ABCDEF";
    serial_writestring("0x");
    for (int shift = 28; shift >= 0; shift -= 4) {
        serial_write(digits[(value >> shift) & 0xF]);
    }
}

} // namespace

extern "C" void isr_exception_dispatch(Interrupt::ExceptionFrame *frame) {
    asm volatile("cli");

    const uint32_t vector = frame->vector;
    const char *name = (vector < 32) ? exception_names[vector] : "unknown";

    uint32_t cr2 = 0;
    if (vector == 14) {
        asm volatile("mov %%cr2, %0" : "=r"(cr2));
    }

    vga_fill();
    vga_text(1, 2, "CITRAOS KERNEL PANIC");
    vga_text(2, 2, "A CPU exception reached the kernel. The system is halted.");
    vga_hex_line(4, 2, "vector   ", vector);
    vga_text(5, 2, "name     ");
    vga_text(5, 11, name);
    vga_hex_line(6, 2, "error    ", frame->error);
    vga_hex_line(7, 2, "eip      ", frame->eip);
    vga_hex_line(8, 2, "cs       ", frame->cs);
    vga_hex_line(9, 2, "eflags   ", frame->eflags);
    if (vector == 14) {
        vga_hex_line(10, 2, "cr2      ", cr2);
    }
    vga_text(12, 2, "No recovery path exists. Reboot the machine.");

    serial_writestring("\n[PANIC] vector=");
    serial_hex(vector);
    serial_writestring(" name=");
    serial_writestring(name);
    serial_writestring(" error=");
    serial_hex(frame->error);
    serial_writestring(" eip=");
    serial_hex(frame->eip);
    serial_writestring(" cs=");
    serial_hex(frame->cs);
    serial_writestring(" eflags=");
    serial_hex(frame->eflags);
    if (vector == 14) {
        serial_writestring(" cr2=");
        serial_hex(cr2);
    }
    serial_writestring("\n");

    for (;;) {
        asm volatile("cli; hlt");
    }
}
