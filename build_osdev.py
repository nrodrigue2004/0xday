"""~/osdev: build your own operating system, staged. Called from build.py. Standard library only.

Chapters live in content/osdev/<slug>.txt (same format as the ~/learn guides, see build_learn.py).
Working starter code for each stage lives in os-src/<stage>/ and is tested by booting it in QEMU.
Each chapter's :: ref is published as one cheatsheet: man osdev.
Add a stage: write content/osdev/osN-<slug>.txt, add it to OSDEV below, add os-src/sN-<slug>/, flip its row in the roadmap table.
"""
import build_history as H

OSDEV = [
    ("os0-roadmap", "0: roadmap", "All 20 stages, the decisions (32-bit x86, Multiboot, C + NASM, QEMU) and why"),
    ("os1-toolchain", "1: toolchain and boot sector", "gcc, nasm, ld, QEMU, gdb. Boot a 512-byte sector through the BIOS in real mode"),
    ("os2-kernel-entry", "2: boot to C", "Multiboot header, linker script, stack, kmain. First C code in protected mode"),
    ("os3-output", "3: screen, serial, printk", "VGA text, port I/O, UART, a printf for the kernel, panic"),
    ("os4-interrupts", "4: GDT, IDT, exceptions", "Own descriptor tables, interrupt stubs in assembly, readable crash reports"),
    ("os5-irq-timer-keyboard", "5: IRQs, timer, keyboard", "PIC, EOI, 100 Hz PIT tick, PS/2 scancodes, ring buffer input"),
    ("os6-pmm", "6: physical memory", "Multiboot memory map, frame bitmap, alloc and free"),
    ("os7-paging", "7: paging", "Page directory and tables, map/unmap, TLB, page faults"),
    ("os8-heap", "8: kernel heap", "kmalloc/kfree: free list, splitting, coalescing, corruption checks"),
    ("os9-scheduler", "9: tasks and scheduler", "Context switch in asm, preemptive round robin, sleep, exit"),
    ("os10-user-mode", "10: system calls and user mode", "TSS, ring 3 via iret, int 0x80, validating user pointers, containing a bad program"),
    ("os11-elf", "11: ELF and processes", "Per-process address spaces, ELF loader, a tiny libc, isolation demo"),
    ("os12-disk-fs", "12: disk and filesystem", "ATA PIO driver, 0xFS: inodes, bitmaps, directories, a host mkfs tool"),
    ("os13-vfs", "13: file descriptors and syscalls", "open/read/write/close, readdir, stat, spawn and wait, programs load from disk"),
    ("os14-shell", "14: a shell", "Line discipline, pipes, redirection, cwd, ls/cat/grep/wc, a shell that runs them"),
    ("os15-pci-nic", "15: PCI and a NIC driver", "PCI scan, DMA, bus mastering, an RTL8139 driver, raw frames"),
    ("os16-network", "16: networking", "ARP, IPv4, ICMP, UDP, a client TCP, sockets as files, ping and http"),
    ("os17-bootloader", "17: your own bootloader", "Two-stage BIOS loader: INT 13h, E820, A20, protected mode, jump to the kernel"),
    ("os18-x86_64-uefi", "18: 64-bit and UEFI", "Long mode, 4-level paging, NX, a 64-bit exception dump, a UEFI application under OVMF"),
    ("os19-smp", "19: multicore", "ACPI MADT, local APIC, INIT-SIPI trampoline, spinlocks, a data race you can see"),
    ("os20-hardening", "20: hardening and fuzzing", "Stack canary, read-only kernel code, SMEP, attacks against your own kernel, a syscall and ELF fuzzer"),
]
H.SHEET_DEFAULTS["osdev"] = ("osdev", "Build your own OS: QEMU, real mode, Multiboot, linker scripts, ports, VGA and serial, calling convention")


def build(page, SHEETS):
    return H.group(page, SHEETS, OSDEV, "osdev", "osdev.html", "osdev", "OS dev",
                   '<p>Build a complete operating system from nothing, in stages. Each stage is a small kernel that boots in QEMU on its own, with the chapter in three levels (<strong>simple, mid, complex</strong>) and exercises at the end. There is no deadline.</p>'
                   '<p class="callout">Start with <a href="osdev/os0-roadmap.html">0: roadmap</a>. You type the code yourself; the tested reference code is in <a href="https://github.com/nrodrigue2004/0xday/tree/main/os-src">os-src/</a> in the repo. Commands and register facts are on the cheatsheet: <a href="man/osdev.html">man osdev</a>. All 20 stages are built.</p>',
                   "Build your own operating system in staged chapters with tested starter code: toolchain, boot, kernel in C, output, then interrupts, memory, processes and more.",
                   '<a href="learn.html">~/learn</a>, <a href="ossim.html">~/ossim</a>')
