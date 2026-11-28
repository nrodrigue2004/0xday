CC      = gcc
LD      = ld
NASM    = nasm
CFLAGS  = -m32 -std=gnu11 -ffreestanding -fno-pic -fno-pie -fno-stack-protector \
          -mgeneral-regs-only -O2 -Wall -Wextra -nostdlib
HARDEN ?= 1
ifeq ($(HARDEN),1)
CFLAGS += -fstack-protector-strong -mstack-protector-guard=global
else
CFLAGS += -DNO_HARDEN
endif
LDFLAGS = -m elf_i386 -T linker.ld -z noexecstack --no-warn-rwx-segments -nostdlib

OBJS = boot.o arch.o kernel.o vga.o serial.o string.o printk.o gdt.o idt.o pic.o timer.o keyboard.o pmm.o vmm.o heap.o task.o switch.o syscall.o user.o elf.o ata.o fs.o file.o console.o harden.o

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

PROGS = sh hello cat ls echo mkdir rm wc grep attack fuzz elffuzz
BINS  = $(addprefix rootfs/bin/,$(PROGS))

rootfs/bin/%: user/%.elf
	@mkdir -p rootfs/bin && cp $< $@

disk.img: $(BINS) $(shell find rootfs -type f) tools/mkfs.py
	python3 tools/mkfs.py disk.img rootfs

run: kernel.elf disk.img
	qemu-system-i386 -kernel kernel.elf -drive file=disk.img,format=raw,if=ide -serial mon:stdio -cpu max

# No window: everything you printk shows up in the terminal. Good for SSH, WSL, CI.
run-nox: kernel.elf disk.img
	qemu-system-i386 -kernel kernel.elf -drive file=disk.img,format=raw,if=ide -display none -serial mon:stdio -cpu max

debug: kernel.elf disk.img
	qemu-system-i386 -kernel kernel.elf -drive file=disk.img,format=raw,if=ide -serial stdio -cpu max -S -s

clean:
	rm -f disk.img *.o kernel.elf user/*.o user/*.elf $(BINS)

.PHONY: all run run-nox debug clean
