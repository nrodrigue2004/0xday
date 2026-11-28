; Stage 18: from Multiboot's 32-bit protected mode to 64-bit long mode.
; The loader (QEMU -kernel or GRUB) enters _start in 32-bit mode with paging off. Long mode needs:
;   PAE on  ->  page tables (PML4) built  ->  EFER.LME set  ->  paging on  ->  a 64-bit code segment  ->  far jump
MB_MAGIC equ 0x1BADB002
MB_FLAGS equ 2
MB_CHECK equ -(MB_MAGIC + MB_FLAGS)

section .multiboot
align 4
    dd MB_MAGIC, MB_FLAGS, MB_CHECK

section .bss
align 4096
pml4:  resb 4096
pdpt:  resb 4096
pd:    resb 4096                 ; one page directory of 512 x 2 MiB pages = identity map of the first 1 GiB
stack_bottom: resb 16384
stack_top:
mb_magic: resd 1
mb_info:  resd 1

section .rodata
align 8
gdt64:
    dq 0
    dq 0x00AF9A000000FFFF        ; 0x08: 64-bit code: L=1 (long mode), D=0, present, ring 0
    dq 0x00CF92000000FFFF        ; 0x10: data
gdt64_ptr:
    dw $ - gdt64 - 1
    dq gdt64
msg_nolm: db "This CPU has no 64-bit mode.", 0

section .text
bits 32
global _start
extern kmain64
_start:
    mov esp, stack_top
    mov [mb_magic], eax
    mov [mb_info], ebx

    ; Is long mode available? CPUID leaf 0x80000001, EDX bit 29.
    mov eax, 0x80000000
    cpuid
    cmp eax, 0x80000001
    jb .nolm
    mov eax, 0x80000001
    cpuid
    test edx, 1 << 29
    jz .nolm

    ; Page tables: PML4[0] -> PDPT[0] -> PD, and PD maps 512 x 2 MiB (flags: present, writable, PS)
    mov eax, pdpt
    or eax, 3
    mov [pml4], eax
    mov eax, pd
    or eax, 3
    mov [pdpt], eax
    xor ecx, ecx
.fill:
    mov eax, ecx
    shl eax, 21                  ; i * 2 MiB
    or eax, 0x83
    mov [pd + ecx * 8], eax
    inc ecx
    cmp ecx, 512
    jne .fill

    mov eax, cr4
    or eax, 1 << 5               ; PAE
    mov cr4, eax
    mov eax, pml4
    mov cr3, eax
    mov ecx, 0xC0000080          ; EFER MSR
    rdmsr
    or eax, (1 << 8) | (1 << 11) ; LME (long mode enable) and NXE (no-execute enable)
    wrmsr
    mov eax, cr0
    or eax, 1 << 31              ; PG: with LME set this activates long mode (compatibility sub-mode)
    mov cr0, eax
    lgdt [gdt64_ptr]
    jmp 0x08:long_entry          ; load a 64-bit code segment: now truly in 64-bit mode

.nolm:
    mov esi, msg_nolm
    mov edi, 0xB8000
.p: lodsb
    test al, al
    jz .h
    mov ah, 0x4F
    mov [edi], ax
    add edi, 2
    jmp .p
.h: hlt
    jmp .h

bits 64
long_entry:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov rsp, stack_top
    mov edi, [mb_magic]          ; first two C arguments (System V x86-64: rdi, rsi)
    mov esi, [mb_info]
    call kmain64
.hang:
    cli
    hlt
    jmp .hang
