# The kernel is the stage 6 kernel (it prints the memory map, so it proves the bootloader passed one).
# Any Multiboot kernel from this course works; point KDIR at another stage.
KDIR ?= ../s6-pmm

all: boot.img

kernel.elf: FORCE
	$(MAKE) -C $(KDIR) kernel.elf
	cp $(KDIR)/kernel.elf $@

kernel.bin: kernel.elf
	objcopy -O binary $< $@            # flat image of the loadable sections, from 1 MiB upward

sizes.inc: kernel.elf kernel.bin tools/mksizes.py
	python3 tools/mksizes.py kernel.elf kernel.bin > $@

boot1.bin: boot1.asm
	nasm -f bin $< -o $@

boot2.bin: boot2.asm sizes.inc
	nasm -f bin $< -o $@

# disk layout: LBA 0 boot1, LBA 1-4 stage 2, LBA 5.. kernel
boot.img: boot1.bin boot2.bin kernel.bin
	cat boot1.bin boot2.bin kernel.bin > $@
	truncate -s %512 $@
	@ls -l $@

run: boot.img
	qemu-system-i386 -drive format=raw,file=boot.img -serial stdio

run-nox: boot.img
	qemu-system-i386 -drive format=raw,file=boot.img -display none -serial mon:stdio

debug: boot.img
	qemu-system-i386 -drive format=raw,file=boot.img -serial stdio -S -s -d int,cpu_reset -no-reboot -D qemu.log

clean:
	rm -f *.bin *.elf sizes.inc boot.img qemu.log
	$(MAKE) -C $(KDIR) clean

FORCE:
.PHONY: all run run-nox debug clean FORCE
