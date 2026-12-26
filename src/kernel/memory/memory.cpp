#include "memory.h"

namespace Memory {

// Fixed-size block allocator: a 64 KiB pool split into 1,024 blocks of 64
// bytes. Any request up to 64 bytes consumes exactly one block; larger
// requests fail. There is no coalescing because every allocation is one block.
static const int POOL_SIZE = 65536;
static const int BLOCK_SIZE = 64;
static const int NUM_BLOCKS = POOL_SIZE / BLOCK_SIZE;

// The pool must start on a block boundary so every returned pointer is
// 64-byte aligned regardless of how the linker lays out the BSS.
alignas(BLOCK_SIZE) static char pool[POOL_SIZE];
static bool blockUsed[NUM_BLOCKS];

static void *my_memset(void *ptr, int value, size_t num) {
    unsigned char *p = (unsigned char *) ptr;
    while (num--) {
        *p++ = (unsigned char) value;
    }
    return ptr;
}

void init() {

    for (int i = 0; i < NUM_BLOCKS; i++) {
        blockUsed[i] = false;
    }

    my_memset(pool, 0, POOL_SIZE);
}

void *allocate(size_t size) {

    if (size > BLOCK_SIZE) {
        return nullptr;
    }

    for (int i = 0; i < NUM_BLOCKS; i++) {
        if (!blockUsed[i]) {

            blockUsed[i] = true;

            void *ptr = pool + (i * BLOCK_SIZE);
            return ptr;
        }
    }

    return nullptr;
}

void free(void *ptr) {

    if (ptr == nullptr) {
        return;
    }

    // Compare integer addresses instead of subtracting unrelated pointers.
    uintptr_t address = reinterpret_cast<uintptr_t>(ptr);
    uintptr_t base = reinterpret_cast<uintptr_t>(pool);

    if (address < base || address >= base + POOL_SIZE) {
        return;
    }

    uintptr_t offset = address - base;
    if ((offset % BLOCK_SIZE) != 0) {
        return;
    }

    blockUsed[offset / BLOCK_SIZE] = false;
}

void getInfo(int &totalBytes, int &usedBytes, int &freeBlocks, int &usedBlocks) {
    totalBytes = POOL_SIZE;

    usedBlocks = 0;
    for (int i = 0; i < NUM_BLOCKS; i++) {
        if (blockUsed[i]) {
            usedBlocks++;
        }
    }

    freeBlocks = NUM_BLOCKS - usedBlocks;
    usedBytes = usedBlocks * BLOCK_SIZE;
}

} // namespace Memory
