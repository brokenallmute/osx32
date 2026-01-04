#ifndef EXEC_H
#define EXEC_H

#include "types.h"

#define EXEC_MAGIC      0x4558  // 'EX'
#define EXEC_LOAD_ADDR  0x200000

struct exec_header {
    u16 magic;
    u16 version;
    u32 entry;
    u32 code_size;
    u32 data_size;
    u32 bss_size;
} PACKED;

typedef int (*program_entry_t)(int argc, char **argv);

int exec_validate(const void *data, size_t size);
int exec_load(const void *data, size_t size);
int exec_run(int argc, char **argv);
int exec_run_raw(u32 addr);

#endif
