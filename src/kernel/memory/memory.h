#pragma once

#include <stddef.h>
#include <stdint.h>

namespace Memory {

void init();

void *allocate(size_t size);

void free(void *ptr);

void getInfo(int &totalBytes, int &usedBytes, int &freeBlocks, int &usedBlocks);

} // namespace Memory