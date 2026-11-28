#include "user.h"
#include "vmm.h"
#include "pmm.h"
#include "task.h"
#include "string.h"
#include "printk.h"
#include "gdt.h"

/* Stage 10 has ONE address space, so only one user program can run at a time. Stage 11 gives every
 * process its own page directory and lifts this restriction. */
static volatile int running;
static u32 code_pages;
static u32 entry_eip;

static void unmap_free(u32 virt)
{
    u32 p = vmm_virt_to_phys(virt);
    if (p) { vmm_unmap(virt); pmm_free_frame(p & ~0xFFFu); }
}

static void cleanup(void)
{
    for (u32 i = 0; i < code_pages; i++) unmap_free(USER_BASE + i * PAGE_SIZE);
    unmap_free(USER_STACK);
}

void user_exit(int code)
{
    printk("[kernel] user process %u exited with code %d\n", task_current()->id, code);
    cleanup();
    running = 0;
    task_exit();
}

void user_kill(void)
{
    printk("[kernel] user process %u killed\n", task_current()->id);
    cleanup();
    running = 0;
    task_exit();
}

/* Runs as a normal kernel thread, then drops to ring 3 with iret. */
static void enter_user(void *arg)
{
    (void)arg;
    u32 esp = USER_STACK + PAGE_SIZE, eip = entry_eip;
    /* iret to a LOWER privilege level pops five values: eip, cs, eflags, esp, ss.
     * 0x1B = user code selector (0x18 | RPL 3), 0x23 = user data (0x20 | RPL 3), 0x202 = IF set. */
    __asm__ volatile (
        "mov $0x23, %%eax\n"
        "mov %%ax, %%ds\n mov %%ax, %%es\n mov %%ax, %%fs\n mov %%ax, %%gs\n"
        "push $0x23\n"         /* ss */
        "push %0\n"            /* esp */
        "push $0x202\n"        /* eflags */
        "push $0x1B\n"         /* cs */
        "push %1\n"            /* eip */
        "iret\n"
        : : "r"(esp), "r"(eip) : "eax");
    for (;;) { }
}

int user_run(const u8 *blob, u32 len, const char *name)
{
    if (running) return -1;
    code_pages = (len + PAGE_SIZE - 1) / PAGE_SIZE;
    for (u32 i = 0; i < code_pages; i++) {
        u32 f = pmm_alloc_frame();
        vmm_map(USER_BASE + i * PAGE_SIZE, f, PTE_RW | PTE_US);
    }
    memcpy((void *)USER_BASE, blob, len);                 /* the kernel can write user pages; ring 3 cannot touch kernel pages */
    vmm_map(USER_STACK, pmm_alloc_frame(), PTE_RW | PTE_US);
    entry_eip = USER_BASE;
    running = 1;
    task_create(name, enter_user, 0);
    while (running) task_sleep(1);
    return 0;
}
