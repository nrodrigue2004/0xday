all: boot.bin

boot.bin: boot.asm
	nasm -f bin $< -o $@

run: boot.bin
	qemu-system-i386 -drive format=raw,file=boot.bin

# GDB: qemu waits at the first instruction; in gdb: target remote :1234, set architecture i8086, b *0x7c00, c
debug: boot.bin
	qemu-system-i386 -drive format=raw,file=boot.bin -S -s

clean:
	rm -f boot.bin

.PHONY: all run debug clean
