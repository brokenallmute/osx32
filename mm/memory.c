#include "memory.h"
#include "string.h"
#include "vga.h"

#define BLOCK_MAGIC     0xDEADBEEF
#define BLOCK_FREE      0x00
#define BLOCK_USED      0x01
#define MIN_BLOCK_SIZE  32
#define ALIGN_UP(x, a)  (((x) + (a) - 1) & ~((a) - 1))

struct block_header {
    u32 magic;
    size_t size;
    u8 flags;
    struct block_header *next;
    struct block_header *prev;
};

static struct block_header *heap_start;
static struct block_header *free_list;
static size_t total_allocated;

void memory_init(void) {
    heap_start = (struct block_header*)HEAP_START;
    heap_start->magic = BLOCK_MAGIC;
    heap_start->size = HEAP_END - HEAP_START - sizeof(struct block_header);
    heap_start->flags = BLOCK_FREE;
    heap_start->next = NULL;
    heap_start->prev = NULL;
    
    free_list = heap_start;
    total_allocated = 0;
}

static struct block_header *find_free_block(size_t size) {
    struct block_header *block = free_list;
    struct block_header *best = NULL;
    
    while (block) {
        if (block->magic != BLOCK_MAGIC)
            return NULL;
        
        if (block->flags == BLOCK_FREE && block->size >= size) {
            if (!best || block->size < best->size)
                best = block;
        }
        block = block->next;
    }
    
    return best;
}

static void split_block(struct block_header *block, size_t size) {
    if (block->size < size + sizeof(struct block_header) + MIN_BLOCK_SIZE)
        return;
    
    struct block_header *new_block = (struct block_header*)
        ((u8*)block + sizeof(struct block_header) + size);
    
    new_block->magic = BLOCK_MAGIC;
    new_block->size = block->size - size - sizeof(struct block_header);
    new_block->flags = BLOCK_FREE;
    new_block->next = block->next;
    new_block->prev = block;
    
    if (block->next)
        block->next->prev = new_block;
    
    block->next = new_block;
    block->size = size;
}

static void merge_blocks(struct block_header *block) {
    if (block->next && block->next->flags == BLOCK_FREE) {
        block->size += sizeof(struct block_header) + block->next->size;
        block->next = block->next->next;
        if (block->next)
            block->next->prev = block;
    }
    
    if (block->prev && block->prev->flags == BLOCK_FREE) {
        block->prev->size += sizeof(struct block_header) + block->size;
        block->prev->next = block->next;
        if (block->next)
            block->next->prev = block->prev;
    }
}

void *kmalloc(size_t size) {
    if (size == 0)
        return NULL;
    
    size = ALIGN_UP(size, 8);
    
    struct block_header *block = find_free_block(size);
    if (!block)
        return NULL;
    
    split_block(block, size);
    block->flags = BLOCK_USED;
    total_allocated += block->size;
    
    return (void*)((u8*)block + sizeof(struct block_header));
}

void *kcalloc(size_t count, size_t size) {
    if (count && size > (size_t)-1 / count)
        return NULL;
    
    size_t total = count * size;
    void *ptr = kmalloc(total);
    if (ptr)
        memset(ptr, 0, total);
    return ptr;
}

void *krealloc(void *ptr, size_t size) {
    if (!ptr)
        return kmalloc(size);
    
    if (size == 0) {
        kfree(ptr);
        return NULL;
    }
    
    struct block_header *block = (struct block_header*)
        ((u8*)ptr - sizeof(struct block_header));
    
    if (block->magic != BLOCK_MAGIC)
        return NULL;
    
    if (block->size >= size)
        return ptr;
    
    void *new_ptr = kmalloc(size);
    if (!new_ptr)
        return NULL;
    
    memcpy(new_ptr, ptr, block->size);
    kfree(ptr);
    
    return new_ptr;
}

void kfree(void *ptr) {
    if (!ptr)
        return;
    
    struct block_header *block = (struct block_header*)
        ((u8*)ptr - sizeof(struct block_header));
    
    if (block->magic != BLOCK_MAGIC)
        return;
    
    if (block->flags != BLOCK_USED)
        return;
    
    total_allocated -= block->size;
    block->flags = BLOCK_FREE;
    merge_blocks(block);
}

size_t memory_used(void) {
    return total_allocated;
}

size_t memory_free(void) {
    return HEAP_END - HEAP_START - total_allocated - sizeof(struct block_header);
}

bool memory_validate_ptr(void *ptr, size_t size) {
    u32 addr = (u32)ptr;
    u32 end = addr + size;
    
    if (end < addr)
        return false;
    
    if (addr < 0x1000)
        return false;
    
    if (addr < KERNEL_BASE)
        return false;
    
    return true;
}

bool memory_validate_user_ptr(void *ptr, size_t size) {
    u32 addr = (u32)ptr;
    u32 end = addr + size;
    
    if (end < addr)
        return false;
    
    if (addr >= HEAP_START && end <= HEAP_END)
        return true;
    
    return false;
}

void memory_dump(u32 addr, size_t len) {
    if (!memory_validate_ptr((void*)addr, len)) {
        vga_printf("Invalid address range\n");
        return;
    }
    
    u8 *ptr = (u8*)addr;
    
    for (size_t i = 0; i < len; i += 16) {
        vga_printf("%08x: ", addr + i);
        
        for (size_t j = 0; j < 16 && i + j < len; j++)
            vga_printf("%02x ", ptr[i + j]);
        
        for (size_t j = i + 16 > len ? len - i : 0; j < 16; j++)
            vga_printf("   ");
        
        vga_printf(" ");
        
        for (size_t j = 0; j < 16 && i + j < len; j++) {
            char c = ptr[i + j];
            vga_printf("%c", (c >= 32 && c < 127) ? c : '.');
        }
        
        vga_printf("\n");
    }
}

int memory_read(u32 addr, void *buffer, size_t len) {
    if (!memory_validate_ptr((void*)addr, len))
        return -1;
    
    if (!memory_validate_ptr(buffer, len))
        return -1;
    
    memcpy(buffer, (void*)addr, len);
    return len;
}

int memory_write(u32 addr, const void *buffer, size_t len) {
    if (addr < HEAP_START || addr + len > HEAP_END)
        return -1;
    
    if (!memory_validate_ptr((void*)buffer, len))
        return -1;
    
    memcpy((void*)addr, buffer, len);
    return len;
}
