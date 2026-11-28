; A misbehaving user program. The kernel must survive it.
bits 32
org 0x40000000
start:
    mov dword [0x00100000], 0xDEADBEEF    ; write into kernel memory: not a user page -> #PF
    mov eax, 0                            ; never reached
    int 0x80
