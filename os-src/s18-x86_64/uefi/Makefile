CC = x86_64-w64-mingw32-gcc
OVMF ?= /usr/share/OVMF/OVMF_CODE_4M.fd
VARS ?= /usr/share/OVMF/OVMF_VARS_4M.fd

all: esp/EFI/BOOT/BOOTX64.EFI

# -Wl,--subsystem,10 marks the PE file as an EFI application; the entry point is efi_main.
esp/EFI/BOOT/BOOTX64.EFI: hello.c uefi.h
	@mkdir -p esp/EFI/BOOT
	$(CC) -std=gnu11 -O2 -Wall -ffreestanding -nostdlib -fno-stack-protector -mno-red-zone \
	    -Wl,--subsystem,10 -Wl,-e,efi_main -o $@ hello.c

# Boots the esp/ folder as a FAT disk under OVMF, the open-source UEFI firmware for QEMU.
run: all
	cp -n $(VARS) vars.fd || true
	qemu-system-x86_64 -m 256M -drive if=pflash,format=raw,readonly=on,file=$(OVMF) \
	    -drive if=pflash,format=raw,file=vars.fd -drive format=raw,file=fat:rw:esp -net none -serial stdio

clean:
	rm -rf esp vars.fd
.PHONY: all run clean
