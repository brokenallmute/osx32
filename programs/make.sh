#!/bin/bash
clang -m32 -ffreestanding -fno-stack-protector -fno-pic -nostdlib -O2 -c libc/crt0.c -o libc/crt0.o
clang -m32 -ffreestanding -fno-stack-protector -fno-pic -nostdlib -O2 -c myapp.c -o myapp.o
ld.lld -m elf_i386 -T program.ld -nostdlib libc/crt0.o myapp.o -o myapp.elf
objcopy -O binary myapp.elf myapp.bin
./mkexec.sh myapp.bin myapp.exe