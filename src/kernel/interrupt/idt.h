#pragma once

#include <stdint.h>

namespace Interrupt {

struct IDTEntry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t zero;
    uint8_t type_attr;
    uint16_t offset_high;
} __attribute__((packed));

struct IDTPointer {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

// Populates gates 0-31 (CPU exceptions), 32 (PIT) and 33 (keyboard).
// Entries 34-255 remain zero and not present.
void init();

void setGate(uint8_t num, uint32_t handler, uint16_t selector, uint8_t flags);

} // namespace Interrupt
