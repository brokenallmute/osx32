#include "types.h"
#include "vga.h"
#include "keyboard.h"
#include "idt.h"
#include "memory.h"
#include "ata.h"
#include "fat32.h"
#include "shell.h"
#include "paging.h"

static struct fat32_fs filesystem;
static struct shell_state shell;

void kernel_main(void) {
    vga_init();

    vga_set_color(VGA_WHITE, VGA_BLUE);
    vga_printf("OS32 Kernel v1.0\n");
    vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
    
    vga_printf("Initializing Paging... ");
    paging_init();
    vga_printf("OK\n");

    vga_printf("Initializing IDT... ");
    idt_init();
    vga_printf("OK\n");
    
    vga_printf("Initializing memory... ");
    memory_init();
    vga_printf("OK (%u KB)\n", memory_free() / 1024);
    
    vga_printf("Initializing keyboard... ");
    keyboard_init();
    vga_printf("OK\n");
    
    vga_printf("Scanning disks...\n");
    // ata_init(); Don`t work :(
    
    enable_interrupts();
    
    vga_printf("\n");
    
    shell_init(&shell, &filesystem);
    shell_run(&shell);
    
    vga_printf("System halted.\n");
    while (1) __asm__ volatile ("hlt");
}
