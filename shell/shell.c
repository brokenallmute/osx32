#include "shell.h"
#include "vga.h"
#include "keyboard.h"
#include "string.h"
#include "memory.h"
#include "ata.h"
#include "exec.h"
#include "io.h"

static char cmd_buffer[MAX_CMD_LEN];
static int cmd_len;

static void readline(void) {
    cmd_len = 0;
    memset(cmd_buffer, 0, sizeof(cmd_buffer));
    
    while (1) {
        char c = keyboard_getchar();
        
        if (c == '\n') {
            vga_putchar('\n');
            return;
        }
        
        if (c == '\b') {
            if (cmd_len > 0) {
                cmd_len--;
                cmd_buffer[cmd_len] = 0;
                vga_putchar('\b');
            }
            continue;
        }
        
        if (c == 3) {
            cmd_len = 0;
            cmd_buffer[0] = 0;
            vga_printf("^C\n");
            return;
        }
        
        if (cmd_len < MAX_CMD_LEN - 1 && c >= 32) {
            cmd_buffer[cmd_len++] = c;
            vga_putchar(c);
        }
    }
}

static int parse_args(char *cmdline, char **argv, int max_args) {
    int argc = 0;
    char *p = cmdline;
    
    while (*p && argc < max_args) {
        while (*p && isspace(*p)) p++;
        if (!*p) break;
        
        argv[argc++] = p;
        
        while (*p && !isspace(*p)) p++;
        if (*p) *p++ = 0;
    }
    
    return argc;
}

static void cmd_help(void) {
    vga_printf("Commands:\n");
    vga_printf("  help            - Show this help\n");
    vga_printf("  clear           - Clear screen\n");
    vga_printf("  disks           - List available disks\n");
    vga_printf("  mount [n]       - Mount disk n\n");
    vga_printf("  format [n] [l]  - Format disk n with label l\n");
    vga_printf("  ls [path]       - List directory\n");
    vga_printf("  cd <path>       - Change directory\n");
    vga_printf("  cat <file>      - Show file contents\n");
    vga_printf("  mkdir <name>    - Create directory\n");
    vga_printf("  rm <file>       - Delete file\n");
    vga_printf("  write <f> <d>   - Write data to file\n");
    vga_printf("  dump <addr> [n] - Dump memory\n");
    vga_printf("  poke <a> <v>    - Write byte to memory\n");
    vga_printf("  peek <addr>     - Read byte from memory\n");
    vga_printf("  exec <addr>     - Execute code at address\n");
    vga_printf("  run <file>      - Run program from file\n");
    vga_printf("  mem             - Show memory info\n");
    vga_printf("  reboot          - Reboot system\n");
}

static void cmd_disks(void) {
    int count = ata_get_drive_count();
    if (count == 0) {
        vga_printf("No disks found\n");
        return;
    }
    
    for (int i = 0; i < count; i++) {
        struct ata_drive *d = ata_get_drive(i);
        if (d && d->present) {
            vga_printf("Disk %d: %s (%u MB)\n", i, d->model, d->size / 2048);
        }
    }
}

static void cmd_mount(struct shell_state *state, int argc, char **argv) {
    int drive = 0;
    if (argc > 1)
        drive = atoi(argv[1]);
    
    if (drive < 0 || drive >= ata_get_drive_count()) {
        vga_printf("Invalid disk\n");
        return;
    }
    
    u8 mbr[512];
    if (ata_read_sectors(drive, 0, 1, mbr) < 0) {
        vga_printf("Failed to read MBR\n");
        return;
    }
    
    u32 part_lba = *(u32*)(mbr + 0x1BE + 8);
    
    if (fat32_mount(state->fs, drive, part_lba) < 0) {
        if (fat32_mount(state->fs, drive, 0) < 0) {
            vga_printf("Mount failed\n");
            return;
        }
    }
    
    state->current_drive = drive;
    strcpy(state->current_path, "/");
    vga_printf("Mounted disk %d\n", drive);
}

static void cmd_format(struct shell_state *state, int argc, char **argv) {
    (void) state; /* UNUSED */
    if (argc < 2) {
        vga_printf("Usage: format <disk> [label]\n");
        return;
    }
    
    int drive = atoi(argv[1]);
    const char *label = argc > 2 ? argv[2] : "OS32";
    
    struct ata_drive *d = ata_get_drive(drive);
    if (!d || !d->present) {
        vga_printf("Invalid disk\n");
        return;
    }
    
    vga_printf("Format disk %d? (y/n) ", drive);
    char c = keyboard_getchar();
    vga_printf("%c\n", c);
    
    if (c != 'y' && c != 'Y')
        return;
    
    if (fat32_format(drive, 0, d->size, label) < 0) {
        vga_printf("Format failed\n");
        return;
    }
    
    vga_printf("Formatted successfully\n");
}

static void get_full_path(struct shell_state *state, const char *path, char *out) {
    if (path[0] == '/' && path[1] == 0) {
        strcpy(out, "/");
    } else if (path[0] == '/') {
        strncpy(out, path, MAX_PATH_LEN - 1);
    } else if (strcmp(path, ".") == 0) {
        strncpy(out, state->current_path, MAX_PATH_LEN - 1);
    } else {
        strncpy(out, state->current_path, MAX_PATH_LEN - 1);
        if (out[strlen(out) - 1] != '/')
            strcat(out, "/");
        strncat(out, path, MAX_PATH_LEN - strlen(out) - 1);
    }
}

static void cmd_ls(struct shell_state *state, int argc, char **argv) {
    if (!state->fs->mounted) {
        vga_printf("No disk mounted\n");
        return;
    }
    
    char path[MAX_PATH_LEN];
    get_full_path(state, argc > 1 ? argv[1] : ".", path);
    
    struct fat32_dir dir;
    if (fat32_opendir(state->fs, path, &dir) < 0) {
        vga_printf("Cannot open directory\n");
        return;
    }
    
    struct fat32_file file;
    while (fat32_readdir(&dir, &file) == 0) {
        if (file.attr & FAT32_ATTR_DIRECTORY)
            vga_printf("  [%s]\n", file.name);
        else
            vga_printf("  %s  %u\n", file.name, file.size);
    }
}

static void cmd_cd(struct shell_state *state, int argc, char **argv) {
    if (argc < 2) {
        strcpy(state->current_path, "/");
        return;
    }
    
    char path[MAX_PATH_LEN];
    get_full_path(state, argv[1], path);
    
    struct fat32_file file;
    if (fat32_open(state->fs, path, &file) < 0) {
        vga_printf("Directory not found\n");
        return;
    }
    
    if (!(file.attr & FAT32_ATTR_DIRECTORY)) {
        vga_printf("Not a directory\n");
        return;
    }
    
    strncpy(state->current_path, path, MAX_PATH_LEN - 1);
}

static void cmd_cat(struct shell_state *state, int argc, char **argv) {
    if (argc < 2) {
        vga_printf("Usage: cat <file>\n");
        return;
    }
    
    char path[MAX_PATH_LEN];
    get_full_path(state, argv[1], path);
    
    struct fat32_file file;
    if (fat32_open(state->fs, path, &file) < 0) {
        vga_printf("File not found\n");
        return;
    }
    
    char buffer[513];
    int n;
    while ((n = fat32_read(&file, buffer, 512)) > 0) {
        buffer[n] = 0;
        vga_printf("%s", buffer);
    }
    vga_printf("\n");
    
    fat32_close(&file);
}

static void cmd_mkdir(struct shell_state *state, int argc, char **argv) {
    if (argc < 2) {
        vga_printf("Usage: mkdir <name>\n");
        return;
    }
    
    char path[MAX_PATH_LEN];
    get_full_path(state, argv[1], path);
    
    if (fat32_mkdir(state->fs, path) < 0)
        vga_printf("Failed to create directory\n");
}

static void cmd_rm(struct shell_state *state, int argc, char **argv) {
    if (argc < 2) {
        vga_printf("Usage: rm <file>\n");
        return;
    }
    
    char path[MAX_PATH_LEN];
    get_full_path(state, argv[1], path);
    
    if (fat32_delete(state->fs, path) < 0)
        vga_printf("Failed to delete\n");
}

static void cmd_write(struct shell_state *state, int argc, char **argv) {
    if (argc < 3) {
        vga_printf("Usage: write <file> <data>\n");
        return;
    }
    
    char path[MAX_PATH_LEN];
    get_full_path(state, argv[1], path);
    
    if (fat32_create(state->fs, path, 0) < 0) {
        struct fat32_file check;
        if (fat32_open(state->fs, path, &check) < 0) {
            vga_printf("Failed to create file\n");
            return;
        }
    }
    
    struct fat32_file file;
    if (fat32_open(state->fs, path, &file) < 0) {
        vga_printf("Failed to open file\n");
        return;
    }
    
    size_t len = strlen(argv[2]);
    if (fat32_write(&file, argv[2], len) < 0)
        vga_printf("Write failed\n");
    
    fat32_close(&file);
}

static u32 parse_hex(const char *s) {
    u32 val = 0;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
        s += 2;
    
    while (*s) {
        val <<= 4;
        if (*s >= '0' && *s <= '9')
            val |= *s - '0';
        else if (*s >= 'a' && *s <= 'f')
            val |= *s - 'a' + 10;
        else if (*s >= 'A' && *s <= 'F')
            val |= *s - 'A' + 10;
        else
            break;
        s++;
    }
    return val;
}

static void cmd_dump(int argc, char **argv) {
    if (argc < 2) {
        vga_printf("Usage: dump <addr> [len]\n");
        return;
    }
    
    u32 addr = parse_hex(argv[1]);
    size_t len = argc > 2 ? parse_hex(argv[2]) : 256;
    
    if (len > 4096) len = 4096;
    
    memory_dump(addr, len);
}

static void cmd_poke(int argc, char **argv) {
    if (argc < 3) {
        vga_printf("Usage: poke <addr> <value>\n");
        return;
    }
    
    u32 addr = parse_hex(argv[1]);
    u8 val = parse_hex(argv[2]);
    
    if (memory_write(addr, &val, 1) < 0)
        vga_printf("Write failed\n");
}

static void cmd_peek(int argc, char **argv) {
    if (argc < 2) {
        vga_printf("Usage: peek <addr>\n");
        return;
    }
    
    u32 addr = parse_hex(argv[1]);
    u8 val;
    
    if (memory_read(addr, &val, 1) < 0)
        vga_printf("Read failed\n");
    else
        vga_printf("%02x\n", val);
}

static void cmd_exec(int argc, char **argv) {
    if (argc < 2) {
        vga_printf("Usage: exec <addr>\n");
        return;
    }
    
    u32 addr = parse_hex(argv[1]);
    exec_run_raw(addr);
}

static void cmd_run(struct shell_state *state, int argc, char **argv) {
    if (argc < 2) {
        vga_printf("Usage: run <file> [args...]\n");
        return;
    }
    
    char path[MAX_PATH_LEN];
    get_full_path(state, argv[1], path);
    
    struct fat32_file file;
    if (fat32_open(state->fs, path, &file) < 0) {
        vga_printf("File not found\n");
        return;
    }
    
    void *buffer = kmalloc(file.size);
    if (!buffer) {
        vga_printf("Out of memory\n");
        return;
    }
    
    if (fat32_read(&file, buffer, file.size) < 0) {
        vga_printf("Read failed\n");
        kfree(buffer);
        return;
    }
    
    fat32_close(&file);
    
    if (exec_load(buffer, file.size) < 0) {
        vga_printf("Invalid program format\n");
        kfree(buffer);
        return;
    }
    
    kfree(buffer);
    
    int result = exec_run(argc - 1, argv + 1);
    vga_printf("Exit code: %d\n", result);
}

static void cmd_mem(void) {
    vga_printf("Used: %u KB\n", memory_used() / 1024);
    vga_printf("Free: %u KB\n", memory_free() / 1024);
}

static void cmd_reboot(void) {
    vga_printf("Rebooting...\n");
    
    u8 good = 0x02;
    while (good & 0x02)
        good = inb(0x64);
    outb(0x64, 0xFE);
    
    while (1) __asm__ volatile ("hlt");
}

void shell_init(struct shell_state *state, struct fat32_fs *fs) {
    state->fs = fs;
    state->current_drive = -1;
    strcpy(state->current_path, "/");
    state->running = true;
}

int shell_execute(struct shell_state *state, const char *cmdline) {
    char line[MAX_CMD_LEN];
    strncpy(line, cmdline, MAX_CMD_LEN - 1);
    line[MAX_CMD_LEN - 1] = 0;
    
    char *argv[MAX_ARGS];
    int argc = parse_args(line, argv, MAX_ARGS);
    
    if (argc == 0)
        return 0;
    
    if (strcmp(argv[0], "help") == 0)
        cmd_help();
    else if (strcmp(argv[0], "clear") == 0)
        vga_clear();
    else if (strcmp(argv[0], "disks") == 0)
        cmd_disks();
    else if (strcmp(argv[0], "mount") == 0)
        cmd_mount(state, argc, argv);
    else if (strcmp(argv[0], "format") == 0)
        cmd_format(state, argc, argv);
    else if (strcmp(argv[0], "ls") == 0)
        cmd_ls(state, argc, argv);
    else if (strcmp(argv[0], "dir") == 0)
        cmd_ls(state, argc, argv);
    else if (strcmp(argv[0], "cd") == 0)
        cmd_cd(state, argc, argv);
    else if (strcmp(argv[0], "cat") == 0)
        cmd_cat(state, argc, argv);
    else if (strcmp(argv[0], "mkdir") == 0)
        cmd_mkdir(state, argc, argv);
    else if (strcmp(argv[0], "rm") == 0)
        cmd_rm(state, argc, argv);
    else if (strcmp(argv[0], "write") == 0)
        cmd_write(state, argc, argv);
    else if (strcmp(argv[0], "dump") == 0)
        cmd_dump(argc, argv);
    else if (strcmp(argv[0], "poke") == 0)
        cmd_poke(argc, argv);
    else if (strcmp(argv[0], "peek") == 0)
        cmd_peek(argc, argv);
    else if (strcmp(argv[0], "exec") == 0)
        cmd_exec(argc, argv);
    else if (strcmp(argv[0], "run") == 0)
        cmd_run(state, argc, argv);
    else if (strcmp(argv[0], "mem") == 0)
        cmd_mem();
    else if (strcmp(argv[0], "reboot") == 0)
        cmd_reboot();
    else if (strcmp(argv[0], "exit") == 0)
        state->running = false;
    else
        vga_printf("Unknown command: %s\n", argv[0]);
    
    return 0;
}

void shell_run(struct shell_state *state) {
    vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
    vga_printf("OS loaded. Type 'help' for commands.\n\n");
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
    
    while (state->running) {
        vga_printf("%s> ", state->current_path);
        
        readline();
        
        if (cmd_len > 0)
            shell_execute(state, cmd_buffer);
    }
}