; Program entry. The kernel leaves esp -> [argc][argv0][argv1]...[NULL]. Call main(argc, argv), then exit.
bits 32
section .text._start
global _start
extern main
_start:
    mov eax, [esp]
    lea ebx, [esp + 4]
    push ebx                    ; argv
    push eax                    ; argc
    call main
    mov ebx, eax
    xor eax, eax                ; SYS_EXIT
    int 0x80
.hang:
    jmp .hang
