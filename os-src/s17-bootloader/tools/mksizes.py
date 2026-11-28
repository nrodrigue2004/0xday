#!/usr/bin/env python3
"""mksizes.py kernel.elf kernel.bin > sizes.inc : constants the bootloader needs about the kernel."""
import os, subprocess, sys
elf, binf = sys.argv[1], sys.argv[2]
syms = {}
for line in subprocess.check_output(["nm", elf], text=True).splitlines():
    p = line.split()
    if len(p) == 3: syms[p[2]] = int(p[0], 16)
size = os.path.getsize(binf)
print(f"KSIZE     equ {size}")
print(f"KSECTORS  equ {(size + 511) // 512}")
print(f"KLBA      equ 5          ; boot1 (1) + stage 2 (4) come first")
print(f"KENTRY    equ 0x{syms['_start']:x}")
print(f"KEND      equ 0x{syms['kernel_end']:x}")
