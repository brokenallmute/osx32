#include "vga.h"
#include "io.h"
#include "string.h"
#include <stdarg.h>

#define SERIAL_PORT 0x3F8

static u16 *vga_buffer = (u16*)VGA_MEMORY;
static int cursor_x, cursor_y;
static u8 current_color;

static void serial_init(void) {
    outb(SERIAL_PORT + 1, 0x00);
    outb(SERIAL_PORT + 3, 0x80);
    outb(SERIAL_PORT + 0, 0x03);
    outb(SERIAL_PORT + 1, 0x00);
    outb(SERIAL_PORT + 3, 0x03);
    outb(SERIAL_PORT + 2, 0xC7);
    outb(SERIAL_PORT + 4, 0x0B);
}

static void serial_putchar(char c) {
    while (!(inb(SERIAL_PORT + 5) & 0x20));
    outb(SERIAL_PORT, c);
}

static inline u16 vga_entry(char c, u8 color) {
    return (u16)c | ((u16)color << 8);
}

void vga_init(void) {
    serial_init();
    current_color = (VGA_BLACK << 4) | VGA_LIGHT_GREY;
    vga_clear();
}

void vga_clear(void) {
    u16 blank = vga_entry(' ', current_color);
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        vga_buffer[i] = blank;
    }
    cursor_x = cursor_y = 0;
    vga_set_cursor(0, 0);
}

void vga_set_color(u8 fg, u8 bg) {
    current_color = (bg << 4) | fg;
}

void vga_set_cursor(int x, int y) {
    u16 pos = y * VGA_WIDTH + x;
    outb(0x3D4, 14);
    outb(0x3D5, pos >> 8);
    outb(0x3D4, 15);
    outb(0x3D5, pos & 0xFF);
}

void vga_scroll(void) {
    memmove(vga_buffer, vga_buffer + VGA_WIDTH, 
            VGA_WIDTH * (VGA_HEIGHT - 1) * 2);
    u16 blank = vga_entry(' ', current_color);
    for (int i = 0; i < VGA_WIDTH; i++) {
        vga_buffer[(VGA_HEIGHT - 1) * VGA_WIDTH + i] = blank;
    }
}

void vga_putchar(char c) {
    serial_putchar(c);
    
    if (c == '\n') {
        cursor_x = 0;
        cursor_y++;
    } else if (c == '\r') {
        cursor_x = 0;
    } else if (c == '\t') {
        cursor_x = (cursor_x + 8) & ~7;
    } else if (c == '\b') {
        if (cursor_x > 0) {
            cursor_x--;
            vga_buffer[cursor_y * VGA_WIDTH + cursor_x] = vga_entry(' ', current_color);
        }
    } else {
        vga_buffer[cursor_y * VGA_WIDTH + cursor_x] = vga_entry(c, current_color);
        cursor_x++;
    }
    
    if (cursor_x >= VGA_WIDTH) {
        cursor_x = 0;
        cursor_y++;
    }
    
    while (cursor_y >= VGA_HEIGHT) {
        vga_scroll();
        cursor_y--;
    }
    
    vga_set_cursor(cursor_x, cursor_y);
}

void vga_puts(const char *s) {
    while (*s) vga_putchar(*s++);
}

void vga_printf(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    
    char buf[32];
    
    while (*fmt) {
        if (*fmt != '%') {
            vga_putchar(*fmt++);
            continue;
        }
        
        fmt++;
        bool pad_zero = false;
        int width = 0;
        
        if (*fmt == '0') {
            pad_zero = true;
            fmt++;
        }
        
        while (isdigit(*fmt)) {
            width = width * 10 + (*fmt - '0');
            fmt++;
        }
        
        switch (*fmt) {
            case 'd':
            case 'i': {
                int val = va_arg(args, int);
                itoa(val, buf, 10);
                int len = strlen(buf);
                while (len < width) { vga_putchar(pad_zero ? '0' : ' '); width--; }
                vga_puts(buf);
                break;
            }
            case 'u': {
                u32 val = va_arg(args, u32);
                utoa(val, buf, 10);
                int len = strlen(buf);
                while (len < width) { vga_putchar(pad_zero ? '0' : ' '); width--; }
                vga_puts(buf);
                break;
            }
            case 'x':
            case 'X': {
                u32 val = va_arg(args, u32);
                utoa(val, buf, 16);
                int len = strlen(buf);
                while (len < width) { vga_putchar(pad_zero ? '0' : ' '); width--; }
                vga_puts(buf);
                break;
            }
            case 'p': {
                u32 val = va_arg(args, u32);
                vga_puts("0x");
                utoa(val, buf, 16);
                int len = strlen(buf);
                while (len < 8) { vga_putchar('0'); len++; }
                vga_puts(buf);
                break;
            }
            case 's': {
                const char *s = va_arg(args, const char*);
                if (!s) s = "(null)";
                vga_puts(s);
                break;
            }
            case 'c': {
                char c = va_arg(args, int);
                vga_putchar(c);
                break;
            }
            case '%':
                vga_putchar('%');
                break;
        }
        fmt++;
    }
    
    va_end(args);
}
