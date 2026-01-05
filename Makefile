CC = clang
AS = nasm
LD = ld.lld

CFLAGS = -m32 -ffreestanding -fno-stack-protector -fno-pic -fno-pie \
         -mno-sse -mno-sse2 -mno-mmx -mno-80387 \
         -nostdlib -nostdinc -fno-builtin \
         -Wall -Wextra -O2 -Iinclude

LDFLAGS = -m elf_i386 -T kernel/linker.ld --oformat binary -nostdlib

BOOT_SRCS = $(wildcard boot/*.asm)
KERNEL_C_SRCS = $(wildcard kernel/*.c) $(wildcard drivers/*.c) \
                $(wildcard fs/*.c) $(wildcard shell/*.c) $(wildcard lib/*.c) \
				$(wildcard mm/*.c)
KERNEL_ASM_SRCS = $(wildcard kernel/*.asm)

KERNEL_C_OBJS = $(KERNEL_C_SRCS:.c=.o)
KERNEL_ASM_OBJS = kernel/entry.o $(filter-out kernel/entry.o,$(KERNEL_ASM_SRCS:.asm=.o))
KERNEL_OBJS = $(KERNEL_C_OBJS) $(KERNEL_ASM_OBJS)

BOOT1 = build/stage1.bin
BOOT2 = build/stage2.bin
KERNEL = build/kernel.bin
IMAGE = build/os32.img

.PHONY: all clean run debug

all: $(IMAGE)

build:
	mkdir -p build

$(BOOT1): boot/stage1.asm | build
	$(AS) -f bin $< -o $@

$(BOOT2): boot/stage2.asm | build
	$(AS) -f bin $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.asm
	$(AS) -f elf32 $< -o $@

$(KERNEL): $(KERNEL_OBJS) | build
	$(LD) $(LDFLAGS) kernel/entry.o $(filter-out kernel/entry.o,$(KERNEL_OBJS)) -o $@

$(IMAGE): $(BOOT1) $(BOOT2) $(KERNEL) | build
	dd if=/dev/zero of=$@ bs=512 count=2880 2>/dev/null
	dd if=$(BOOT1) of=$@ bs=512 count=1 conv=notrunc 2>/dev/null
	dd if=$(BOOT2) of=$@ bs=512 seek=1 conv=notrunc 2>/dev/null
	dd if=$(KERNEL) of=$@ bs=512 seek=17 conv=notrunc 2>/dev/null

clean:
	rm -rf build
	find . -name "*.o" -delete

run: $(IMAGE)
	qemu-system-i386 -drive file=$(IMAGE),format=raw,if=ide \
	    -drive file=build/disk.img,format=raw,if=ide \
	    -m 32M

debug: $(IMAGE)
	qemu-system-i386 -drive file=$(IMAGE),format=raw,if=ide \
	    -drive file=build/disk.img,format=raw,if=ide \
	    -m 32M -d int,cpu_reset -no-reboot

disk:
	dd if=/dev/zero of=build/disk.img bs=1M count=32 2>/dev/null
