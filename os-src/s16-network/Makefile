CC      = gcc
LD      = ld
NASM    = nasm
CFLAGS  = -m32 -std=gnu11 -ffreestanding -fno-pic -fno-pie -fno-stack-protector \
          -mgeneral-regs-only -O2 -Wall -Wextra -nostdlib
LDFLAGS = -m elf_i386 -T linker.ld -z noexecstack --no-warn-rwx-segments -nostdlib

OBJS = boot.o arch.o kernel.o vga.o serial.o string.o printk.o gdt.o idt.o pic.o timer.o keyboard.o pmm.o vmm.o heap.o task.o switch.o syscall.o user.o elf.o ata.o fs.o file.o console.o pci.o rtl8139.o net.o tcp.o

all: kernel.elf

kernel.elf: $(OBJS) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

%.o: %.asm
	$(NASM) -f elf32 $< -o $@

UCFLAGS = -m32 -std=gnu11 -ffreestanding -fno-pic -fno-pie -fno-stack-protector -mgeneral-regs-only -O1 -Wall -nostdlib

user/%.o: user/%.c user/ulib.h
	$(CC) $(UCFLAGS) -c $< -o $@

user/crt0.o: user/crt0.asm
	$(NASM) -f elf32 $< -o $@

user/%.elf: user/%.o user/crt0.o user/user.ld
	$(LD) -m elf_i386 -T user/user.ld -z noexecstack --no-warn-rwx-segments -nostdlib -o $@ user/crt0.o $<

# user-mode networking: the guest is 10.0.2.15, the gateway 10.0.2.2. Add -object filter-dump to capture a pcap.
NET = -netdev user,id=n0,hostfwd=udp::5555-:7777 -device rtl8139,netdev=n0

PROGS = sh hello cat ls echo mkdir rm wc grep ping http
BINS  = $(addprefix rootfs/bin/,$(PROGS))

rootfs/bin/%: user/%.elf
	@mkdir -p rootfs/bin && cp $< $@

disk.img: $(BINS) $(shell find rootfs -type f) tools/mkfs.py
	python3 tools/mkfs.py disk.img rootfs

run: kernel.elf disk.img
	qemu-system-i386 -kernel kernel.elf -drive file=disk.img,format=raw,if=ide $(NET) -serial mon:stdio

# No window: everything you printk shows up in the terminal. Good for SSH, WSL, CI.
run-nox: kernel.elf disk.img
	qemu-system-i386 -kernel kernel.elf -drive file=disk.img,format=raw,if=ide $(NET) -display none -serial mon:stdio

debug: kernel.elf disk.img
	qemu-system-i386 -kernel kernel.elf -drive file=disk.img,format=raw,if=ide $(NET) -serial stdio -S -s

clean:
	rm -f disk.img *.o kernel.elf user/*.o user/*.elf $(BINS)

.PHONY: all run run-nox debug clean
