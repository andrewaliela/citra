#include "../filesystem/filesystem.h"
#include "../keyboard/keyboard.h"
#include "../memory/memory.h"
#include "../screen/screen.h"
#include "../security/security.h"
#include "../task/task.h"
#include "shell.h"

static int my_strcmp(const char *s1, const char *s2) {
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return *(unsigned char *) s1 - *(unsigned char *) s2;
}

void itoa(int value, char *str, int base) {
    char *ptr = str, *ptr1 = str, tmp_char;
    int tmp_value;
    bool negative = false;

    if (value == 0) {
        *str++ = '0';
        *str = '\0';
        return;
    }

    if (value < 0 && base == 10) {
        negative = true;
        value = -value;
    }

    while (value != 0) {
        tmp_value = value % base;
        *ptr++ = (tmp_value < 10) ? tmp_value + '0' : tmp_value - 10 + 'A';
        value /= base;
    }

    if (negative)
        *ptr++ = '-';
    *ptr-- = '\0';

    while (ptr1 < ptr) {
        tmp_char = *ptr;
        *ptr-- = *ptr1;
        *ptr1++ = tmp_char;
    }
}

static char *my_strchr(const char *str, int c) {
    while (*str) {
        if (*str == c)
            return (char *) str;
        str++;
    }
    return nullptr;
}

static void my_strncpy(char *dest, const char *src, size_t n) {
    size_t i = 0;

    for (; i < n && src[i]; i++) {
        dest[i] = src[i];
    }

    for (; i < n; i++) {
        dest[i] = '\0';
    }
}

static void printInt(int num) {
    (void) printInt;
    if (num == 0) {
        Screen::print("0");
        return;
    }

    char buffer[16];
    int i = 0;
    bool negative = num < 0;

    if (negative)
        num = -num;

    while (num > 0) {
        buffer[i++] = '0' + (num % 10);
        num /= 10;
    }

    if (negative)
        buffer[i++] = '-';

    for (int j = 0; j < i / 2; j++) {
        char temp = buffer[j];
        buffer[j] = buffer[i - 1 - j];
        buffer[i - 1 - j] = temp;
    }

    buffer[i] = '\0';
    Screen::print(buffer);
}

static size_t my_strlen(const char *str) {
    size_t len = 0;
    while (str[len])
        len++;
    return len;
}

static void cmd_help(const char *args) {
    (void) args;
    Screen::setColor(Screen::LIGHT_CYAN, Screen::BLACK);
    Screen::print("\nAvailable Commands:\n");
    Screen::print("===================\n");
    Screen::setColor(Screen::LIGHT_GREEN, Screen::BLACK);
    Screen::print("  help       - Show this help\n");
    Screen::print("  clear      - Clear screen\n");
    Screen::print("  echo       - Print text\n");
    Screen::print("  meminfo    - Show memory stats\n");
    Screen::print("  memtest    - Test memory\n");
    Screen::print("  ps         - List registered callbacks\n");
    Screen::print("  kill <id>  - Unregister a callback\n");
    Screen::print("  fsinfo     - Show filesystem stats\n");
    Screen::print("  ls         - List files\n");
    Screen::print("  cat        - Display file\n");
    Screen::print("  touch      - Create empty file\n");
    Screen::print("  write      - Create file with content\n");
    Screen::print("  rm         - Remove file\n");
    Screen::print("  security   - Security engine commands\n");
    Screen::print("  reboot     - Reboot system\n");
    Screen::print("\n");
}

static void cmd_clear(const char *args) {
    (void) args;
    Screen::clear();
}

static void cmd_echo(const char *args) {
    Screen::setColor(Screen::WHITE, Screen::BLACK);
    if (my_strlen(args) > 0) {
        Screen::print(args);
        Screen::print("\n");
    } else {
        Screen::print("\n");
    }
}

static void cmd_meminfo(const char *args) {
    (void) args;
    int total, used, freeBlocks, usedBlocks;
    Memory::getInfo(total, used, freeBlocks, usedBlocks);

    Screen::setColor(Screen::LIGHT_CYAN, Screen::BLACK);
    Screen::print("\nMemory Status:\n");
    Screen::print("==============\n");
    Screen::setColor(Screen::WHITE, Screen::BLACK);
    Screen::print("  Total:       64 KB\n");
    Screen::print("  Used blocks: ");
    printInt(usedBlocks);
    Screen::print("\n");
    Screen::print("  Free blocks: ");
    printInt(freeBlocks);
    Screen::print("\n");
    Screen::print("  Used bytes:  ");
    printInt(used);
    Screen::print("\n\n");
}

void cmd_memtest(const char *args) {
    (void) args;
    Screen::setColor(Screen::YELLOW, Screen::BLACK);
    Screen::print("\nTesting memory allocation...\n\n");

    void *blocks[5];
    for (int i = 0; i < 5; i++) {
        blocks[i] = Memory::allocate(64);
        if (blocks[i]) {
            Screen::print("  Allocated block ");
            printInt(i);
            Screen::print(" at 0x");

            uintptr_t addr = reinterpret_cast<uintptr_t>(blocks[i]);
            char hex[17];
            for (int j = 0; j < 16; j++)
                hex[j] = '0';
            hex[16] = '\0';
            int pos = 15;
            if (addr == 0) {
                hex[pos] = '0';
            } else {
                while (addr != 0 && pos >= 0) {
                    int digit = addr & 0xF;
                    hex[pos--] = (digit < 10) ? '0' + digit : 'A' + (digit - 10);
                    addr >>= 4;
                }
            }
            Screen::print(&hex[pos + 1]);
            Screen::print("\n");
        }
    }

    Screen::print("\n");

    cmd_meminfo("");

    Screen::setColor(Screen::YELLOW, Screen::BLACK);
    Screen::print("Freeing blocks 1 and 3...\n\n");
    Memory::free(blocks[1]);
    Memory::free(blocks[3]);

    cmd_meminfo("");

    Screen::setColor(Screen::GREEN, Screen::BLACK);
    Screen::print("Test complete!\n\n");
}

void cmd_ps(const char *args) {
    (void) args;
    Task::TaskInfo tasks[16];
    int count = Task::getAllTasks(tasks, 16);

    if (count == 0) {
        Screen::setColor(Screen::LIGHT_CYAN, Screen::BLACK);
        Screen::print("\nNo callbacks registered.\n\n");
        return;
    }

    Screen::setColor(Screen::LIGHT_CYAN, Screen::BLACK);
    Screen::print("\nCallback Registry:\n==================\n");

    Screen::setColor(Screen::LIGHT_CYAN, Screen::BLACK);
    Screen::print("  PID  STATE       NAME\n");
    Screen::print("  ---  ----------  ----------------\n");

    char buf[32];
    for (int i = 0; i < count; i++) {
        const char *stateStr;
        short color;

        switch (tasks[i].state) {
        case Task::READY:
            stateStr = "READY";
            color = Screen::LIGHT_GREEN;
            break;
        case Task::RUNNING:
            stateStr = "RUNNING";
            color = Screen::LIGHT_GREEN;
            break;
        case Task::TERMINATED:
            stateStr = "TERMINATED";
            color = Screen::LIGHT_GREEN;
            break;
        default:
            stateStr = "UNKNOWN";
            color = Screen::LIGHT_GREEN;
        }

        itoa(tasks[i].pid, buf, 10);
        Screen::print("  ");
        Screen::print(buf);
        int pidLen = 0;
        while (buf[pidLen])
            pidLen++;
        for (int j = pidLen; j < 4; j++)
            Screen::print(" ");

        Screen::setColor(color, Screen::BLACK);
        Screen::print(stateStr);
        int stateLen = 0;
        while (stateStr[stateLen])
            stateLen++;
        for (int j = stateLen; j < 11; j++)
            Screen::print(" ");

        Screen::setColor(Screen::WHITE, Screen::BLACK);
        Screen::print(tasks[i].name);
        Screen::print("\n");
    }

    Screen::print("\n");
}

void cmd_kill(const char *args) {
    if (my_strlen(args) == 0) {
        Screen::setColor(Screen::RED, Screen::BLACK);
        Screen::print("\nUsage: kill <pid>\n\n");
        return;
    }

    int pid = 0;
    int i = 0;
    bool valid = true;
    while (args[i]) {
        if (args[i] >= '0' && args[i] <= '9') {
            pid = pid * 10 + (args[i] - '0');
        } else {
            valid = false;
            break;
        }
        i++;
    }

    if (!valid) {
        Screen::setColor(Screen::RED, Screen::BLACK);
        Screen::print("\nInvalid PID\n\n");
        return;
    }

    if (Task::kill(pid)) {
        Security::notifyTaskKilled(pid);
        Screen::setColor(Screen::GREEN, Screen::BLACK);
        Screen::print("\nTask ");
        printInt(pid);
        Screen::print(" terminated.\n\n");
    } else {
        Screen::setColor(Screen::RED, Screen::BLACK);
        Screen::print("\nTask ");
        printInt(pid);
        Screen::print(" not found.\n\n");
    }
}

void cmd_fsinfo(const char *args) {
    (void) args;
    int totalFiles, usedSpace, freeSpace;
    FileSystem::getStats(totalFiles, usedSpace, freeSpace);

    Screen::setColor(Screen::CYAN, Screen::BLACK);
    Screen::print("\nFile System Status:\n");
    Screen::print("===================\n");

    Screen::setColor(Screen::WHITE, Screen::BLACK);
    Screen::print("  Total files:  ");
    printInt(totalFiles);
    Screen::print(" / ");
    printInt(FileSystem::MAX_FILES);
    Screen::print("\n");

    Screen::print("  Used space:   ");
    printInt(usedSpace);
    Screen::print(" bytes (");
    printInt(usedSpace / 1024);
    Screen::print(" KB)\n");

    Screen::print("  Free space:   ");
    printInt(freeSpace);
    Screen::print(" bytes (");
    printInt(freeSpace / 1024);
    Screen::print(" KB)\n");

    Screen::print("  Max file size:");
    Screen::print(" ");
    printInt(FileSystem::MAX_FILE_SIZE);
    Screen::print(" bytes (");
    printInt(FileSystem::MAX_FILE_SIZE / 1024);
    Screen::print(" KB)\n\n");
}

static void cmd_ls(const char *args) {
    (void) args;
    FileSystem::FileInfo files[64];
    int count = FileSystem::listFiles(files, 64);

    if (count == 0) {
        Screen::setColor(Screen::YELLOW, Screen::BLACK);
        Screen::print("\nNo files.\n\n");
        return;
    }

    Screen::setColor(Screen::LIGHT_CYAN, Screen::BLACK);
    Screen::print("\nFiles:\n");
    Screen::print("======\n");
    Screen::setColor(Screen::WHITE, Screen::BLACK);

    for (int i = 0; i < count; i++) {
        Screen::print("  ");
        Screen::setColor(Screen::LIGHT_GREEN, Screen::BLACK);
        Screen::print(files[i].name);
        Screen::setColor(Screen::WHITE, Screen::BLACK);
        Screen::print("\n");
    }
    Screen::print("\n");
}

static void cmd_cat(const char *args) {
    if (my_strlen(args) == 0) {
        Screen::setColor(Screen::RED, Screen::BLACK);
        Screen::print("\nUsage: cat <filename>\n\n");
        return;
    }

    char buffer[FileSystem::MAX_FILE_SIZE + 1];
    int size;

    if (FileSystem::read(args, buffer, FileSystem::MAX_FILE_SIZE, size)) {
        buffer[size] = '\0';
        Screen::setColor(Screen::WHITE, Screen::BLACK);
        Screen::print("\n");
        Screen::print(buffer);
        Screen::print("\n\n");
    } else {
        Screen::setColor(Screen::RED, Screen::BLACK);
        Screen::print("\nFile not found: ");
        Screen::print(args);
        Screen::print("\n\n");
    }
}

static void cmd_touch(const char *args) {
    if (my_strlen(args) == 0) {
        Screen::setColor(Screen::RED, Screen::BLACK);
        Screen::print("\nUsage: touch <filename>\n\n");
        return;
    }

    if (FileSystem::create(args, "", 0)) {
        Screen::setColor(Screen::LIGHT_GREEN, Screen::BLACK);
        Screen::print("\nFile created: ");
        Screen::print(args);
        Screen::print("\n\n");
    } else {
        Screen::setColor(Screen::RED, Screen::BLACK);
        Screen::print("\nFailed to create file.\n\n");
    }
}

static void cmd_write(const char *args) {

    if (my_strlen(args) == 0) {
        Screen::setColor(Screen::RED, Screen::BLACK);
        Screen::print("\nUsage: write <filename> <content>\n\n");
        return;
    }

    const char *space = my_strchr(args, ' ');
    if (!space) {
        Screen::setColor(Screen::RED, Screen::BLACK);
        Screen::print("\nUsage: write <filename> <content>\n\n");
        return;
    }

    char filename[32];
    int filenameLen = space - args;
    if (filenameLen >= 32)
        filenameLen = 31;
    my_strncpy(filename, args, filenameLen);
    filename[filenameLen] = '\0';

    const char *content = space + 1;

    if (FileSystem::create(filename, content, my_strlen(content))) {
        Screen::setColor(Screen::LIGHT_GREEN, Screen::BLACK);
        Screen::print("\nFile created: ");
        Screen::print(filename);
        Screen::print("\n\n");
    } else {
        Screen::setColor(Screen::RED, Screen::BLACK);
        Screen::print("\nFailed to create file.\n\n");
    }
}

static void cmd_rm(const char *args) {
    if (my_strlen(args) == 0) {
        Screen::setColor(Screen::RED, Screen::BLACK);
        Screen::print("\nUsage: rm <filename>\n\n");
        return;
    }

    if (FileSystem::remove(args)) {
        Screen::setColor(Screen::LIGHT_GREEN, Screen::BLACK);
        Screen::print("\nFile removed: ");
        Screen::print(args);
        Screen::print("\n\n");
    } else {
        Screen::setColor(Screen::RED, Screen::BLACK);
        Screen::print("\nFile not found: ");
        Screen::print(args);
        Screen::print("\n\n");
    }
}

static void cmd_security(const char *args) {

    if (my_strlen(args) == 0) {
        Screen::setColor(Screen::YELLOW, Screen::BLACK);
        Screen::print("\nUsage: security <command>\n");
        Screen::print("Commands:\n");
        Screen::print("  status              - Show security status\n");
        Screen::print("  load <file>         - Load signatures\n");
        Screen::print("  scan <file>         - Scan single file\n");
        Screen::print("  scanall             - Scan all files\n");
        Screen::print("  monitor start|stop  - Background monitor\n");
        Screen::print("  quarantine          - List quarantined files\n\n");
        return;
    }

    char subcmd[32];
    int i = 0;

    while (args[i] && args[i] != ' ' && i < 31) {
        subcmd[i] = args[i];
        i++;
    }
    subcmd[i] = '\0';

    while (args[i] == ' ')
        i++;

    const char *subargs = args + i;

    if (my_strcmp(subcmd, "status") == 0) {
        Security::SecurityStats stats;
        Security::getStats(stats);

        Screen::setColor(Screen::LIGHT_CYAN, Screen::BLACK);
        Screen::print("\n");
        Screen::print("=========================================\n");
        Screen::print("   CitraOS Security Status\n");
        Screen::print("=========================================\n\n");

        Screen::setColor(Screen::WHITE, Screen::BLACK);
        Screen::print("Engine Status:\n");
        Screen::print("  Status:      ");
        Screen::setColor(Security::isActive() ? Screen::LIGHT_GREEN : Screen::RED, Screen::BLACK);
        Screen::print(Security::isActive() ? "ACTIVE\n" : "INACTIVE\n");

        Screen::setColor(Screen::WHITE, Screen::BLACK);
        Screen::print("  Monitor:     ");
        Screen::setColor(Security::isMonitorActive() ? Screen::LIGHT_GREEN : Screen::YELLOW, Screen::BLACK);
        Screen::print(Security::isMonitorActive() ? "RUNNING\n" : "STOPPED\n");

        Screen::setColor(Screen::WHITE, Screen::BLACK);
        Screen::print("  Signatures:  ");
        printInt(stats.signaturesLoaded);
        Screen::print(" loaded\n\n");

        Screen::setColor(Screen::WHITE, Screen::BLACK);
        Screen::print("Scan Statistics:\n");
        Screen::print("  Files scanned:   ");
        printInt(stats.filesScanned);
        Screen::print("\n");
        Screen::print("  Threats found:   ");
        printInt(stats.threatsFound);
        Screen::print("\n");
        Screen::print("  Quarantined:     ");
        printInt(stats.quarantinedFiles);
        Screen::print("\n\n");

        int critical, high, medium, low;
        Security::getSeverityBreakdown(critical, high, medium, low);

        Screen::setColor(Screen::WHITE, Screen::BLACK);
        Screen::print("Threat Breakdown:\n");

        Screen::print("  CRITICAL:  ");
        Screen::setColor(Screen::RED, Screen::BLACK);
        printInt(critical);
        Screen::print("\n");

        Screen::setColor(Screen::WHITE, Screen::BLACK);
        Screen::print("  HIGH:      ");
        Screen::setColor(Screen::LIGHT_RED, Screen::BLACK);
        printInt(high);
        Screen::print("\n");

        Screen::setColor(Screen::WHITE, Screen::BLACK);
        Screen::print("  MEDIUM:    ");
        Screen::setColor(Screen::YELLOW, Screen::BLACK);
        printInt(medium);
        Screen::print("\n");

        Screen::setColor(Screen::WHITE, Screen::BLACK);
        Screen::print("  LOW:       ");
        Screen::setColor(Screen::LIGHT_GREEN, Screen::BLACK);
        printInt(low);
        Screen::print("\n\n");

        Security::ThreatRecord threats[3];
        int threatCount = Security::getRecentThreats(threats, 3);

        if (threatCount > 0) {
            Screen::setColor(Screen::YELLOW, Screen::BLACK);
            Screen::print("Recent Threats:\n");
            Screen::print("-----------------------------------------\n");

            for (int i = 0; i < threatCount; i++) {
                Screen::setColor(Screen::RED, Screen::BLACK);
                Screen::print("  [");

                switch (threats[i].severity) {
                case Security::SEVERITY_CRITICAL:
                    Screen::print("CRITICAL");
                    break;
                case Security::SEVERITY_HIGH:
                    Screen::print("HIGH");
                    break;
                case Security::SEVERITY_MEDIUM:
                    Screen::print("MEDIUM");
                    break;
                case Security::SEVERITY_LOW:
                    Screen::print("LOW");
                    break;
                }

                Screen::setColor(Screen::WHITE, Screen::BLACK);
                Screen::print("] ");
                Screen::print(threats[i].filename);
                Screen::print(" -> ");
                Screen::setColor(Screen::LIGHT_RED, Screen::BLACK);
                Screen::print(threats[i].threatName);
                Screen::setColor(Screen::WHITE, Screen::BLACK);
                Screen::print(" (");
                Screen::setColor(Screen::YELLOW, Screen::BLACK);
                Screen::print(threats[i].quarantined ? "quarantined" : "detected");
                Screen::setColor(Screen::WHITE, Screen::BLACK);
                Screen::print(")\n");
            }
            Screen::print("\n");
        }

        Screen::print("=========================================\n\n");
        return;
    }

    if (my_strcmp(subcmd, "load") == 0) {
        if (my_strlen(subargs) == 0) {
            Screen::setColor(Screen::RED, Screen::BLACK);
            Screen::print("\nUsage: security load <filename>\n\n");
            return;
        }

        Screen::setColor(Screen::YELLOW, Screen::BLACK);
        Screen::print("\nLoading signatures from ");
        Screen::print(subargs);
        Screen::print("...\n");

        if (Security::loadSignatures(subargs)) {
            Screen::setColor(Screen::LIGHT_GREEN, Screen::BLACK);
            Screen::print("Signatures loaded successfully!\n\n");
        } else {
            Screen::setColor(Screen::RED, Screen::BLACK);
            Screen::print("Failed to load signatures.\n\n");
        }
        return;
    }

    if (my_strcmp(subcmd, "scan") == 0) {
        if (my_strlen(subargs) == 0) {
            Screen::setColor(Screen::RED, Screen::BLACK);
            Screen::print("\nUsage: security scan <filename>\n\n");
            return;
        }

        Screen::setColor(Screen::YELLOW, Screen::BLACK);
        Screen::print("\nScanning ");
        Screen::print(subargs);
        Screen::print("...\n");

        Security::ScanResult result = Security::scanFile(subargs);

        if (result.isThreat) {
            Screen::setColor(Screen::RED, Screen::BLACK);
            Screen::print("[THREAT DETECTED] ");
            Screen::print(result.threatName);
            Screen::print("\n");
        } else {
            Screen::setColor(Screen::LIGHT_GREEN, Screen::BLACK);
            Screen::print("[CLEAN] No threats detected.\n\n");
        }
        return;
    }

    if (my_strcmp(subcmd, "scanall") == 0) {
        Screen::setColor(Screen::YELLOW, Screen::BLACK);
        Screen::print("\nScanning all files...\n");

        int threats = Security::scanAll();

        if (threats > 0) {
            Screen::setColor(Screen::RED, Screen::BLACK);
            Screen::print("Threats found: ");
            printInt(threats);
            Screen::print("\n\n");
        } else {
            Screen::setColor(Screen::LIGHT_GREEN, Screen::BLACK);
            Screen::print("All files clean!\n\n");
        }
        return;
    }

    if (my_strcmp(subcmd, "monitor") == 0) {
        if (my_strcmp(subargs, "start") == 0) {
            if (Security::startMonitor()) {
                Screen::setColor(Screen::LIGHT_GREEN, Screen::BLACK);
                Screen::print("\n[SECURITY] Background monitor started.\n\n");
            } else {
                Screen::setColor(Screen::RED, Screen::BLACK);
                Screen::print("\nFailed to start monitor. Load signatures first.\n\n");
            }
            return;
        }

        if (my_strcmp(subargs, "stop") == 0) {
            Security::stopMonitor();
            Screen::setColor(Screen::YELLOW, Screen::BLACK);
            Screen::print("\n[SECURITY] Background monitor stopped.\n\n");
            return;
        }

        Screen::setColor(Screen::RED, Screen::BLACK);
        Screen::print("\nUsage: security monitor <start|stop>\n\n");
        return;
    }

    if (my_strcmp(subcmd, "quarantine") == 0) {
        char files[16][32];
        int count = Security::listQuarantine(files, 16);

        if (count == 0) {
            Screen::setColor(Screen::LIGHT_GREEN, Screen::BLACK);
            Screen::print("\nQuarantine is empty.\n\n");
        } else {
            Screen::setColor(Screen::LIGHT_CYAN, Screen::BLACK);
            Screen::print("\nQuarantined Files:\n==================\n");
            for (int j = 0; j < count; j++) {
                Screen::setColor(Screen::RED, Screen::BLACK);
                Screen::print("  [QUARANTINE] ");
                Screen::print(files[j]);
                Screen::print("\n");
            }
            Screen::print("\n");
        }
        return;
    }

    Screen::setColor(Screen::RED, Screen::BLACK);
    Screen::print("\nUnknown security command: ");
    Screen::print(subcmd);
    Screen::print("\n\n");
}
static void cmd_reboot(const char *args) {
    (void) args;
    Screen::setColor(Screen::YELLOW, Screen::BLACK);
    Screen::print("\nRebooting...\n");

    asm volatile("outb %0, %1" : : "a"((uint8_t) 0xFE), "Nd"((uint16_t) 0x64));

    asm volatile("int $0x00");
}
