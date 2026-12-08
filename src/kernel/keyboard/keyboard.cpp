#include "keyboard.h"
#include "../screen/screen.h"

namespace Keyboard {

#define KB_DATA_PORT 0x60
#define KB_STATUS_PORT 0x64

static bool shiftPressed = false;

static const char scancode_to_ascii[] = {0,    0,   '1', '2', '3', '4', '5', '6', '7', '8', '9',  '0', '-', '=',  '\b',
                                         '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p',  '[', ']', '\n', 0,
                                         'a',  's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0,   '\\', 'z',
                                         'x',  'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,   '*',  0,   ' '};

static const int QUEUE_SIZE = 64;
static volatile uint8_t scancode_queue[QUEUE_SIZE];
static volatile int qhead = 0;
static volatile int qtail = 0;

static inline void push_scancode(uint8_t sc) {
    int next = (qhead + 1) % QUEUE_SIZE;
    if (next != qtail) {
        scancode_queue[qhead] = sc;
        qhead = next;
    }
}

static inline bool pop_scancode(uint8_t &sc) {
    if (qhead == qtail)
        return false;
    sc = scancode_queue[qtail];
    qtail = (qtail + 1) % QUEUE_SIZE;
    return true;
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    asm volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static bool keyboard_has_data() {
    return (inb(KB_STATUS_PORT) & 0x01) != 0;
}

// static uint8_t read_scan_code() {
//     while (!keyboard_has_data()) {
//     }
//     return inb(KB_DATA_PORT);
// }

void init() {
    shiftPressed = false;
}

bool hasKey() {
    return keyboard_has_data();
}

char getChar() {
    while (true) {

        uint8_t sc;
        while (!pop_scancode(sc)) {

            asm volatile("hlt");
        }

        if (sc == 0x2A || sc == 0x36) {
            shiftPressed = true;
            continue;
        }

        if (sc == 0xAA || sc == 0xB6) {
            shiftPressed = false;
            continue;
        }

        if (sc >= 0x80)
            continue;

        if (sc < sizeof(scancode_to_ascii)) {
            char c = scancode_to_ascii[sc];
            if (c == 0)
                continue;

            if (shiftPressed) {

                if (c >= 'a' && c <= 'z') {
                    c = c - ('a' - 'A');
                } else {

                    switch (c) {
                    case '1':
                        c = '!';
                        break;
                    case '2':
                        c = '@';
                        break;
                    case '3':
                        c = '#';
                        break;
                    case '4':
                        c = '$';
                        break;
                    case '5':
                        c = '%';
                        break;
                    case '6':
                        c = '^';
                        break;
                    case '7':
                        c = '&';
                        break;
                    case '8':
                        c = '*';
                        break;
                    case '9':
                        c = '(';
                        break;
                    case '0':
                        c = ')';
                        break;
                    case '-':
                        c = '_';
                        break;
                    case '=':
                        c = '+';
                        break;
                    case '[':
                        c = '{';
                        break;
                    case ']':
                        c = '}';
                        break;
                    case '\\':
                        c = '|';
                        break;
                    case ';':
                        c = ':';
                        break;
                    case '\'':
                        c = '"';
                        break;
                    case ',':
                        c = '<';
                        break;
                    case '.':
                        c = '>';
                        break;
                    case '/':
                        c = '?';
                        break;
                    case '`':
                        c = '~';
                        break;
                    }
                }
            }

            return c;
        }
    }
}

void readLine(char *buffer, int maxLen) {
    int pos = 0;
    buffer[0] = '\0';

    while (true) {
        char c = getChar();

        if (c == '\n') {
            buffer[pos] = '\0';
            Screen::print("\n");
            return;
        }

        if (c == '\b') {
            if (pos > 0) {
                pos--;
                Screen::print("\b \b");
            }
            continue;
        }

        if (pos < maxLen - 1 && c >= 32 && c <= 126) {
            buffer[pos++] = c;
            char tmp[2] = {c, '\0'};
            Screen::print(tmp);
        }
    }
}

extern "C" void keyboard_irq_handler() {
    uint8_t sc = inb(0x60);
    push_scancode(sc);

    static const int BUF_SIZE = 64;
    static char buffer[BUF_SIZE];
    static int head = 0;

    buffer[head] = sc;
    head = (head + 1) % BUF_SIZE;
}

} // namespace Keyboard
