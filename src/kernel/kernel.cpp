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

static uint16_t *vga_buffer = (uint16_t *) 0xB8000;
static const size_t VGA_WIDTH = 80;
static const size_t VGA_HEIGHT = 25;

enum vga_color {
    VGA_COLOR_BLACK = 0,
    VGA_COLOR_BLUE = 1,
    VGA_COLOR_GREEN = 2,
    VGA_COLOR_CYAN = 3,
    VGA_COLOR_RED = 4,
    VGA_COLOR_MAGENTA = 5,
    VGA_COLOR_BROWN = 6,
    VGA_COLOR_LIGHT_GREY = 7,
    VGA_COLOR_DARK_GREY = 8,
    VGA_COLOR_LIGHT_BLUE = 9,
    VGA_COLOR_LIGHT_GREEN = 10,
    VGA_COLOR_LIGHT_CYAN = 11,
    VGA_COLOR_LIGHT_RED = 12,
    VGA_COLOR_LIGHT_MAGENTA = 13,
    VGA_COLOR_YELLOW = 14,
    VGA_COLOR_WHITE = 15,
};

static inline uint16_t vga_entry(unsigned char c, uint8_t color) {
    return (uint16_t) c | (uint16_t) color << 8;
}

static inline uint8_t vga_color(enum vga_color fg, enum vga_color bg) {
    return fg | bg << 4;
}

void terminal_clear() {
    const uint8_t color = vga_color(VGA_COLOR_LIGHT_GREY, VGA_COLOR_BLACK);
    for (size_t y = 0; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            size_t idx = y * VGA_WIDTH + x;
            vga_buffer[idx] = vga_entry(' ', color);
        }
    }
}

void terminal_writestring(const char *str, size_t row, size_t col, uint8_t color) {
    size_t idx = row * VGA_WIDTH + col;
    while (*str) {
        vga_buffer[idx++] = vga_entry(*str++, color);
    }
}

static int taskA_runs = 0;
void taskA() {
    Screen::print("[TaskA running]\n");
    taskA_runs++;
    if (taskA_runs >= 3) {
        Task::kill(Task::getCurrentPID());
    }
}

extern "C" void isr_timer();

extern "C" void kernel_main(uint32_t multiboot_magic __attribute__((unused)),
                            uint32_t multiboot_addr __attribute__((unused))) {
    serial_init();
    serial_writestring("\n[CitraOS] Kernel starting...\n");

    Screen::init();
    Memory::init();
    Task::init();

    serial_writestring("[DEBUG] isr_timer address: 0x");

    uintptr_t addr = (uintptr_t) isr_timer;
    for (int i = 7; i >= 0; i--) {
        uint8_t nibble = (addr >> (i * 4)) & 0xF;
        char hex = (nibble < 10) ? ('0' + nibble) : ('A' + nibble - 10);
        serial_write(hex);
    }
    serial_writestring("\n");

    Interrupt::init();
    Interrupt::remapPIC();
    Interrupt::initTimer();

    // Enable interrupts only AFTER the IDT is loaded and PIC/timer bring-up
    // is complete (C5 sti-before-IDT ordering fix).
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
    Screen::print("  [OK] Tasks\n\n");
    Screen::print("  [OK] FileSystem\n\n");

    serial_writestring("[CitraOS] Boot complete!\n");

    Shell::run();
}
