; Stage 2: entry stub. A Multiboot loader (GRUB, or QEMU's -kernel) puts us in 32-bit
; protected mode with paging off, then jumps to _start. We set up a stack and call C.
MB_MAGIC  equ 0x1BADB002
MB_FLAGS  equ 0                  ; no extra requests (memory map comes in stage 7)
MB_CHECK  equ -(MB_MAGIC + MB_FLAGS)

section .multiboot
align 4
    dd MB_MAGIC
    dd MB_FLAGS
    dd MB_CHECK

section .bss
align 16
stack_bottom:
    resb 16384                   ; 16 KiB kernel stack
stack_top:

section .text
global _start
extern kmain

_start:
    mov esp, stack_top           ; the loader gives us no valid stack
    push 0                       ; known EFLAGS: interrupts off, direction flag clear
    popf
    sub esp, 8                   ; pad so the stack is 16-byte aligned at the call (i386 SysV ABI)
    push ebx                     ; arg 2: pointer to the Multiboot info struct
    push eax                     ; arg 1: loader magic (0x2BADB002)
    call kmain
.hang:
    cli
    hlt
    jmp .hang
