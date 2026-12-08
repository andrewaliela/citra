#include "filesystem.h"

namespace FileSystem {

static size_t my_strlen(const char *str) {
    size_t len = 0;
    while (str[len])
        len++;
    return len;
}

static int my_strcmp(const char *s1, const char *s2) {
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return *(unsigned char *) s1 - *(unsigned char *) s2;
}

static char *my_strncpy(char *dest, const char *src, size_t n) {
    size_t i;
    for (i = 0; i < n && src[i] != '\0'; i++) {
        dest[i] = src[i];
    }
    for (; i < n; i++) {
        dest[i] = '\0';
    }
    return dest;
}

static void *my_memcpy(void *dest, const void *src, size_t n) {
    unsigned char *d = (unsigned char *) dest;
    const unsigned char *s = (const unsigned char *) src;
    while (n--) {
        *d++ = *s++;
    }
    return dest;
}

struct Inode {
    char name[MAX_FILENAME];
    int size;
    bool used;
    char data[MAX_FILE_SIZE];
};

static Inode inodes[MAX_FILES];

void init() {
    for (int i = 0; i < MAX_FILES; i++) {
        inodes[i].used = false;
        inodes[i].name[0] = '\0';
        inodes[i].size = 0;
    }
}

static int findInode(const char *filename) {
    for (int i = 0; i < MAX_FILES; i++) {
        if (inodes[i].used && my_strcmp(inodes[i].name, filename) == 0) {
            return i;
        }
    }
    return -1;
}

static int findFreeInode() {
    for (int i = 0; i < MAX_FILES; i++) {
        if (!inodes[i].used) {
            return i;
        }
    }
    return -1;
}

bool create(const char *filename, const char *content, int size) {
    if (my_strlen(filename) == 0 || my_strlen(filename) >= MAX_FILENAME) {
        return false;
    }

    if (findInode(filename) != -1) {
        return false;
    }

    if (size > MAX_FILE_SIZE) {
        return false;
    }

    int index = findFreeInode();
    if (index == -1) {
        return false;
    }

    inodes[index].used = true;
    my_strncpy(inodes[index].name, filename, MAX_FILENAME - 1);
    inodes[index].name[MAX_FILENAME - 1] = '\0';
    inodes[index].size = size;

    if (content != nullptr && size > 0) {
        my_memcpy(inodes[index].data, content, size);
    }

    return true;
}

bool read(const char *filename, char *buffer, int maxSize, int &actualSize) {
    int index = findInode(filename);
    if (index == -1) {
        return false;
    }

    actualSize = inodes[index].size;
    if (actualSize > maxSize) {
        actualSize = maxSize;
    }

    my_memcpy(buffer, inodes[index].data, actualSize);
    return true;
}

bool remove(const char *filename) {
    int index = findInode(filename);
    if (index == -1) {
        return false;
    }

    inodes[index].used = false;
    inodes[index].name[0] = '\0';
    inodes[index].size = 0;

    return true;
}

bool exists(const char *filename) {
    return findInode(filename) != -1;
}

int listFiles(FileInfo *buffer, int maxFiles) {
    int count = 0;

    for (int i = 0; i < MAX_FILES && count < maxFiles; i++) {
        if (inodes[i].used) {
            my_strncpy(buffer[count].name, inodes[i].name, MAX_FILENAME - 1);
            buffer[count].name[MAX_FILENAME - 1] = '\0';
            buffer[count].size = inodes[i].size;
            buffer[count].exists = true;
            count++;
        }
    }

    return count;
}

bool getFileInfo(const char *filename, FileInfo &info) {
    int index = findInode(filename);
    if (index == -1) {
        return false;
    }

    my_strncpy(info.name, inodes[index].name, MAX_FILENAME - 1);
    info.name[MAX_FILENAME - 1] = '\0';
    info.size = inodes[index].size;
    info.exists = true;

    return true;
}

void getStats(int &totalFiles, int &usedSpace, int &freeSpace) {
    totalFiles = 0;
    usedSpace = 0;

    for (int i = 0; i < MAX_FILES; i++) {
        if (inodes[i].used) {
            totalFiles++;
            usedSpace += inodes[i].size;
        }
    }

    freeSpace = (MAX_FILES * MAX_FILE_SIZE) - usedSpace;
}

} // namespace FileSystem