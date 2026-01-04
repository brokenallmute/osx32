#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "types.h"

#define KB_DATA_PORT    0x60
#define KB_STATUS_PORT  0x64
#define KB_CMD_PORT     0x64

#define KB_KEY_RELEASED 0x80

void keyboard_init(void);
char keyboard_getchar(void);
int keyboard_read_scancode(void);
bool keyboard_has_key(void);

#endif
