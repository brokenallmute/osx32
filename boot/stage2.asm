; Stage 2 bootloader
bits 16
org 0x7e00

KERNEL_ADDR equ 0x10000

start:
    mov [boot_drive], dl
    
    mov si, msg_stage2
    call print16
    
    ; Enable A20
    in al, 0x92
    or al, 2
    out 0x92, al
    
    ; Load kernel to 0x10000
    mov si, msg_kernel
    call print16
    
    mov ax, KERNEL_ADDR >> 4    ; ES = 0x1000
    mov es, ax
    xor bx, bx                  ; BX = 0, so ES:BX = 0x10000
    
    mov ah, 0x02
    mov al, 50                  ; 50 sectors = 25KB
    mov ch, 0                   ; Cylinder 0
    mov cl, 18                  ; Sector 18 (0-indexed LBA 17)
    mov dh, 0                   ; Head 0
    mov dl, [boot_drive]
    int 0x13
    jc error
    
    mov si, msg_ok
    call print16
    
    ; Enter protected mode
    cli
    lgdt [gdt_ptr]
    
    mov eax, cr0
    or al, 1
    mov cr0, eax
    
    jmp 0x08:pm_start

bits 32
pm_start:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x90000
    
    jmp KERNEL_ADDR

bits 16
print16:
    lodsb
    test al, al
    jz .done
    mov ah, 0x0e
    int 0x10
    jmp print16
.done:
    ret

error:
    mov si, msg_err
    call print16
.halt:
    hlt
    jmp .halt

; GDT
align 8
gdt_start:
    dq 0                        ; Null
gdt_code:
    dw 0xFFFF                   ; Limit low
    dw 0                        ; Base low
    db 0                        ; Base middle
    db 0x9A                     ; Access
    db 0xCF                     ; Flags + limit high
    db 0                        ; Base high
gdt_data:
    dw 0xFFFF
    dw 0
    db 0
    db 0x92
    db 0xCF
    db 0
gdt_end:

gdt_ptr:
    dw gdt_end - gdt_start - 1
    dd gdt_start

boot_drive: db 0
msg_stage2: db "Stage2 ", 0
msg_kernel: db "Kernel ", 0
msg_ok:     db "OK", 13, 10, 0
msg_err:    db "ERR", 0

times 8192 - ($ - $$) db 0
