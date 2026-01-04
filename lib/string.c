#include "string.h"

void *memset(void *dest, int val, size_t len) {
    u8 *d = dest;
    while (len--) *d++ = val;
    return dest;
}

void *memcpy(void *dest, const void *src, size_t len) {
    u8 *d = dest;
    const u8 *s = src;
    while (len--) *d++ = *s++;
    return dest;
}

int memcmp(const void *a, const void *b, size_t len) {
    const u8 *pa = a, *pb = b;
    while (len--) {
        if (*pa != *pb) return *pa - *pb;
        pa++; pb++;
    }
    return 0;
}

void *memmove(void *dest, const void *src, size_t len) {
    u8 *d = dest;
    const u8 *s = src;
    if (d < s) {
        while (len--) *d++ = *s++;
    } else {
        d += len; s += len;
        while (len--) *--d = *--s;
    }
    return dest;
}

size_t strlen(const char *s) {
    size_t len = 0;
    while (*s++) len++;
    return len;
}

char *strcpy(char *dest, const char *src) {
    char *d = dest;
    while ((*d++ = *src++));
    return dest;
}

char *strncpy(char *dest, const char *src, size_t n) {
    char *d = dest;
    while (n && (*d++ = *src++)) n--;
    while (n--) *d++ = 0;
    return dest;
}

int strcmp(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *(u8*)a - *(u8*)b;
}

int strncmp(const char *a, const char *b, size_t n) {
    while (n && *a && *a == *b) { a++; b++; n--; }
    return n ? *(u8*)a - *(u8*)b : 0;
}

char *strchr(const char *s, int c) {
    while (*s) {
        if (*s == c) return (char*)s;
        s++;
    }
    return c ? NULL : (char*)s;
}

char *strrchr(const char *s, int c) {
    const char *last = NULL;
    while (*s) {
        if (*s == c) last = s;
        s++;
    }
    return (char*)(c ? last : s);
}

char *strcat(char *dest, const char *src) {
    char *d = dest + strlen(dest);
    while ((*d++ = *src++));
    return dest;
}

char *strncat(char *dest, const char *src, size_t n) {
    char *d = dest + strlen(dest);
    while (n-- && *src) *d++ = *src++;
    *d = 0;
    return dest;
}

char *strstr(const char *haystack, const char *needle) {
    if (!*needle) return (char*)haystack;
    
    size_t needle_len = strlen(needle);
    while (*haystack) {
        if (strncmp(haystack, needle, needle_len) == 0)
            return (char*)haystack;
        haystack++;
    }
    return NULL;
}

int atoi(const char *s) {
    int result = 0, sign = 1;
    while (isspace(*s)) s++;
    if (*s == '-') { sign = -1; s++; }
    else if (*s == '+') s++;
    while (isdigit(*s)) {
        result = result * 10 + (*s - '0');
        s++;
    }
    return result * sign;
}

void itoa(int value, char *buf, int base) {
    char *p = buf, *p1, tmp;
    unsigned int v;
    
    if (value < 0 && base == 10) {
        *p++ = '-';
        v = -value;
    } else {
        v = value;
    }
    
    char *start = p;
    do {
        int digit = v % base;
        *p++ = digit < 10 ? '0' + digit : 'a' + digit - 10;
        v /= base;
    } while (v);
    *p = 0;
    
    p1 = p - 1;
    while (start < p1) {
        tmp = *start;
        *start++ = *p1;
        *p1-- = tmp;
    }
}

void utoa(u32 value, char *buf, int base) {
    char *p = buf, *p1, tmp;
    char *start = p;
    
    do {
        int digit = value % base;
        *p++ = digit < 10 ? '0' + digit : 'a' + digit - 10;
        value /= base;
    } while (value);
    *p = 0;
    
    p1 = p - 1;
    while (start < p1) {
        tmp = *start;
        *start++ = *p1;
        *p1-- = tmp;
    }
}

int isspace(int c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
int isdigit(int c) { return c >= '0' && c <= '9'; }
int isalpha(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
int isalnum(int c) { return isalpha(c) || isdigit(c); }
int toupper(int c) { return (c >= 'a' && c <= 'z') ? c - 32 : c; }
int tolower(int c) { return (c >= 'A' && c <= 'Z') ? c + 32 : c; }
