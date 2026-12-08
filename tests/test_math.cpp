#include <gtest/gtest.h>

auto add(int first, int second) -> int {
    return first + second;
}

TEST(MathTests, AddWorks) {
    EXPECT_EQ(add(2, 3), 5);
}
