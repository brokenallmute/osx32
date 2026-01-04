#include "exec.h"
#include "memory.h"
#include "string.h"
#include "vga.h"

static u32 loaded_entry = 0;
static u32 loaded_size = 0;

int exec_validate(const void *data, size_t size) {
    if (!data || size < sizeof(struct exec_header))
        return -1;
    
    const struct exec_header *hdr = data;
    
    if (hdr->magic != EXEC_MAGIC)
        return -1;
    
    if (hdr->version != 1)
        return -1;
    
    u32 total = hdr->code_size + hdr->data_size + hdr->bss_size;
    if (total > 0x100000)
        return -1;
    
    if (size < sizeof(struct exec_header) + hdr->code_size + hdr->data_size)
        return -1;
    
    if (hdr->entry >= hdr->code_size)
        return -1;
    
    return 0;
}

int exec_load(const void *data, size_t size) {
    if (exec_validate(data, size) < 0)
        return -1;
    
    const struct exec_header *hdr = data;
    const u8 *src = (const u8*)data + sizeof(struct exec_header);
    u8 *dest = (u8*)EXEC_LOAD_ADDR;
    
    memcpy(dest, src, hdr->code_size + hdr->data_size);
    memset(dest + hdr->code_size + hdr->data_size, 0, hdr->bss_size);
    
    loaded_entry = EXEC_LOAD_ADDR + hdr->entry;
    loaded_size = hdr->code_size + hdr->data_size + hdr->bss_size;
    
    return 0;
}

int exec_run(int argc, char **argv) {
    if (!loaded_entry)
        return -1;
    
    if (loaded_entry < EXEC_LOAD_ADDR || 
        loaded_entry >= EXEC_LOAD_ADDR + loaded_size)
        return -1;
    
    program_entry_t entry = (program_entry_t)loaded_entry;
    return entry(argc, argv);
}

int exec_run_raw(u32 addr) {
    // Разрешаем выполнение в heap области и выше
    if (addr < HEAP_START) {
        vga_printf("Invalid address (below 0x%x)\n", HEAP_START);
        return -1;
    }
    
    void (*func)(void) = (void (*)(void))addr;
    func();
    return 0;
}