; Stage 1: a 512-byte boot sector. The BIOS loads it to 0x7C00 in 16-bit real mode.
; Build: nasm -f bin boot.asm -o boot.bin     Run: qemu-system-i386 -drive format=raw,file=boot.bin
[bits 16]
[org 0x7C00]

start:
    cli
    xor ax, ax              ; segments to 0 so [org] math holds
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00          ; stack grows down from just below us
    sti

    mov si, msg
    call puts

hang:
    hlt                     ; sleep until an interrupt, then sleep again
    jmp hang

; puts: print the 0-terminated string at DS:SI using BIOS teletype (int 0x10, AH=0x0E)
puts:
    lodsb                   ; AL = [SI], SI++
    test al, al
    jz .done
    mov ah, 0x0E
    mov bx, 0x0007          ; page 0, light grey
    int 0x10
    jmp puts
.done:
    ret

msg: db "0xday os: stage 1 boot sector alive", 13, 10, 0

times 510 - ($ - $$) db 0   ; pad to 510 bytes
dw 0xAA55                   ; boot signature: the BIOS refuses sectors without it
