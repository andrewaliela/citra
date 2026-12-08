#include "memory.h"

namespace Memory {

static const int POOL_SIZE = 65536;
static const int BLOCK_SIZE = 64;
static const int NUM_BLOCKS = POOL_SIZE / BLOCK_SIZE;

static char pool[POOL_SIZE];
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

    char *charPtr = static_cast<char *>(ptr);
    int blockIndex = (charPtr - pool) / BLOCK_SIZE;

    if (blockIndex < 0 || blockIndex >= NUM_BLOCKS) {
        return;
    }

    blockUsed[blockIndex] = false;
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