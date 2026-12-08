#include "irq.h"
#include "../screen/screen.h"
#include "../task/task.h"

namespace Interrupt {

static uint32_t tick_count = 0;

void remapPIC() {

    uint8_t mask1, mask2;
    asm volatile("inb $0x21, %0" : "=a"(mask1));
    asm volatile("inb $0xA1, %0" : "=a"(mask2));

    uint8_t master_mask;
    asm volatile("inb $0x21, %0" : "=a"(master_mask));
    master_mask &= ~(1 << 1);
    asm volatile("outb %0, $0x21" ::"a"(master_mask));

    asm volatile("outb %0, $0x20" ::"a"((uint8_t) 0x11));
    asm volatile("outb %0, $0xA0" ::"a"((uint8_t) 0x11));

    asm volatile("outb %0, $0x21" ::"a"((uint8_t) 0x20));
    asm volatile("outb %0, $0xA1" ::"a"((uint8_t) 0x28));

    asm volatile("outb %0, $0x21" ::"a"((uint8_t) 0x04));
    asm volatile("outb %0, $0xA1" ::"a"((uint8_t) 0x02));

    asm volatile("outb %0, $0x21" ::"a"((uint8_t) 0x01));
    asm volatile("outb %0, $0xA1" ::"a"((uint8_t) 0x01));

    asm volatile("outb %0, $0x21" ::"a"(mask1));
    asm volatile("outb %0, $0xA1" ::"a"(mask2));
}

void initTimer() {
    uint32_t divisor = 11932;

    asm volatile("outb %0, %1" : : "a"((uint8_t) 0x36), "Nd"((uint16_t) 0x43));

    asm volatile("outb %0, %1" : : "a"((uint8_t) (divisor & 0xFF)), "Nd"((uint16_t) 0x40));

    asm volatile("outb %0, %1" : : "a"((uint8_t) ((divisor >> 8) & 0xFF)), "Nd"((uint16_t) 0x40));
}

} // namespace Interrupt

extern "C" void timer_handler() {
    Interrupt::tick_count++;
    ;

    if (Interrupt::tick_count % 100 == 0) {
        Screen::print(".");
    }
}