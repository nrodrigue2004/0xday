CC      = gcc
LD      = ld
NASM    = nasm
CFLAGS  = -m32 -std=gnu11 -ffreestanding -fno-pic -fno-pie -fno-stack-protector \
          -mgeneral-regs-only -O2 -Wall -Wextra -nostdlib
LDFLAGS = -m elf_i386 -T linker.ld -z noexecstack --no-warn-rwx-segments -nostdlib

OBJS = boot.o arch.o kernel.o vga.o serial.o string.o printk.o gdt.o idt.o pic.o timer.o keyboard.o acpi.o smp.o work.o trampoline_blob.o

all: kernel.elf

kernel.elf: $(OBJS) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

# The trampoline is assembled as a raw binary (it runs at a fixed address) and linked in as data.
trampoline.bin: trampoline.asm
	$(NASM) -f bin $< -o $@

trampoline_blob.o: trampoline.bin
	objcopy -I binary -O elf32-i386 -B i386 $< $@

%.o: %.asm
	$(NASM) -f elf32 $< -o $@

%.o: %.c $(wildcard *.h)
	$(CC) $(CFLAGS) -c $< -o $@

# Window plus serial mirrored into this terminal (Ctrl-A X quits the QEMU monitor mux)
run: kernel.elf
	qemu-system-i386 -kernel kernel.elf -serial stdio -smp 4

# No window: everything you printk shows up in the terminal. Good for SSH, WSL, CI.
run-nox: kernel.elf
	qemu-system-i386 -kernel kernel.elf -display none -serial stdio -smp 4

debug: kernel.elf
	qemu-system-i386 -kernel kernel.elf -serial stdio -smp 4 -S -s

clean:
	rm -f *.o *.bin kernel.elf

.PHONY: all run run-nox debug clean
