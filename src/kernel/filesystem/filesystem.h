#pragma once

#include <stddef.h>
#include <stdint.h>

namespace FileSystem {

static const int MAX_FILES = 64;
static const int MAX_FILENAME = 32;
static const int MAX_FILE_SIZE = 4096;

struct FileInfo {
    char name[MAX_FILENAME];
    int size;
    bool exists;
};

void init();

bool create(const char *filename, const char *content, int size);

bool read(const char *filename, char *buffer, int maxSize, int &actualSize);

bool remove(const char *filename);

bool exists(const char *filename);

int listFiles(FileInfo *buffer, int maxFiles);

bool getFileInfo(const char *filename, FileInfo &info);

void getStats(int &totalFiles, int &usedSpace, int &freeSpace);

} // namespace FileSystem