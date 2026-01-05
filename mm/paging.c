#include "paging.h"
#include "vga.h"

static page_directory_t page_directory __attribute__((aligned(4096)));
static page_table_t first_page_table __attribute__((aligned(4096)));

void paging_init(void) {
    for (int i = 0; i < ENTRIES_PER_TABLE; i++)
        page_directory[i] = 0x0; 
    
    for (int i = 0; i < ENTRIES_PER_TABLE; i++) {
        first_page_table[i] = (i * PAGE_SIZE_BYTES) | PAGE_PRESENT | PAGE_WRITE;
    }
    
    page_directory[0] = ((u32)first_page_table) | PAGE_PRESENT | PAGE_WRITE;
    
    asm volatile ("mov %0, %%cr3" : : "r" (page_directory));
    
    paging_enable();
}

void paging_enable(void) {
    u32 cr0;
    asm volatile ("mov %%cr0, %0" : "=r" (cr0));
    cr0 |= 0x80000001;
    asm volatile ("mov %0, %%cr0" : : "r" (cr0));
}

void paging_disable(void) {
    u32 cr0;
    asm volatile ("mov %%cr0, %0" : "=r" (cr0));
    cr0 &= 0x7FFFFFFF; 
    asm volatile ("mov %0, %%cr0" : : "r" (cr0));
}

void map_page(u32 virtual_addr, u32 physical_addr, u32 flags) {
    u32 pd_index = virtual_addr >> 22; 
    u32 pt_index = (virtual_addr >> 12) & 0x3FF; 

    u32 page_table_addr = page_directory[pd_index] & 0xFFFFF000;
    
    if (!(page_directory[pd_index] & PAGE_PRESENT)) {
        // TODO
        return;
    }
    
    page_table_t *page_table = (page_table_t*)page_table_addr;
    (*page_table)[pt_index] = (physical_addr & 0xFFFFF000) | flags;
    
    asm volatile ("invlpg (%0)" : : "r" (virtual_addr) : "memory");
}