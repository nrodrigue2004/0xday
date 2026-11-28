#include "task.h"
#include "heap.h"
#include "timer.h"
#include "printk.h"
#include "cpu.h"
#include "gdt.h"
#include "vmm.h"
#include "string.h"

#define KSTACK 8192
#define SLICE_TICKS 2           /* 20 ms at 100 Hz */

extern void switch_context(u32 *old_esp, u32 new_esp);

static task_t *cur, *idle;
static u32 next_id;
static int enabled;
static u32 slice;

static inline u32 irq_save(void)
{
    u32 f;
    __asm__ volatile ("pushf; pop %0; cli" : "=r"(f) : : "memory");
    return f;
}
static inline void irq_restore(u32 f) { __asm__ volatile ("push %0; popf" : : "r"(f) : "memory", "cc"); }

task_t *task_current(void) { return cur; }

void sched_init(void)
{
    idle = kcalloc(1, sizeof(task_t));
    idle->name = "idle";
    idle->state = T_RUNNABLE;
    idle->next = idle;           /* a ring of one */
    cur = idle;
    enabled = 1;
}

/* A brand-new task is entered by switch_context's `ret`, not by iret, so interrupts are still off. */
static void task_start(void)
{
    sti();
    cur->fn(cur->arg);
    task_exit();
}

task_t *task_create(const char *name, void (*fn)(void *), void *arg)
{
    task_t *t = kcalloc(1, sizeof(task_t));
    t->stack = kmalloc(KSTACK);
    t->name = name; t->fn = fn; t->arg = arg;
    t->id = ++next_id;
    t->state = T_RUNNABLE;

    /* Build the stack so switch_context "returns" into task_start:
     * [edi][esi][ebx][ebp][ret = task_start][fake return address for task_start] */
    u32 *sp = (u32 *)(t->stack + KSTACK);
    *--sp = 0;                        /* task_start never returns; this is its dummy return slot */
    *--sp = (u32)task_start;          /* popped by `ret` */
    *--sp = 0; *--sp = 0; *--sp = 0; *--sp = 0;   /* ebp ebx esi edi */
    t->esp = (u32)sp;

    u32 f = irq_save();
    t->next = idle->next;             /* insert after idle */
    idle->next = t;
    irq_restore(f);
    return t;
}

task_t *task_create_user(const char *name, void (*fn)(void *), void *dir, u32 entry)
{
    task_t *t = task_create(name, fn, 0);
    t->dir = dir;
    t->user_entry = entry;
    return t;
}

static void reap(void)
{
    for (task_t *p = idle; ; p = p->next) {
        task_t *d = p->next;
        if (d != idle && d->state == T_DEAD && d != cur) {
            p->next = d->next;
            kfree(d->stack);
            kfree(d);
            return;
        }
        if (d == idle) return;
    }
}

static void schedule(void)
{
    u32 f = irq_save();
    reap();
    task_t *n = cur->next;
    while (n != cur) {
        if (n->state == T_SLEEPING && (i32)(timer_ticks() - n->wake) >= 0) n->state = T_RUNNABLE;
        if (n != idle && n->state == T_RUNNABLE) break;
        n = n->next;
    }
    if (n == cur) {                    /* nobody else: keep running cur if it can, else idle */
        if (cur->state != T_RUNNABLE) n = idle;
        else { irq_restore(f); return; }
    }
    if (n != cur) {
        task_t *old = cur;
        cur = n;
        vmm_switch(n->dir ? (pde_t *)n->dir : vmm_kernel_dir());   /* each process runs in its own address space */
        if (n->stack) tss_set_kstack((u32)n->stack + KSTACK);   /* ring 3 -> 0 transitions land on this task's stack */
        switch_context(&old->esp, n->esp);
    }
    irq_restore(f);
}

void task_yield(void) { schedule(); }

void task_sleep(u32 ticks)
{
    u32 f = irq_save();
    cur->wake = timer_ticks() + ticks;
    cur->state = T_SLEEPING;
    irq_restore(f);
    schedule();
}

void task_exit(void)
{
    cli();
    cur->state = T_DEAD;
    schedule();                       /* never returns: nobody switches back to a dead task */
    panic("task_exit: scheduled a dead task");
}

void sched_tick(void)
{
    if (!enabled) return;
    if (++slice >= SLICE_TICKS) { slice = 0; schedule(); }
}
