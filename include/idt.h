#ifndef IDT_H
#define IDT_H

#include "types.h"

struct idt_entry {
    u16 offset_low;
    u16 selector;
    u8 zero;
    u8 type_attr;
    u16 offset_high;
} PACKED;

struct idt_ptr {
    u16 limit;
    u32 base;
} PACKED;

struct regs {
    u32 ds;
    u32 edi, esi, ebp, esp, ebx, edx, ecx, eax;
    u32 int_no, err_code;
    u32 eip, cs, eflags, useresp, ss;
};

typedef void (*irq_handler_t)(struct regs *r);

void idt_init(void);
void irq_install_handler(int irq, irq_handler_t handler);
void irq_uninstall_handler(int irq);

void enable_interrupts(void);
void disable_interrupts(void);

#endif
