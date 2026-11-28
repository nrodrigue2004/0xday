; Stage 17, part 2: the bootloader proper (loaded at 0x7E00 by boot1).
;   1. ask the BIOS for the memory map (INT 15h, E820) and build a Multiboot info structure
;   2. enable the A20 line
;   3. load the kernel from disk into low memory with INT 13h
;   4. switch to 32-bit protected mode, copy the kernel to 1 MiB, clear its .bss
;   5. jump to the kernel entry with the Multiboot register convention (EAX = magic, EBX = info)
[bits 16]
[org 0x7E00]
%include "sizes.inc"               ; generated: KSIZE, KSECTORS, KLBA, KENTRY, KEND

MBI      equ 0x9000                ; Multiboot info struct (52 bytes)
MMAP     equ 0x9100                ; memory map entries, each: u32 size(=20) + 20 bytes from E820
LOADBUF  equ 0x10000               ; the kernel is read here first (real mode can only reach 1 MiB)

stage2:
    mov [drive], dl
    mov si, msg_hello
    call puts

    ; ---- 1. memory map ----
    mov di, MBI                    ; clear the info struct
    mov cx, 26
    xor ax, ax
    rep stosw
    xor ebx, ebx                   ; continuation value, 0 to start
    mov di, MMAP
    xor bp, bp                     ; entry count
.e820:
    mov dword [di], 20             ; multiboot "size" field: the 20 bytes that follow
    add di, 4
    mov eax, 0xE820
    mov edx, 0x534D4150            ; 'SMAP'
    mov ecx, 20
    int 0x15
    jc .e820done
    cmp eax, 0x534D4150
    jne .e820done
    inc bp
    add di, 20
    test ebx, ebx
    jnz .e820
.e820done:
    test bp, bp
    jz fail_mem
    movzx eax, bp
    imul eax, 24
    mov dword [MBI + 0], 1 << 6    ; flags: mmap_* fields are valid
    mov dword [MBI + 44], eax      ; mmap_length
    mov dword [MBI + 48], MMAP     ; mmap_addr

    ; ---- 2. A20 ----
    in al, 0x92                    ; "fast A20" through system control port A
    or al, 2
    and al, 0xFE                   ; bit 0 would reset the machine
    out 0x92, al

    ; ---- 3. read the kernel ----
    mov si, msg_load
    call puts
    mov dword [dap_lba], KLBA
    mov word [dap_seg], LOADBUF >> 4
    mov cx, KSECTORS
.read:
    mov ax, cx
    cmp ax, 64                     ; 64 sectors (32 KiB) per call
    jbe .go
    mov ax, 64
.go:
    mov [dap_cnt], ax
    push cx
    push ax
    mov si, dap
    mov dl, [drive]
    mov ah, 0x42
    int 0x13
    jc fail_disk
    mov al, '.'
    call putc
    pop ax
    pop cx
    sub cx, ax
    movzx edx, ax
    add [dap_lba], edx
    shl ax, 5                      ; sectors * 512 / 16 = paragraphs
    add [dap_seg], ax
    test cx, cx
    jnz .read
    mov si, msg_done
    call puts

    ; ---- 4. protected mode ----
    cli
    lgdt [gdtr]
    mov eax, cr0
    or eax, 1                      ; PE
    mov cr0, eax
    jmp 0x08:pmode                 ; far jump flushes the pipeline and loads cs

; ---- real-mode helpers ----
puts:
    lodsb
    test al, al
    jz .r
    call putc
    jmp puts
.r: ret
putc:
    mov ah, 0x0E
    xor bx, bx
    int 0x10
    ret

fail_disk:
    mov si, msg_disk
    jmp die
fail_mem:
    mov si, msg_mem
die:
    call puts
.h: hlt
    jmp .h

msg_hello: db "0xday bootloader", 13, 10, 0
msg_load:  db "loading kernel ", 0
msg_done:  db " ok", 13, 10, 0
msg_disk:  db "disk error", 0
msg_mem:   db "no memory map", 0
drive:     db 0

align 4
dap:
    db 0x10, 0
dap_cnt: dw 0
    dw 0                           ; offset
dap_seg: dw 0
dap_lba: dq 0

; ---- flat 4 GiB code and data segments ----
align 8
gdt:
    dq 0
    dq 0x00CF9A000000FFFF          ; 0x08: code, base 0, limit 4 GiB, ring 0, 32-bit
    dq 0x00CF92000000FFFF          ; 0x10: data
gdtr:
    dw gdt_end - gdt - 1
    dd gdt
gdt_end:

[bits 32]
pmode:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x90000
    cld

    mov esi, LOADBUF               ; ---- copy the kernel to its linked address ----
    mov edi, 0x100000
    mov ecx, (KSIZE + 3) / 4
    rep movsd

    mov edi, 0x100000 + ((KSIZE + 3) & ~3)      ; ---- zero .bss (not stored in the file) ----
    mov ecx, (KEND - 0x100000 - ((KSIZE + 3) & ~3) + 3) / 4
    xor eax, eax
    rep stosd

    mov eax, 0x2BADB002            ; ---- 5. Multiboot hand-off ----
    mov ebx, MBI
    mov edx, KENTRY
    jmp edx

times (4 * 512) - ($ - $$) db 0    ; stage 2 must fit exactly the sectors boot1 loads (4)
