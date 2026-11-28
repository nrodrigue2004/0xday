CC      = gcc
LD      = ld
NASM    = nasm
# Host gcc in 32-bit freestanding mode works on x86-64 Linux. On macOS/other, use i686-elf-gcc and i686-elf-ld.
CFLAGS  = -m32 -std=gnu11 -ffreestanding -fno-pic -fno-pie -fno-stack-protector \
          -mgeneral-regs-only -O2 -Wall -Wextra -nostdlib
LDFLAGS = -m elf_i386 -T linker.ld -z noexecstack --no-warn-rwx-segments -nostdlib

OBJS = boot.o kernel.o

all: kernel.elf

kernel.elf: $(OBJS) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

boot.o: boot.asm
	$(NASM) -f elf32 $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: kernel.elf
	qemu-system-i386 -kernel kernel.elf

# gdb: target remote :1234 / symbol-file kernel.elf / b kmain / c
debug: kernel.elf
	qemu-system-i386 -kernel kernel.elf -S -s

# sanity check: is it a valid Multiboot kernel?
check: kernel.elf
	grub-file --is-x86-multiboot kernel.elf && echo multiboot ok || readelf -h kernel.elf

clean:
	rm -f *.o kernel.elf

.PHONY: all run debug check clean
