#ifndef PAGING_H
#define PAGING_H

#include "types.h"

#define PAGE_PRESENT    0x1
#define PAGE_WRITE      0x2
#define PAGE_USER       0x4
#define PAGE_WRITETHROUGH 0x8
#define PAGE_NOT_CACHEABLE 0x10
#define PAGE_ACCESSED   0x20
#define PAGE_DIRTY      0x40
#define PAGE_SIZE       0x80

#define PAGE_SIZE_BYTES 4096
#define ENTRIES_PER_TABLE 1024

typedef u32 page_table_t[ENTRIES_PER_TABLE] __attribute__((aligned(4096)));
typedef u32 page_directory_t[ENTRIES_PER_TABLE] __attribute__((aligned(4096)));

void paging_init(void);
void paging_enable(void);
void paging_disable(void);
void map_page(u32 virtual_addr, u32 physical_addr, u32 flags);

#endif