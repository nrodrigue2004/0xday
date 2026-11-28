; Embeds the user programs in the kernel image.
section .rodata
global hello_start, hello_end, evil_start, evil_end
hello_start: incbin "user/hello.bin"
hello_end:
evil_start:  incbin "user/evil.bin"
evil_end:
