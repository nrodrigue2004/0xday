; Embeds the user ELF programs in the kernel image (until stage 12 gives us a disk).
section .rodata
global hello_start, hello_end, count_start, count_end, evil_start, evil_end
hello_start: incbin "user/hello.elf"
hello_end:
count_start: incbin "user/count.elf"
count_end:
evil_start:  incbin "user/evil.elf"
evil_end:
