#pragma once

#include <stddef.h>
#include <stdint.h>

namespace Screen {

enum Color {
    BLACK = 0,
    BLUE = 1,
    GREEN = 2,
    CYAN = 3,
    RED = 4,
    MAGENTA = 5,
    BROWN = 6,
    LIGHT_GREY = 7,
    DARK_GREY = 8,
    LIGHT_BLUE = 9,
    LIGHT_GREEN = 10,
    LIGHT_CYAN = 11,
    LIGHT_RED = 12,
    LIGHT_MAGENTA = 13,
    YELLOW = 14,
    WHITE = 15
};

void init();

void clear();

void print(const char *s);

void setColor(short fg, short bg);

void moveCursor(int row, int col);

char getChar();

} // namespace Screen