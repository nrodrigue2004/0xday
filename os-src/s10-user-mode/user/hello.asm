; A user-mode program. Flat binary, loaded at 0x40000000, talks to the kernel only through int 0x80.
bits 32
org 0x40000000

SYS_EXIT   equ 0
SYS_WRITE  equ 1
SYS_GETPID equ 2
SYS_SLEEP  equ 3

start:
    mov eax, SYS_WRITE
    mov ebx, 1                  ; fd 1 = console
    mov ecx, msg
    mov edx, msg_end - msg
    int 0x80

    mov eax, SYS_GETPID
    int 0x80                    ; pid comes back in eax
    add al, '0'
    mov [pid_digit], al
    mov eax, SYS_WRITE
    mov ebx, 1
    mov ecx, pidmsg
    mov edx, pidmsg_end - pidmsg
    int 0x80

    mov eax, SYS_SLEEP
    mov ebx, 50                 ; 0.5 s
    int 0x80

    mov eax, SYS_EXIT
    mov ebx, 0
    int 0x80

msg:        db "hello from ring 3", 10
msg_end:
pidmsg:     db "my pid is "
pid_digit:  db "?", 10
pidmsg_end:
