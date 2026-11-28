#include "types.h"
#include "printk.h"
#include "vga.h"
#include "gdt.h"
#include "idt.h"
#include "pic.h"
#include "cpu.h"
#include "timer.h"
#include "keyboard.h"
#include "pmm.h"
#include "vmm.h"
#include "heap.h"
#include "task.h"
#include "user.h"
#include "ata.h"
#include "fs.h"
#include "string.h"
#include "multiboot.h"

extern char kernel_end[];


static int slen(const char *s) { int n = 0; while (s[n]) n++; return n; }

static void ls(const char *path)
{
    int d = fs_lookup(path);
    char name[28]; int type;
    printk("ls %s (inode %d):\n", path, d);
    for (u32 i = 0; fs_readdir(d, i, name, &type) == 0; i++) {
        char p[64]; int n = 0;
        for (const char *s = path; *s; s++) p[n++] = *s;
        if (n > 1) p[n++] = '/';
        for (const char *s = name; *s; s++) p[n++] = *s;
        p[n] = 0;
        struct stat st; fs_stat(fs_lookup(p), &st);
        printk("  %c %6u  %s\n", type == T_DIR ? 'd' : '-', st.size, name);
    }
}

static void fs_selftest(void)
{
    int sectors = ata_init();
    printk("disk: %d sectors (%d KiB)\n", sectors, sectors / 2);
    if (!sectors) panic("no disk (run with: make run-nox, which attaches disk.img)");
    if (fs_mount()) panic("not a 0xFS filesystem");
    ls("/");

    char buf[128];
    int ino = fs_lookup("/motd.txt");
    int n = fs_read(ino, 0, buf, sizeof buf - 1); buf[n] = 0;
    printk("/motd.txt: %s", buf);

    /* Boot counter: proves writes reach the disk and survive a reboot. */
    int c = fs_lookup("/boots"), count = 0;
    if (c < 0) c = fs_create("/boots", T_FILE);
    else { n = fs_read(c, 0, buf, 15); buf[n] = 0; for (int i = 0; buf[i] >= '0' && buf[i] <= '9'; i++) count = count * 10 + buf[i] - '0'; }
    count++;
    char num[16]; int len = 0; { char t[12]; int m = 0, v = count; do { t[m++] = (char)('0' + v % 10); v /= 10; } while (v); while (m) num[len++] = t[--m]; num[len++] = '\n'; }
    fs_truncate(c); fs_write(c, 0, num, (u32)len);
    printk("boot count: %d\n", count);

    /* Directories, a multi-block file (direct blocks) and a big one (indirect block). */
    fs_create("/tmp", T_DIR);
    fs_create("/tmp/data.bin", T_FILE);
    int f = fs_lookup("/tmp/data.bin");
    static u8 big[40000], back[40000];
    for (u32 i = 0; i < sizeof big; i++) big[i] = (u8)(i * 7 + (i >> 8));
    int w = fs_write(f, 0, big, sizeof big);
    int r = fs_read(f, 0, back, sizeof back);
    int same = w == (int)sizeof big && r == w && !memcmp(big, back, sizeof big);
    printk("wrote %d, read %d bytes across the indirect block: %s\n", w, r, same ? "identical" : "MISMATCH");
    struct stat st; fs_stat(f, &st);
    printk("stat: type=%u size=%u\n", st.type, st.size);

    printk("path handling: /tmp/../motd.txt -> %d, /tmp/./data.bin -> %d, /nope -> %d\n",
           fs_lookup("/tmp/../motd.txt"), fs_lookup("/tmp/./data.bin"), fs_lookup("/nope"));
    ls("/");
    printk("unlink non-empty dir: %d (expect -1)\n", fs_unlink("/tmp"));
    fs_unlink("/tmp/data.bin");
    printk("unlink file then dir: %d\n", fs_unlink("/tmp"));
    (void)slen;
    ls("/");
}

void kmain(u32 magic, u32 mbi)
{
    (void)mbi;
    console_init();
    vga_color(VGA_LGREEN, VGA_BLACK);
    printk("0xday os  stage 12: disk and filesystem\n");
    vga_color(VGA_GREY, VGA_BLACK);

    if (magic != MULTIBOOT_MAGIC) panic("not started by a Multiboot loader");

    gdt_init();
    pic_init();            /* remap before the IDT can deliver IRQs */
    idt_init();
    printk("gdt and idt loaded\n");

    pmm_init((struct multiboot_info *)mbi);
    printk("usable frames: %u (%u MiB), kernel ends at %p\n", pmm_total_frames(),
           pmm_total_frames() * 4 / 1024, (void *)kernel_end);

    vmm_init();
    printk("paging on. cr3=%p\n", (void *)vmm_kernel_dir());

    heap_init();
    fs_selftest();
    printk("done.\n");
    for (;;) hlt();                  /* this is the idle task: runs only when nothing else can */
}
