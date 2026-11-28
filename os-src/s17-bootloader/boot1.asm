; Stage 17, part 1: the 512-byte boot sector. Its only job is to load stage 2 and jump to it.
; BIOS loaded us at 0x7C00 and left the boot drive number in DL.
[bits 16]
[org 0x7C00]
STAGE2_SECTORS equ 4              ; stage 2 occupies LBA 1..4, loaded at 0x7E00 (right after us)

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti
    mov [drive], dl                ; keep the boot drive: we need it to read the kernel

    mov si, dap                    ; INT 13h AH=42h: extended read, addressed by LBA through a packet
    mov ah, 0x42
    int 0x13
    jc fail

    mov dl, [drive]                ; hand the drive number on
    jmp 0x0000:0x7E00

fail:
    mov si, msg_fail
.p: lodsb
    test al, al
    jz .h
    mov ah, 0x0E
    xor bx, bx
    int 0x10
    jmp .p
.h: hlt
    jmp .h

msg_fail: db "boot1: disk read error", 0
drive:    db 0

align 4
dap:                               ; disk address packet
    db 0x10, 0                     ; size, reserved
    dw STAGE2_SECTORS              ; sectors to read
    dw 0x7E00, 0x0000              ; buffer offset, segment
    dq 1                           ; starting LBA (sector 0 is us)

times 510 - ($ - $$) db 0
dw 0xAA55
