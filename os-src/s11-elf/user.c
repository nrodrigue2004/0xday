#include "user.h"
#include "elf.h"
#include "vmm.h"
#include "pmm.h"
#include "task.h"
#include "printk.h"
#include "cpu.h"

static volatile int alive;
int proc_alive(void) { return alive; }

static void teardown(void)
{
    task_t *t = task_current();
    vmm_switch(vmm_kernel_dir());          /* leave the address space before destroying it */
    if (t->dir) { vmm_free_dir(t->dir); t->dir = 0; }
    alive--;
    task_exit();
}

void user_exit(int code)
{
    printk("[kernel] pid %u (%s) exited with code %d\n", task_current()->id, task_current()->name, code);
    teardown();
    __builtin_unreachable();
}

void user_kill(void)
{
    printk("[kernel] pid %u (%s) killed\n", task_current()->id, task_current()->name);
    teardown();
    __builtin_unreachable();
}

/* Runs as a normal kernel thread (already in the process's address space, set by the scheduler),
 * then drops to ring 3 with iret. */
static void enter_user(void *arg)
{
    (void)arg;
    u32 esp = USER_STACK + PAGE_SIZE, eip = task_current()->user_entry;
    __asm__ volatile (
        "mov $0x23, %%eax\n"
        "mov %%ax, %%ds\n mov %%ax, %%es\n mov %%ax, %%fs\n mov %%ax, %%gs\n"
        "push $0x23\n"         /* ss  (user data | RPL 3) */
        "push %0\n"            /* esp */
        "push $0x202\n"        /* eflags: IF set */
        "push $0x1B\n"         /* cs  (user code | RPL 3) */
        "push %1\n"            /* eip */
        "iret\n"
        : : "r"(esp), "r"(eip) : "eax");
    for (;;) { }
}

u32 proc_exec(const u8 *elf, u32 len, const char *name)
{
    pde_t *dir = vmm_new_dir();
    if (!dir) return 0;
    u32 entry = elf_load(dir, elf, len);
    u32 stack = pmm_alloc_frame();
    if (!entry || !stack || vmm_map_in(dir, USER_STACK, stack, PTE_RW | PTE_US)) {
        if (stack && !vmm_phys_in(dir, USER_STACK)) pmm_free_frame(stack);
        vmm_free_dir(dir);
        return 0;
    }
    task_t *t = task_create_user(name, enter_user, dir, entry);
    alive++;
    return t->id;
}
