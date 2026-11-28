CC = gcc
LD = ld
NASM = nasm
# -mno-red-zone is mandatory in a kernel: the SysV ABI lets leaf functions use 128 bytes BELOW rsp,
# and an interrupt would overwrite them. -mgeneral-regs-only keeps SSE out of the kernel.
CFLAGS = -m64 -std=gnu11 -ffreestanding -fno-pic -fno-pie -fno-stack-protector -mno-red-zone -mgeneral-regs-only -O2 -Wall -Wextra -nostdlib
OBJS = boot64.o isr64.o kernel64.o vga.o serial.o string.o printk.o idt64.o

all: kernel.elf

# QEMU's -kernel and GRUB's Multiboot 1 want an ELF32 file even for a 64-bit kernel; the 32-bit
# entry stub is all they execute. objcopy re-wraps the same bytes in a 32-bit ELF container.
kernel64.elf: $(OBJS) linker.ld
	$(LD) -m elf_x86_64 -T linker.ld -z max-page-size=0x1000 -z noexecstack --no-warn-rwx-segments -nostdlib -o $@ $(OBJS)

kernel.elf: kernel64.elf
	objcopy -O elf32-i386 $< $@

%.o: %.asm
	$(NASM) -f elf64 $< -o $@

%.o: %.c $(wildcard *.h)
	$(CC) $(CFLAGS) -c $< -o $@

run: kernel.elf
	qemu-system-x86_64 -kernel kernel.elf -serial stdio -no-reboot

run-nox: kernel.elf
	qemu-system-x86_64 -kernel kernel.elf -display none -serial mon:stdio -no-reboot

debug: kernel.elf
	qemu-system-x86_64 -kernel kernel.elf -serial stdio -no-reboot -d int,cpu_reset -D qemu.log

clean:
	rm -f *.o kernel64.elf kernel.elf qemu.log
	$(MAKE) -C uefi clean

.PHONY: all run run-nox debug clean
