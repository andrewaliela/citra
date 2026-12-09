#include "memory/memory.h"

#include <gtest/gtest.h>
#include <stdint.h>

namespace {

class MemoryTest : public ::testing::Test {
  protected:
    void SetUp() override {
        Memory::init();
    }
};

TEST_F(MemoryTest, InitReportsWholePool) {
    int total = 0;
    int used = 0;
    int freeBlocks = -1;
    int usedBlocks = -1;

    Memory::getInfo(total, used, freeBlocks, usedBlocks);

    EXPECT_EQ(total, 65536);
    EXPECT_EQ(used, 0);
    EXPECT_EQ(freeBlocks, 1024);
    EXPECT_EQ(usedBlocks, 0);
}

TEST_F(MemoryTest, AllocationsAreDistinctAndAligned) {
    void *first = Memory::allocate(1);
    void *second = Memory::allocate(64);
    void *third = Memory::allocate(32);

    ASSERT_NE(first, nullptr);
    ASSERT_NE(second, nullptr);
    ASSERT_NE(third, nullptr);

    const uintptr_t a = reinterpret_cast<uintptr_t>(first);
    const uintptr_t b = reinterpret_cast<uintptr_t>(second);
    const uintptr_t c = reinterpret_cast<uintptr_t>(third);

    EXPECT_EQ(a % 64, 0u);
    EXPECT_EQ(b % 64, 0u);
    EXPECT_EQ(c % 64, 0u);
    EXPECT_EQ(b - a, 64u);
    EXPECT_EQ(c - b, 64u);

    int total = 0;
    int used = 0;
    int freeBlocks = 0;
    int usedBlocks = 0;
    Memory::getInfo(total, used, freeBlocks, usedBlocks);

    EXPECT_EQ(usedBlocks, 3);
    EXPECT_EQ(used, 3 * 64);
    EXPECT_EQ(freeBlocks, 1024 - 3);
}

TEST_F(MemoryTest, RejectsOversizedRequest) {
    EXPECT_EQ(Memory::allocate(65), nullptr);

    int total = 0;
    int used = 0;
    int freeBlocks = 0;
    int usedBlocks = 0;
    Memory::getInfo(total, used, freeBlocks, usedBlocks);
    EXPECT_EQ(usedBlocks, 0);
}

TEST_F(MemoryTest, ExhaustsPoolThenFails) {
    for (int i = 0; i < 1024; i++) {
        ASSERT_NE(Memory::allocate(64), nullptr) << "block " << i;
    }

    int total = 0;
    int used = 0;
    int freeBlocks = -1;
    int usedBlocks = -1;
    Memory::getInfo(total, used, freeBlocks, usedBlocks);

    EXPECT_EQ(usedBlocks, 1024);
    EXPECT_EQ(freeBlocks, 0);
    EXPECT_EQ(used, 65536);
    EXPECT_EQ(Memory::allocate(1), nullptr);
}

TEST_F(MemoryTest, FreeReturnsBlockToLowestFit) {
    void *first = Memory::allocate(64);
    void *second = Memory::allocate(64);
    ASSERT_NE(first, nullptr);
    ASSERT_NE(second, nullptr);

    Memory::free(first);

    EXPECT_EQ(Memory::allocate(64), first);
    EXPECT_NE(Memory::allocate(64), second);
}

TEST_F(MemoryTest, FreeIgnoresNullForeignAndInteriorPointers) {
    void *block = Memory::allocate(64);
    ASSERT_NE(block, nullptr);

    Memory::free(nullptr);
    Memory::free(reinterpret_cast<void *>(0x1000));
    Memory::free(reinterpret_cast<void *>(reinterpret_cast<uintptr_t>(block) + 1));

    int total = 0;
    int used = 0;
    int freeBlocks = 0;
    int usedBlocks = 0;
    Memory::getInfo(total, used, freeBlocks, usedBlocks);
    EXPECT_EQ(usedBlocks, 1);

    Memory::free(block);
    Memory::getInfo(total, used, freeBlocks, usedBlocks);
    EXPECT_EQ(usedBlocks, 0);
}

TEST_F(MemoryTest, DoubleFreeIsIdempotent) {
    void *block = Memory::allocate(64);
    ASSERT_NE(block, nullptr);

    Memory::free(block);
    Memory::free(block);

    int total = 0;
    int used = 0;
    int freeBlocks = 0;
    int usedBlocks = 0;
    Memory::getInfo(total, used, freeBlocks, usedBlocks);
    EXPECT_EQ(usedBlocks, 0);
}

} // namespace
