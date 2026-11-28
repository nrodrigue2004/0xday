#include "user.h"
#include "elf.h"
#include "vmm.h"
#include "pmm.h"
#include "task.h"
#include "file.h"
#include "heap.h"
#include "string.h"
#include "printk.h"
#include "cpu.h"

static volatile int alive;
int proc_alive(void) { return alive; }

/* Exit statuses for wait(): a small table searched by pid. (An earlier version indexed it by
 * pid % 64, so the 66th process silently took over the shell's slot; stage 20's fuzzer found that.) */
#define NPTAB 64
#define PID_RESERVED 0xFFFFFFFFu
static struct { u32 pid; int done, code; } ptab[NPTAB];

static int ptab_find(u32 pid)
{
    for (int i = 0; i < NPTAB; i++) if (ptab[i].pid == pid) return i;
    return -1;
}

/* Claim a slot: a free one, else one whose process finished and was never waited for. */
static int ptab_reserve(void)
{
    u32 f = irq_save();
    int slot = -1;
    for (int i = 0; i < NPTAB && slot < 0; i++) if (!ptab[i].pid) slot = i;
    for (int i = 0; i < NPTAB && slot < 0; i++) if (ptab[i].pid != PID_RESERVED && ptab[i].done) slot = i;
    if (slot >= 0) { ptab[slot].pid = PID_RESERVED; ptab[slot].done = 0; }
    irq_restore(f);
    return slot;
}

int proc_wait(u32 pid)
{
    if (!pid || pid == PID_RESERVED) return -1;
    for (;;) {
        u32 f = irq_save();
        int i = ptab_find(pid);
        if (i >= 0 && ptab[i].done) {
            int c = ptab[i].code;
            ptab[i].pid = 0;
            irq_restore(f);
            return c;
        }
        irq_restore(f);
        if (i < 0) return -1;
        task_sleep(1);
    }
}

static void teardown(int code)
{
    task_t *t = task_current();
    for (int i = 0; i < NFD; i++) if (t->fds[i]) { file_close(t->fds[i]); t->fds[i] = 0; }
    vmm_switch(vmm_kernel_dir());          /* leave the address space before destroying it */
    if (t->dir) { vmm_free_dir(t->dir); t->dir = 0; }
    int i = ptab_find(t->id);
    if (i >= 0) { ptab[i].done = 1; ptab[i].code = code; }
    alive--;
    task_exit();
}

void user_exit(int code) { teardown(code); __builtin_unreachable(); }

void user_kill(void)
{
    printk("[kernel] pid %u (%s) killed\n", task_current()->id, task_current()->name);
    teardown(-1);
    __builtin_unreachable();
}

static void enter_user(void *arg)
{
    (void)arg;
    u32 esp = task_current()->user_esp, eip = task_current()->user_entry;
    __asm__ volatile (
        "mov $0x23, %%eax\n"
        "mov %%ax, %%ds\n mov %%ax, %%es\n mov %%ax, %%fs\n mov %%ax, %%gs\n"
        "push $0x23\n push %0\n push $0x202\n push $0x1B\n push %1\n iret\n"
        : : "r"(esp), "r"(eip) : "eax");
    for (;;) { }
}

/* Write argc/argv at the top of the new stack through the frame's physical address:
 *   esp -> [argc][argv0]..[argvN-1][NULL]   with the strings above, at the very top. */
static u32 build_stack(u32 frame, int argc, char argv[][64])
{
    u32 top = USER_STACK + PAGE_SIZE, sp = top, ptr[8];
#define PHYS(va) ((u32 *)(frame + ((va) - USER_STACK)))
    for (int i = argc - 1; i >= 0; i--) {
        u32 len = strlen(argv[i]) + 1;
        sp -= len;
        memcpy((void *)PHYS(sp), argv[i], len);
        ptr[i] = sp;
    }
    sp &= ~3u;
    sp -= 4; *PHYS(sp) = 0;
    for (int i = argc - 1; i >= 0; i--) { sp -= 4; *PHYS(sp) = ptr[i]; }
    sp -= 4; *PHYS(sp) = (u32)argc;
#undef PHYS
    return sp;
}

static u32 spawn_inner(int slot, const char *path, int argc, char argv[][64], struct file *in, struct file *out, struct file *err)
{
    int ino = fs_lookup(path);
    struct stat st;
    if (ino < 0 || fs_stat(ino, &st) || st.type != T_FILE || st.size == 0 || st.size > 256 * 1024) return 0;
    u8 *img = kmalloc(st.size);
    if (!img) return 0;
    fs_read(ino, 0, img, st.size);

    pde_t *dir = vmm_new_dir();
    u32 entry = dir ? elf_load(dir, img, st.size) : 0;
    kfree(img);
    u32 stack = pmm_alloc_frame();
    if (!dir || !entry || !stack || vmm_map_in(dir, USER_STACK, stack, PTE_RW | PTE_US)) {
        if (stack && !(dir && vmm_phys_in(dir, USER_STACK))) pmm_free_frame(stack);
        if (dir) vmm_free_dir(dir);
        return 0;
    }
    memset((void *)stack, 0, PAGE_SIZE);
    u32 esp = build_stack(stack, argc, argv);

    u32 f = irq_save();                    /* finish setting up before the scheduler can run it */
    task_t *t = task_create_user(path, enter_user, dir, entry);
    t->user_esp = esp;
    t->fds[0] = file_dup(in);
    t->fds[1] = file_dup(out);
    t->fds[2] = file_dup(err);
    memcpy(t->cwd, task_current()->cwd, sizeof t->cwd);   /* inherit the working directory */
    ptab[slot].pid = t->id; ptab[slot].done = 0;
    alive++;
    irq_restore(f);
    return t->id;
}

u32 proc_spawn(const char *path, int argc, char argv[][64], struct file *in, struct file *out, struct file *err)
{
    int slot = ptab_reserve();
    if (slot < 0) return 0;                      /* 64 unreaped children: refuse instead of corrupting */
    u32 pid = spawn_inner(slot, path, argc, argv, in, out, err);
    if (!pid) { u32 f = irq_save(); ptab[slot].pid = 0; irq_restore(f); }
    return pid;
}
