CC      = gcc
LD      = ld
NASM    = nasm
CFLAGS  = -m32 -std=gnu11 -ffreestanding -fno-pic -fno-pie -fno-stack-protector \
          -mgeneral-regs-only -O2 -Wall -Wextra -nostdlib
LDFLAGS = -m elf_i386 -T linker.ld -z noexecstack --no-warn-rwx-segments -nostdlib

OBJS = boot.o arch.o kernel.o vga.o serial.o string.o printk.o gdt.o idt.o pic.o timer.o keyboard.o pmm.o vmm.o heap.o task.o switch.o syscall.o user.o blobs.o

all: kernel.elf

kernel.elf: $(OBJS) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

%.o: %.asm
	$(NASM) -f elf32 $< -o $@

user/%.bin: user/%.asm
	$(NASM) -f bin $< -o $@

blobs.o: blobs.asm user/hello.bin user/evil.bin

%.o: %.c $(wildcard *.h)
	$(CC) $(CFLAGS) -c $< -o $@

# Window plus serial mirrored into this terminal (Ctrl-A X quits the QEMU monitor mux)
run: kernel.elf
	qemu-system-i386 -kernel kernel.elf -serial stdio

# No window: everything you printk shows up in the terminal. Good for SSH, WSL, CI.
run-nox: kernel.elf
	qemu-system-i386 -kernel kernel.elf -display none -serial stdio

debug: kernel.elf
	qemu-system-i386 -kernel kernel.elf -serial stdio -S -s

clean:
	rm -f *.o kernel.elf user/*.bin

.PHONY: all run run-nox debug clean
