#include <gtest/gtest.h>

auto addd(int first, int second) -> int {
    return first + second;
}

TEST(UtilTests, AdddWorks) {
    EXPECT_EQ(addd(2, 3), 5);
}
