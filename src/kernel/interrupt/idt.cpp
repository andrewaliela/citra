#include "idt.h"

extern void serial_write(char c);
extern void serial_writestring(const char *str);

static void debug_print_hex(uint32_t value) {
    serial_writestring("0x");
    for (int i = 7; i >= 0; i--) {
        uint8_t nibble = (value >> (i * 4)) & 0xF;
        char hex = (nibble < 10) ? ('0' + nibble) : ('A' + nibble - 10);
        serial_write(hex);
    }
}

namespace Interrupt {

static IDTEntry idt[256];
static IDTPointer idtp;

extern "C" void isr_timer();
extern "C" void isr_keyboard();

void setGate(uint8_t num, uint32_t handler, uint16_t selector, uint8_t flags) {
    serial_writestring("[IDT] Setting gate ");
    debug_print_hex(num);
    serial_writestring(" -> handler at ");
    debug_print_hex(handler);
    serial_writestring("\n");

    idt[num].offset_low = handler & 0xFFFF;
    idt[num].offset_high = (handler >> 16) & 0xFFFF;
    idt[num].selector = selector;
    idt[num].zero = 0;
    idt[num].type_attr = flags;

    uint32_t reconstructed = ((uint32_t) idt[num].offset_high << 16) | idt[num].offset_low;
    serial_writestring("[IDT] Verified: offset_low=");
    debug_print_hex(idt[num].offset_low);
    serial_writestring(", offset_high=");
    debug_print_hex(idt[num].offset_high);
    serial_writestring(", reconstructed=");
    debug_print_hex(reconstructed);
    serial_writestring("\n");
}

void init() {
    serial_writestring("[IDT] Initializing IDT...\n");

    for (int i = 0; i < 256; i++) {
        idt[i].offset_low = 0;
        idt[i].offset_high = 0;
        idt[i].selector = 0;
        idt[i].zero = 0;
        idt[i].type_attr = 0;
    }

    idtp.limit = (sizeof(IDTEntry) * 256) - 1;
    // The IDT base register is 32-bit; the hardware truncates on load.
    // Narrow explicitly so this is correct on a 64-bit host build too.
    idtp.base = (uint32_t) (uintptr_t) &idt;

    serial_writestring("[IDT] IDT base address: ");
    debug_print_hex(idtp.base);
    serial_writestring("\n");
    serial_writestring("[IDT] IDT limit: ");
    debug_print_hex(idtp.limit);
    serial_writestring("\n");

    serial_writestring("[IDT] Installing timer handler at entry 32...\n");
    serial_writestring("[IDT] isr_timer function address: ");
    debug_print_hex((uint32_t) (uintptr_t) isr_timer);
    serial_writestring("\n");

    serial_writestring("[IDT] Installing keyboard handler at entry 33...\n");
    setGate(33, (uint32_t) (uintptr_t) isr_keyboard, 0x10, 0x8E);

    setGate(32, (uint32_t) (uintptr_t) isr_timer, 0x10, 0x8E);

    serial_writestring("[IDT] Loading IDT with LIDT instruction...\n");
    asm volatile("lidt %0" : : "m"(idtp));

    serial_writestring("[IDT] Initialization complete!\n");
}

} // namespace Interrupt