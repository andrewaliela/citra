#include "irq.h"

#include <stdint.h>

namespace Interrupt {

static uint32_t tick_count = 0;

static inline void outb(uint16_t port, uint8_t value) {
    asm volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    asm volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static inline void io_wait() {
    outb(0x80, 0);
}

void remapPIC() {
    uint8_t master_mask = inb(0x21);
    uint8_t slave_mask = inb(0xA1);

    // ICW1: start initialization, expect ICW4.
    outb(0x20, 0x11);
    io_wait();
    outb(0xA0, 0x11);
    io_wait();

    // ICW2: vector offsets. Master IRQ0-7 -> 0x20-0x27, slave -> 0x28-0x2F.
    outb(0x21, 0x20);
    io_wait();
    outb(0xA1, 0x28);
    io_wait();

    // ICW3: master has a slave on IRQ2; slave is cascaded from IRQ2.
    outb(0x21, 0x04);
    io_wait();
    outb(0xA1, 0x02);
    io_wait();

    // ICW4: 8086/88 mode.
    outb(0x21, 0x01);
    io_wait();
    outb(0xA1, 0x01);
    io_wait();

    // Enable the timer (IRQ0) and keyboard (IRQ1); keep every other line as
    // the firmware left it.
    master_mask = (uint8_t) (master_mask & ~((1 << 0) | (1 << 1)));
    outb(0x21, master_mask);
    outb(0xA1, slave_mask);
}

void initTimer() {
    // PIT input clock is 1.193182 MHz. Divisor 11932 gives about 100 Hz.
    uint32_t divisor = 11932;

    outb(0x43, 0x36);
    outb(0x40, (uint8_t) (divisor & 0xFF));
    outb(0x40, (uint8_t) ((divisor >> 8) & 0xFF));
}

} // namespace Interrupt

extern "C" void timer_handler() {
    // The PIT keeps a 100 Hz system tick. No display output happens here: the
    // shell owns the screen after boot.
    Interrupt::tick_count++;
}
