#include "shell.h"
#include "../filesystem/filesystem.h"
#include "../keyboard/keyboard.h"
#include "../memory/memory.h"
#include "../screen/screen.h"
#include "../security/security.h"
#include "../task/task.h"
#include "commands.cpp"

extern void serial_writestring(const char *str);

namespace Shell {

static int my_strcmp(const char *s1, const char *s2) {
    while (*s1 && (*s1 == *s2)) {
        s1++;
        s2++;
    }
    return *(unsigned char *) s1 - *(unsigned char *) s2;
}

static void parseInput(const char *input, char *command, char *args) {

    while (*input == ' ')
        input++;

    int i = 0;
    while (*input && *input != ' ' && i < 63) {
        command[i++] = *input++;
    }
    command[i] = '\0';

    while (*input == ' ')
        input++;

    i = 0;
    while (*input && i < 191) {
        args[i++] = *input++;
    }
    args[i] = '\0';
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

struct Command {
    const char *name;
    void (*handler)(const char *args);
};

static const Command commands[] = {
    {"help", cmd_help},       {"clear", cmd_clear},       {"echo", cmd_echo},
    {"meminfo", cmd_meminfo}, {"memtest", cmd_memtest},   {"ps", cmd_ps},
    {"kill", cmd_kill},       {"fsinfo", cmd_fsinfo},     {"ls", cmd_ls},
    {"cat", cmd_cat},         {"touch", cmd_touch},       {"write", cmd_write},
    {"rm", cmd_rm},           {"security", cmd_security}, {"reboot", cmd_reboot},
};

static const int numCommands = sizeof(commands) / sizeof(commands[0]);

void run() {
    Screen::clear();
    Screen::setColor(Screen::LIGHT_CYAN, Screen::BLACK);
    Screen::print("====================================\n");
    Screen::print("   CitraOS Shell v0.1\n");
    Screen::print("====================================\n");
    Screen::setColor(Screen::WHITE, Screen::BLACK);
    Screen::print("Type 'help' for available commands\n\n");

    // Serial marker for the QEMU smoke test. The prompt itself is VGA-only.
    serial_writestring("[CitraOS] shell ready\n");

    char input[256];
    char command[64];
    char args[192];

    while (true) {
        Screen::setColor(Screen::LIGHT_GREEN, Screen::BLACK);
        Screen::print("citra> ");
        Screen::setColor(Screen::WHITE, Screen::BLACK);

        Keyboard::readLine(input, sizeof(input));

        if (my_strlen(input) == 0) {
            continue;
        }

        parseInput(input, command, args);

        bool found = false;
        for (int i = 0; i < numCommands; i++) {
            if (my_strcmp(command, commands[i].name) == 0) {
                commands[i].handler(args);
                found = true;
                break;
            }
        }

        if (!found) {
            Screen::setColor(Screen::RED, Screen::BLACK);
            Screen::print("Unknown command: ");
            Screen::print(command);
            Screen::print("\n");
            Screen::setColor(Screen::YELLOW, Screen::BLACK);
            Screen::print("Type 'help' for available commands\n");
        }

        Task::dispatch();
    }
}

} // namespace Shell
