#pragma once
#include "types.h"

enum task_state { T_RUNNABLE, T_SLEEPING, T_DEAD };

typedef struct task {
    u32 esp;                    /* saved kernel stack pointer: the ONLY state switch_context saves here */
    u32 id;
    int state;
    u32 wake;                   /* tick to wake at, if sleeping */
    u8 *stack;                  /* kernel stack (kmalloc'd) */
    void (*fn)(void *);
    void *arg;
    const char *name;
    void *dir;                  /* page directory (NULL = kernel's) */
    u32 user_entry, user_esp;
    char cwd[128];
    struct file *fds[16];       /* open files; index = file descriptor */
    struct task *next;          /* circular list of all tasks */
} task_t;

void    sched_init(void);       /* turns the boot flow into task 0, the idle task */
task_t *task_create(const char *name, void (*fn)(void *), void *arg);
task_t *task_create_user(const char *name, void (*fn)(void *), void *dir, u32 entry);
struct file;
void    task_yield(void);       /* give up the CPU voluntarily */
void    task_sleep(u32 ticks);
void    task_exit(void) __attribute__((noreturn));
task_t *task_current(void);
void    sched_tick(void);       /* called by the timer IRQ: preempt */
