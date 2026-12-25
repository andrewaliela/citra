#include "security/security_scan.h"

#include <gtest/gtest.h>

namespace {

TEST(SecurityScanTest, ValidPatternMatchesAtOffset) {
    unsigned char pattern[8] = {};
    EXPECT_EQ(SecurityScan::parseHexPattern("4142", pattern, 8), 2);
    const unsigned char data[] = {'x', 'A', 'B', 'y'};
    EXPECT_EQ(SecurityScan::searchPattern(data, 4, pattern, 2), 1);
}

TEST(SecurityScanTest, InvalidOrEmptyPatternNeverMatches) {
    unsigned char pattern[8] = {};
    EXPECT_EQ(SecurityScan::parseHexPattern("zz", pattern, 8), 0);
    EXPECT_EQ(SecurityScan::parseHexPattern("4", pattern, 8), 0);
    EXPECT_EQ(SecurityScan::parseHexPattern("4142zz", pattern, 8), 0);
    EXPECT_EQ(SecurityScan::parseHexPattern("", pattern, 8), 0);
    const unsigned char data[] = {'A', 'B'};
    EXPECT_EQ(SecurityScan::searchPattern(data, 2, pattern, 0), -1);
    EXPECT_EQ(SecurityScan::searchPattern(data, 0, pattern, 2), -1);
}

TEST(SecurityScanTest, PatternLongerThanDataDoesNotMatch) {
    unsigned char pattern[8] = {0x41, 0x42, 0x43};
    const unsigned char data[] = {0x41, 0x42};
    EXPECT_EQ(SecurityScan::searchPattern(data, 2, pattern, 3), -1);
}

} // namespace
