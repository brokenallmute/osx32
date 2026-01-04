#ifndef MEMORY_H
#define MEMORY_H

#include "types.h"

#define HEAP_START  0x100000
#define HEAP_END    0x500000

void memory_init(void);
void *kmalloc(size_t size);
void *kcalloc(size_t count, size_t size);
void *krealloc(void *ptr, size_t size);
void kfree(void *ptr);

size_t memory_used(void);
size_t memory_free(void);

bool memory_validate_ptr(void *ptr, size_t size);
bool memory_validate_user_ptr(void *ptr, size_t size);

void memory_dump(u32 addr, size_t len);
int memory_read(u32 addr, void *buffer, size_t len);
int memory_write(u32 addr, const void *buffer, size_t len);

#endif
