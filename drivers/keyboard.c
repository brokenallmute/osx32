#include "keyboard.h"
#include "io.h"

static const char scancode_to_ascii[] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
    0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
    '*', 0, ' ', 0
};

static const char scancode_to_ascii_shift[] = {
    0, 27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
    '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
    0, '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
    '*', 0, ' ', 0
};

static bool shift_pressed = false;
static bool ctrl_pressed = false;

void keyboard_init(void) {
    while (inb(KB_STATUS_PORT) & 1)
        inb(KB_DATA_PORT);
}

bool keyboard_has_key(void) {
    return inb(KB_STATUS_PORT) & 1;
}

int keyboard_read_scancode(void) {
    while (!(inb(KB_STATUS_PORT) & 1));
    return inb(KB_DATA_PORT);
}

char keyboard_getchar(void) {
    while (1) {
        int scancode = keyboard_read_scancode();
        
        if (scancode == 0x2A || scancode == 0x36) {
            shift_pressed = true;
            continue;
        }
        if (scancode == 0xAA || scancode == 0xB6) {
            shift_pressed = false;
            continue;
        }
        if (scancode == 0x1D) {
            ctrl_pressed = true;
            continue;
        }
        if (scancode == 0x9D) {
            ctrl_pressed = false;
            continue;
        }
        
        if (scancode & KB_KEY_RELEASED)
            continue;
        
        if ((unsigned int)scancode >= sizeof(scancode_to_ascii))
            continue;
        
        char c;
        if (shift_pressed)
            c = scancode_to_ascii_shift[scancode];
        else
            c = scancode_to_ascii[scancode];
        
        if (ctrl_pressed && c >= 'a' && c <= 'z')
            c = c - 'a' + 1;
        
        if (c) return c;
    }
}
