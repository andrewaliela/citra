#include "filesystem/filesystem.h"
#include "interrupt/idt.h"
#include "interrupt/irq.h"
#include "keyboard/keyboard.h"
#include "memory/memory.h"
#include "screen/screen.h"
#include "security/security.h"
#include "shell/shell.h"
#include "task/task.h"
#include <stddef.h>
#include <stdint.h>

static size_t my_strlen(const char *str) {
    size_t len = 0;
    while (str[len])
        len++;
    return len;
}

#define PORT_COM1 0x3F8

static void serial_init() {
    asm volatile("outb %0, %1" : : "a"((uint8_t) 0x00), "Nd"((uint16_t) (PORT_COM1 + 1)));
    asm volatile("outb %0, %1" : : "a"((uint8_t) 0x80), "Nd"((uint16_t) (PORT_COM1 + 3)));
    asm volatile("outb %0, %1" : : "a"((uint8_t) 0x03), "Nd"((uint16_t) (PORT_COM1 + 0)));
    asm volatile("outb %0, %1" : : "a"((uint8_t) 0x00), "Nd"((uint16_t) (PORT_COM1 + 1)));
    asm volatile("outb %0, %1" : : "a"((uint8_t) 0x03), "Nd"((uint16_t) (PORT_COM1 + 3)));
    asm volatile("outb %0, %1" : : "a"((uint8_t) 0xC7), "Nd"((uint16_t) (PORT_COM1 + 2)));
    asm volatile("outb %0, %1" : : "a"((uint8_t) 0x0B), "Nd"((uint16_t) (PORT_COM1 + 4)));
}

void serial_write(char c) {
    uint8_t status;
    do {
        asm volatile("inb %1, %0" : "=a"(status) : "Nd"((uint16_t) (PORT_COM1 + 5)));
    } while ((status & 0x20) == 0);
    asm volatile("outb %0, %1" : : "a"(c), "Nd"((uint16_t) PORT_COM1));
}

void serial_writestring(const char *str) {
    while (*str) {
        serial_write(*str++);
    }
}

extern "C" void kernel_main(uint32_t multiboot_magic __attribute__((unused)),
                            uint32_t multiboot_addr __attribute__((unused))) {
    serial_init();
    serial_writestring("[CitraOS] Kernel starting...\n");

    // boot.asm installed this table before calling kernel_main.
    serial_writestring("[CitraOS] GDT: flat 3-entry table loaded (0x08 code, 0x10 data)\n");

    Screen::init();
    Memory::init();
    Task::init();

    Interrupt::init();
    Interrupt::remapPIC();
    Interrupt::initTimer();

    // Enable interrupts only after the IDT is loaded and the PIC and PIT are
    // configured.
    asm volatile("sti");

    FileSystem::init();

    if (!FileSystem::exists("signatures.db")) {
        const char *sigData = "# CitraOS Malware Signatures\n"
                              "Win32.TestMalware|4D414C57415245|high\n"
                              "Trojan.BadStuff|54524F4A414E|critical\n"
                              "Script.Virus|5649525553|medium\n"
                              "Worm.Spread|574F524D|low\n";

        FileSystem::create("signatures.db", sigData, my_strlen(sigData));

        serial_writestring("[CitraOS] Created default signature database\n");
    }

    Security::init();
    Security::loadSignatures("signatures.db");

    Screen::clear();

    Screen::setColor(Screen::LIGHT_CYAN, Screen::BLACK);
    Screen::print("====================================\n");
    Screen::setColor(Screen::LIGHT_GREEN, Screen::BLACK);
    Screen::print("   CitraOS v0.1 - Bare Metal\n");
    Screen::setColor(Screen::LIGHT_CYAN, Screen::BLACK);
    Screen::print("====================================\n\n");

    Screen::setColor(Screen::WHITE, Screen::BLACK);
    Screen::print("Subsystems initialized:\n");
    Screen::setColor(Screen::LIGHT_GREEN, Screen::BLACK);
    Screen::print("  [OK] Screen\n");
    Screen::print("  [OK] Memory\n");
    Screen::print("  [OK] Task registry\n");
    Screen::print("  [OK] FileSystem\n\n");

    serial_writestring("[CitraOS] Boot complete!\n");

    Shell::run();
}
