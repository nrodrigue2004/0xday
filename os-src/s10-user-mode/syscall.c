#include "syscall.h"
#include "task.h"
#include "printk.h"
#include "timer.h"
#include "user.h"

/* Convention (same shape as Linux int 0x80 on i386): eax = number, ebx/ecx/edx = args, result in eax. */

/* A user pointer is a claim, not a fact. Never dereference one without checking it points into
 * memory the user owns. Here "user memory" is one fixed region; stage 11 checks the real page tables. */
static int user_range_ok(u32 p, u32 len)
{
    return p >= USER_BASE && len <= USER_LIMIT - USER_BASE && p <= USER_LIMIT - len;
}

void syscall_dispatch(struct regs *r)
{
    switch (r->eax) {
    case SYS_EXIT:
        user_exit((int)r->ebx);                  /* does not return */
    case SYS_WRITE: {
        u32 fd = r->ebx, buf = r->ecx, len = r->edx;
        if (fd != 1 || len > 256 || !user_range_ok(buf, len)) { r->eax = (u32)-1; return; }
        for (u32 i = 0; i < len; i++) console_putc(((char *)buf)[i]);
        r->eax = len;
        return;
    }
    case SYS_GETPID: r->eax = task_current()->id; return;
    case SYS_SLEEP:  task_sleep(r->ebx); r->eax = 0; return;
    case SYS_YIELD:  task_yield(); r->eax = 0; return;
    default:         r->eax = (u32)-1; return;   /* ENOSYS */
    }
}
