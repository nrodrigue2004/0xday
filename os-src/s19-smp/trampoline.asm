; Stage 19: the code every other CPU runs first. A SIPI makes a CPU start in 16-bit real mode at
; physical address vector*4096, so this block is copied to 0x8000 (vector 0x08) below 1 MiB and
; assembled as a flat binary with org 0x8000. It does the mode switch from stage 17, then calls C.
bits 16
org 0x8000
start:
    cli
    xor ax, ax
    mov ds, ax                   ; the CPU entered with cs=0x0800; make data addresses absolute
    lgdt [gdtr]
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    jmp dword 0x08:pm32

align 8
gdt:
    dq 0
    dq 0x00CF9A000000FFFF
    dq 0x00CF92000000FFFF
gdtr:
    dw $ - gdt - 1
    dd gdt

bits 32
pm32:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, [ap_stack]          ; the BSP wrote this CPU's stack here before sending the SIPI
    xor ebp, ebp
    call [ap_entry]
.hang:
    cli
    hlt
    jmp .hang

times 0xF00 - ($ - $$) db 0
ap_stack: dd 0                   ; 0x8F00
ap_entry: dd 0                   ; 0x8F04
