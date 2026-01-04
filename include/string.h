#ifndef STRING_H
#define STRING_H

#include "types.h"

void *memset(void *dest, int val, size_t len);
void *memcpy(void *dest, const void *src, size_t len);
int memcmp(const void *a, const void *b, size_t len);
void *memmove(void *dest, const void *src, size_t len);

size_t strlen(const char *s);
char *strcpy(char *dest, const char *src);
char *strncpy(char *dest, const char *src, size_t n);
int strcmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, size_t n);
char *strchr(const char *s, int c);
char *strrchr(const char *s, int c);
char *strcat(char *dest, const char *src);
char *strncat(char *dest, const char *src, size_t n);
char *strstr(const char *haystack, const char *needle);

int atoi(const char *s);
void itoa(int value, char *buf, int base);
void utoa(u32 value, char *buf, int base);

int isspace(int c);
int isdigit(int c);
int isalpha(int c);
int isalnum(int c);
int toupper(int c);
int tolower(int c);

#endif
