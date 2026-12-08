#include "screen.h"
#include "../keyboard/keyboard.h"

namespace Screen {

static const size_t VGA_WIDTH = 80;
static const size_t VGA_HEIGHT = 25;
static uint16_t *const VGA_MEMORY = (uint16_t *) 0xB8000;

static size_t cursor_row = 0;
static size_t cursor_col = 0;

static uint8_t current_color = 0x07;

static inline uint16_t vga_entry(char c, uint8_t color) {
    return (uint16_t) c | ((uint16_t) color << 8);
}

static inline size_t vga_index(size_t row, size_t col) {
    return row * VGA_WIDTH + col;
}

static void update_cursor() {
    uint16_t pos = cursor_row * VGA_WIDTH + cursor_col;

    asm volatile("outb %0, %1" : : "a"((uint8_t) 0x0F), "Nd"((uint16_t) 0x3D4));
    asm volatile("outb %0, %1" : : "a"((uint8_t) (pos & 0xFF)), "Nd"((uint16_t) 0x3D5));

    asm volatile("outb %0, %1" : : "a"((uint8_t) 0x0E), "Nd"((uint16_t) 0x3D4));
    asm volatile("outb %0, %1" : : "a"((uint8_t) ((pos >> 8) & 0xFF)), "Nd"((uint16_t) 0x3D5));
}

static void scroll() {

    for (size_t row = 0; row < VGA_HEIGHT - 1; row++) {
        for (size_t col = 0; col < VGA_WIDTH; col++) {
            size_t src = vga_index(row + 1, col);
            size_t dst = vga_index(row, col);
            VGA_MEMORY[dst] = VGA_MEMORY[src];
        }
    }

    for (size_t col = 0; col < VGA_WIDTH; col++) {
        size_t index = vga_index(VGA_HEIGHT - 1, col);
        VGA_MEMORY[index] = vga_entry(' ', current_color);
    }

    cursor_row = VGA_HEIGHT - 1;
    cursor_col = 0;
}

static void putchar_internal(char c) {

    if (c == '\n') {
        cursor_col = 0;
        cursor_row++;
    } else if (c == '\r') {
        cursor_col = 0;
    } else if (c == '\t') {
        cursor_col = (cursor_col + 8) & ~7;
    } else if (c == '\b') {
        if (cursor_col > 0) {
            cursor_col--;
        }
    } else {

        size_t index = vga_index(cursor_row, cursor_col);
        VGA_MEMORY[index] = vga_entry(c, current_color);
        cursor_col++;
    }

    if (cursor_col >= VGA_WIDTH) {
        cursor_col = 0;
        cursor_row++;
    }

    if (cursor_row >= VGA_HEIGHT) {
        scroll();
    }

    update_cursor();
}

void init() {

    cursor_row = 0;
    cursor_col = 0;
    current_color = 0x07;
    update_cursor();
}

void clear() {
    for (size_t row = 0; row < VGA_HEIGHT; row++) {
        for (size_t col = 0; col < VGA_WIDTH; col++) {
            size_t index = vga_index(row, col);
            VGA_MEMORY[index] = vga_entry(' ', current_color);
        }
    }
    cursor_row = 0;
    cursor_col = 0;
    update_cursor();
}

void print(const char *str) {
    while (*str) {
        putchar_internal(*str++);
    }
}

void setColor(short fg, short bg) {

    current_color = (bg << 4) | (fg & 0x0F);
}

void moveCursor(int row, int col) {
    if (row >= 0 && row < (int) VGA_HEIGHT && col >= 0 && col < (int) VGA_WIDTH) {
        cursor_row = row;
        cursor_col = col;
        update_cursor();
    }
}

char getChar() {
    return Keyboard::getChar();
}

} // namespace Screen