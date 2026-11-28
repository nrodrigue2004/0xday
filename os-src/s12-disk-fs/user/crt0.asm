; Program entry: call main(), then exit with its return value.
bits 32
section .text._start
global _start
extern main
_start:
    call main
    mov ebx, eax
    xor eax, eax                ; SYS_EXIT = 0
    int 0x80
.hang:
    jmp .hang
