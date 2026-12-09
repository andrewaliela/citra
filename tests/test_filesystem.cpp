#include "filesystem/filesystem.h"

#include <cstring>
#include <gtest/gtest.h>

namespace {

class FileSystemTest : public ::testing::Test {
  protected:
    void SetUp() override {
        FileSystem::init();
    }
};

TEST_F(FileSystemTest, InitLeavesFilesystemEmpty) {
    int totalFiles = -1;
    int usedSpace = -1;
    int freeSpace = -1;

    FileSystem::getStats(totalFiles, usedSpace, freeSpace);

    EXPECT_EQ(totalFiles, 0);
    EXPECT_EQ(usedSpace, 0);
    EXPECT_EQ(freeSpace, FileSystem::MAX_FILES * FileSystem::MAX_FILE_SIZE);
    EXPECT_FALSE(FileSystem::exists("anything"));
}

TEST_F(FileSystemTest, CreateReadAndInspectFile) {
    const char *content = "hello";
    ASSERT_TRUE(FileSystem::create("a.txt", content, 5));
    EXPECT_TRUE(FileSystem::exists("a.txt"));

    char buffer[16] = {};
    int actualSize = -1;
    ASSERT_TRUE(FileSystem::read("a.txt", buffer, sizeof(buffer), actualSize));
    EXPECT_EQ(actualSize, 5);
    EXPECT_STREQ(buffer, "hello");

    FileSystem::FileInfo info{};
    ASSERT_TRUE(FileSystem::getFileInfo("a.txt", info));
    EXPECT_STREQ(info.name, "a.txt");
    EXPECT_EQ(info.size, 5);
    EXPECT_TRUE(info.exists);
}

TEST_F(FileSystemTest, DuplicateNameRejected) {
    ASSERT_TRUE(FileSystem::create("same.txt", "one", 3));
    EXPECT_FALSE(FileSystem::create("same.txt", "two", 3));

    char buffer[8] = {};
    int actualSize = 0;
    ASSERT_TRUE(FileSystem::read("same.txt", buffer, sizeof(buffer), actualSize));
    EXPECT_EQ(actualSize, 3);
    EXPECT_STREQ(buffer, "one");
}

TEST_F(FileSystemTest, InvalidNamesRejected) {
    EXPECT_FALSE(FileSystem::create("", "", 0));

    char longName[FileSystem::MAX_FILENAME + 1] = {};
    for (int i = 0; i < FileSystem::MAX_FILENAME; i++) {
        longName[i] = 'a';
    }
    EXPECT_FALSE(FileSystem::create(longName, "", 0));

    char maxName[FileSystem::MAX_FILENAME] = {};
    for (int i = 0; i < FileSystem::MAX_FILENAME - 1; i++) {
        maxName[i] = 'b';
    }
    EXPECT_TRUE(FileSystem::create(maxName, "", 0));
}

TEST_F(FileSystemTest, OversizedFileRejected) {
    char content[FileSystem::MAX_FILE_SIZE + 1] = {};
    EXPECT_FALSE(FileSystem::create("too-big.txt", content, FileSystem::MAX_FILE_SIZE + 1));
    EXPECT_TRUE(FileSystem::create("max.txt", content, FileSystem::MAX_FILE_SIZE));
}

TEST_F(FileSystemTest, ReadTruncatesToBuffer) {
    ASSERT_TRUE(FileSystem::create("ten.txt", "0123456789", 10));

    char buffer[4] = {};
    int actualSize = -1;
    ASSERT_TRUE(FileSystem::read("ten.txt", buffer, sizeof(buffer), actualSize));
    EXPECT_EQ(actualSize, 4);
    EXPECT_EQ(std::memcmp(buffer, "0123", 4), 0);
}

TEST_F(FileSystemTest, ReadMissingFileFails) {
    char buffer[8] = {};
    int actualSize = -1;
    EXPECT_FALSE(FileSystem::read("missing.txt", buffer, sizeof(buffer), actualSize));
}

TEST_F(FileSystemTest, RemoveDeletesFile) {
    ASSERT_TRUE(FileSystem::create("gone.txt", "x", 1));
    EXPECT_TRUE(FileSystem::remove("gone.txt"));
    EXPECT_FALSE(FileSystem::exists("gone.txt"));
    EXPECT_FALSE(FileSystem::remove("gone.txt"));

    FileSystem::FileInfo info{};
    EXPECT_FALSE(FileSystem::getFileInfo("gone.txt", info));
}

TEST_F(FileSystemTest, ListFilesReturnsEveryEntry) {
    ASSERT_TRUE(FileSystem::create("one.txt", "1", 1));
    ASSERT_TRUE(FileSystem::create("two.txt", "2", 1));
    ASSERT_TRUE(FileSystem::create("three.txt", "3", 1));

    FileSystem::FileInfo files[8] = {};
    const int count = FileSystem::listFiles(files, 8);

    ASSERT_EQ(count, 3);
    EXPECT_STREQ(files[0].name, "one.txt");
    EXPECT_STREQ(files[1].name, "two.txt");
    EXPECT_STREQ(files[2].name, "three.txt");
}

TEST_F(FileSystemTest, TableIsFullAtSixtyFourFiles) {
    char name[16] = {};
    for (int i = 0; i < FileSystem::MAX_FILES; i++) {
        name[0] = 'f';
        name[1] = (char) ('0' + (i / 10));
        name[2] = (char) ('0' + (i % 10));
        name[3] = '\0';
        ASSERT_TRUE(FileSystem::create(name, "", 0)) << name;
    }

    EXPECT_FALSE(FileSystem::create("overflow.txt", "", 0));

    int totalFiles = -1;
    int usedSpace = -1;
    int freeSpace = -1;
    FileSystem::getStats(totalFiles, usedSpace, freeSpace);
    EXPECT_EQ(totalFiles, FileSystem::MAX_FILES);
}

TEST_F(FileSystemTest, StatsTrackUsedSpace) {
    ASSERT_TRUE(FileSystem::create("five.txt", "12345", 5));
    ASSERT_TRUE(FileSystem::create("ten.txt", "0123456789", 10));

    int totalFiles = -1;
    int usedSpace = -1;
    int freeSpace = -1;
    FileSystem::getStats(totalFiles, usedSpace, freeSpace);

    EXPECT_EQ(totalFiles, 2);
    EXPECT_EQ(usedSpace, 15);
    EXPECT_EQ(freeSpace, FileSystem::MAX_FILES * FileSystem::MAX_FILE_SIZE - 15);
}

TEST_F(FileSystemTest, EmptyFileCanBeCreatedAndRead) {
    ASSERT_TRUE(FileSystem::create("empty.txt", nullptr, 0));
    EXPECT_TRUE(FileSystem::exists("empty.txt"));

    char buffer[8] = {};
    int actualSize = -1;
    ASSERT_TRUE(FileSystem::read("empty.txt", buffer, sizeof(buffer), actualSize));
    EXPECT_EQ(actualSize, 0);
}

} // namespace
