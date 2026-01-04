; Stage 1 bootloader - loads stage 2 from disk
bits 16
org 0x7c00

STAGE2_ADDR     equ 0x7e00
STAGE2_SECTORS  equ 16

start:
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7c00
    
    mov [boot_drive], dl
    
    mov si, msg_loading
    call print_string
    
    mov ah, 0x02
    mov al, STAGE2_SECTORS
    mov ch, 0
    mov cl, 2
    mov dh, 0
    mov dl, [boot_drive]
    mov bx, STAGE2_ADDR
    int 0x13
    jc disk_error
    
    jmp STAGE2_ADDR

disk_error:
    mov si, msg_error
    call print_string
    jmp halt

print_string:
    lodsb
    or al, al
    jz .done
    mov ah, 0x0e
    int 0x10
    jmp print_string
.done:
    ret

halt:
    cli
    hlt
    jmp halt

boot_drive: db 0
msg_loading: db "Loading...", 13, 10, 0
msg_error: db "Disk error", 0

times 510 - ($ - $$) db 0
dw 0xaa55
