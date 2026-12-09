#include "idt.h"

#include "../gdt/gdt.h"

extern void serial_writestring(const char *str);

extern "C" {
void isr_timer();
void isr_keyboard();
extern uint32_t isr_stub_table[]; // 32 entries, defined in isr_exceptions.asm
}

namespace Interrupt {

static IDTEntry idt[256];
static IDTPointer idtp;

// Type attribute 0x8E: present, DPL 0, 32-bit interrupt gate.
static const uint8_t INTERRUPT_GATE = 0x8E;

void setGate(uint8_t num, uint32_t handler, uint16_t selector, uint8_t flags) {
    idt[num].offset_low = handler & 0xFFFF;
    idt[num].offset_high = (handler >> 16) & 0xFFFF;
    idt[num].selector = selector;
    idt[num].zero = 0;
    idt[num].type_attr = flags;
}

void init() {
    // Entries 0-31 (CPU exceptions), 32 (PIT) and 33 (keyboard) are populated.
    // Entries 34-255 stay zero and are not present. The kernel does not claim
    // a complete interrupt table.
    for (int i = 0; i < 256; i++) {
        idt[i].offset_low = 0;
        idt[i].offset_high = 0;
        idt[i].selector = 0;
        idt[i].zero = 0;
        idt[i].type_attr = 0;
    }

    idtp.limit = (sizeof(IDTEntry) * 256) - 1;
    // The IDT base register is 32-bit; narrow explicitly so this is correct
    // on a 64-bit host build too.
    idtp.base = (uint32_t) (uintptr_t) &idt;

    for (uint8_t vector = 0; vector < 32; vector++) {
        setGate(vector, isr_stub_table[vector], GDT::KERNEL_CODE_SELECTOR, INTERRUPT_GATE);
    }
    setGate(32, (uint32_t) (uintptr_t) isr_timer, GDT::KERNEL_CODE_SELECTOR, INTERRUPT_GATE);
    setGate(33, (uint32_t) (uintptr_t) isr_keyboard, GDT::KERNEL_CODE_SELECTOR, INTERRUPT_GATE);

    asm volatile("lidt %0" : : "m"(idtp));

    serial_writestring("[CitraOS] IDT: 34 gates installed (0-31 exceptions, 32 timer, 33 keyboard)\n");
}

} // namespace Interrupt
