#pragma once

#include <stddef.h>
#include <stdint.h>

namespace Keyboard {

void init();

bool hasKey();

char getChar();

void readLine(char *buffer, int maxLen);

} // namespace Keyboard