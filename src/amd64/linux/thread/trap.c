#include <stdint.h>
#include <errno.h>
#include <signal.h>
#include <unistd.h>
#include <sys/mman.h>
#include <linux/perf_event.h>
#include <linux/hw_breakpoint.h>

#include <dangling/thread/trap.h>
#include <dangling/arch/atomic.h>
#include <dangling/arch/amd64/syscall.h>
#include <dangling/core/bits.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/mem/cpy.h>
#include <dangling/mem/region.h>
#include <dangling/sys/info.h>
#include <dangling/sys/proc.h>

#include "uc.h"

#define LDG_THREAD_TRAP_BREAK_MAX 4096
#define LDG_THREAD_TRAP_SIG_CUNT 5
#define LDG_THREAD_TRAP_CODE_DIV 1
#define LDG_THREAD_TRAP_CODE_STEP 2
#define LDG_THREAD_TRAP_CODE_ILLEGAL_PRIV 5
#define LDG_THREAD_TRAP_CODE_HIT 6
#define LDG_THREAD_TRAP_CODE_PRIV 0x80
#define LDG_THREAD_TRAP_FD_NONE (-1)
#define LDG_THREAD_TRAP_CPU_NONE (-1)
#define LDG_THREAD_TRAP_FD_BASE_NONE (-1)
#define LDG_THREAD_TRAP_HIT_STEP 1
#define LDG_THREAD_TRAP_EXEC_LEN 8
#define LDG_THREAD_TRAP_WIDTH_MAX 8
#define LDG_THREAD_TRAP_REG_FAULT_CODE 19
#define LDG_THREAD_TRAP_FAULT_CODE_WR 0x2ULL
#define LDG_THREAD_TRAP_FAULT_CODE_EXEC 0x10ULL
#define LDG_THREAD_TRAP_STACK_SPAN 65536ULL
#define LDG_THREAD_TRAP_STEP_MAX 64
#define LDG_THREAD_TRAP_STEP_ID_NONE 0
#define LDG_THREAD_TRAP_EXIT_BREAK_VAL 0xCCU
#define LDG_THREAD_TRAP_INFO_HIT_IDX 3
#define LDG_THREAD_TRAP_SIG_FLAG_STACK 0x08000000
#define LDG_THREAD_TRAP_SYS_STACK_SET 131
#define LDG_THREAD_TRAP_STACK_ORIG_NONE 0

typedef struct thread_trap_slot
{
    uint64_t id;
    uint64_t addr;
    int32_t fd;
    uint32_t slot;
    uint32_t kind;
    uint8_t ready;
    uint8_t pudding[3];
} thread_trap_slot_t;

typedef struct thread_trap_page_watch
{
    uint64_t addr;
    uint64_t size;
    uint64_t base;
    uint64_t span;
    uint32_t orig;
    uint32_t access;
    uint8_t ready;
    uint8_t pudding[7];
} thread_trap_page_watch_t;

typedef struct thread_trap_state
{
    ldg_thread_trap_cb_t cb;
    void *content;
    uint8_t *exit_addr;
    uint64_t page;
    struct sigaction orig[LDG_THREAD_TRAP_SIG_CUNT];
    thread_trap_slot_t slot[LDG_THREAD_TRAP_BREAK_MAX];
    thread_trap_page_watch_t page_watch[LDG_THREAD_TRAP_PAGE_WATCH_MAX];
    volatile uint64_t step_id[LDG_THREAD_TRAP_STEP_MAX];
    uint32_t kind_mask;
    uint8_t exit_orig;
    uint8_t exit_ready;
    uint8_t pudding[2];
} thread_trap_state_t;

static thread_trap_state_t thread_trap = { .cb = 0x0 };

static int32_t thread_trap_sig_get(uint32_t idx)
{
    const int32_t sig[LDG_THREAD_TRAP_SIG_CUNT] = { SIGTRAP, SIGILL, SIGSEGV, SIGBUS, SIGFPE };

    return sig[idx];
}

static void thread_trap_orig_run(int32_t sig, siginfo_t *info, void *ctx)
{
    const struct sigaction *orig = 0x0;
    uint32_t idx = 0;

    for (idx = 0; idx < LDG_THREAD_TRAP_SIG_CUNT; idx++) { if (thread_trap_sig_get(idx) == sig) { break; } }

    if (idx == LDG_THREAD_TRAP_SIG_CUNT) { return; }

    orig = &thread_trap.orig[idx];
    if ((orig->sa_flags & SA_SIGINFO) != 0 && orig->sa_sigaction)
    {
        orig->sa_sigaction(sig, info, ctx);
        return;
    }

    if (orig->sa_handler == SIG_IGN) { return; }

    if (orig->sa_handler != SIG_DFL)
    {
        orig->sa_handler(sig);
        return;
    }

    if (sigaction(sig, orig, 0x0) != 0) { _exit(sig); }
}

static uint8_t thread_trap_step_mark(uint64_t id)
{
    uint64_t none = LDG_THREAD_TRAP_STEP_ID_NONE;
    uint32_t idx = 0;

    for (idx = 0; idx < LDG_THREAD_TRAP_STEP_MAX; idx++)
    {
        none = LDG_THREAD_TRAP_STEP_ID_NONE;
        if (ldg_atomic_uint64_cas_is(&thread_trap.step_id[idx], &none, id) == LDG_TRUTH_TRUE) { return LDG_TRUTH_TRUE; }
    }

    return LDG_TRUTH_FALSE;
}

static uint8_t thread_trap_step_rst(uint64_t id)
{
    uint32_t idx = 0;

    for (idx = 0; idx < LDG_THREAD_TRAP_STEP_MAX; idx++)
    {
        if (ldg_atomic_uint64_ld_get(&thread_trap.step_id[idx]) != id) { continue; }

        ldg_atomic_uint64_st_set(&thread_trap.step_id[idx], LDG_THREAD_TRAP_STEP_ID_NONE);
        return LDG_TRUTH_TRUE;
    }

    return LDG_TRUTH_FALSE;
}

static uint32_t thread_trap_page_watch_en_set(const thread_trap_page_watch_t *watch, uint8_t en)
{
    int32_t flag = (int32_t)watch->orig;

    if (en == LDG_TRUTH_TRUE)
    {
        flag = PROT_NONE;
        if (watch->access == LDG_THREAD_TRAP_ACCESS_WR) { flag = (int32_t)watch->orig & ~PROT_WRITE; }
    }

    if (LDG_UNLIKELY(mprotect((void *)(uintptr_t)watch->base, watch->span, flag) != 0)) { return LDG_ERR_DENIED; }

    return LDG_ERR_AOK;
}

static uint32_t thread_trap_page_watch_find(uint64_t addr)
{
    const thread_trap_page_watch_t *watch = 0x0;
    uint32_t idx = 0;

    for (idx = 0; idx < LDG_THREAD_TRAP_PAGE_WATCH_MAX; idx++)
    {
        watch = &thread_trap.page_watch[idx];
        if (watch->ready == LDG_TRUTH_TRUE && addr >= watch->base && addr - watch->base < watch->span) { return idx; }
    }

    return LDG_THREAD_TRAP_SLOT_NONE;
}

static uint32_t thread_trap_event_emit(uint64_t id, uint32_t kind, uint32_t slot, uint64_t fault_addr, uint32_t access, uint32_t code, ldg_thread_regs_t *regs)
{
    ldg_thread_trap_event_t event = LDG_STRUCT_ZERO_INIT;
    ldg_thread_regs_t orig = *regs;
    ldg_thread_trap_cb_t cb = thread_trap.cb;
    uint32_t res = 0;

    if (!cb) { return LDG_ERR_NOT_INIT; }

    if ((thread_trap.kind_mask & (uint32_t)LDG_BIT(kind)) == 0) { return LDG_ERR_UNSUPPORTED; }

    event.thread_id = id;
    event.fault_addr = fault_addr;
    event.kind = kind;
    event.slot = slot;
    event.access = access;
    event.code = code;

    res = cb(&event, regs, thread_trap.content);
    if (res != LDG_ERR_AOK) { *regs = orig; }

    return res;
}

static uint32_t thread_trap_exit_val_set(uint8_t val)
{
    uint64_t base = (uint64_t)(uintptr_t)thread_trap.exit_addr;

    base -= base % thread_trap.page;
    if (LDG_UNLIKELY(mprotect((void *)(uintptr_t)base, thread_trap.page, PROT_READ | PROT_WRITE | PROT_EXEC) != 0)) { return LDG_ERR_DENIED; }

    *thread_trap.exit_addr = val;

    if (LDG_UNLIKELY(mprotect((void *)(uintptr_t)base, thread_trap.page, PROT_READ | PROT_EXEC) != 0)) { return LDG_ERR_DENIED; }

    return LDG_ERR_AOK;
}

static uint32_t thread_trap_fault_access_get(uint64_t code)
{
    if ((code & LDG_THREAD_TRAP_FAULT_CODE_EXEC) != 0) { return LDG_THREAD_TRAP_ACCESS_EXEC; }

    if ((code & LDG_THREAD_TRAP_FAULT_CODE_WR) != 0) { return LDG_THREAD_TRAP_ACCESS_WR; }

    return LDG_THREAD_TRAP_ACCESS_RD;
}

static uint32_t thread_trap_step_kind_get(const siginfo_t *info, uint64_t id, ldg_thread_regs_t *regs, uint32_t *kind_out, uint32_t *slot_out)
{
    const thread_trap_slot_t *entry = 0x0;
    uint64_t exit_end = (uint64_t)(uintptr_t)thread_trap.exit_addr + sizeof(uint8_t);
    uint64_t idx = 0;

    if (thread_trap.exit_ready == LDG_TRUTH_TRUE && regs->rip == exit_end)
    {
        thread_trap.exit_ready = LDG_TRUTH_FALSE;
        if (thread_trap_exit_val_set(thread_trap.exit_orig) != LDG_ERR_AOK) { return LDG_ERR_NOT_FOUND; }

        regs->rip = (uint64_t)(uintptr_t)thread_trap.exit_addr;
        if (thread_trap_event_emit(id, LDG_THREAD_TRAP_EXIT, LDG_THREAD_TRAP_SLOT_NONE, regs->rip, LDG_THREAD_TRAP_ACCESS_EXEC, (uint32_t)regs->gpr[LDG_THREAD_REG_RDI], regs) != LDG_ERR_AOK) { regs->rip = (uint64_t)(uintptr_t)thread_trap.exit_addr; }

        return LDG_ERR_EXISTS;
    }

    if (info->si_code == LDG_THREAD_TRAP_CODE_HIT)
    {
        idx = ((const uint64_t *)(const void *)info)[LDG_THREAD_TRAP_INFO_HIT_IDX];
        if (idx >= LDG_THREAD_TRAP_BREAK_MAX) { return LDG_ERR_NOT_FOUND; }

        entry = &thread_trap.slot[idx];
        if (entry->ready != LDG_TRUTH_TRUE || entry->id != id) { return LDG_ERR_NOT_FOUND; }

        *kind_out = entry->kind;
        *slot_out = entry->slot;
        return LDG_ERR_AOK;
    }

    if (info->si_code != LDG_THREAD_TRAP_CODE_STEP) { return LDG_ERR_NOT_FOUND; }

    if (thread_trap_step_rst(id) == LDG_TRUTH_TRUE)
    {
        for (idx = 0; idx < LDG_THREAD_TRAP_PAGE_WATCH_MAX; idx++) { if (thread_trap.page_watch[idx].ready == LDG_TRUTH_TRUE && thread_trap_page_watch_en_set(&thread_trap.page_watch[idx], LDG_TRUTH_TRUE) != LDG_ERR_AOK) { thread_trap.page_watch[idx].ready = LDG_TRUTH_FALSE; } }

        regs->rflags &= ~LDG_THREAD_TRAP_RFLAGS_STEP;
        return LDG_ERR_EXISTS;
    }

    *kind_out = LDG_THREAD_TRAP_STEP;
    return LDG_ERR_AOK;
}

static uint32_t thread_trap_fault_kind_get(int32_t sig, const siginfo_t *info, uint64_t id, uint64_t code, ldg_thread_regs_t *regs, ldg_thread_trap_event_t *event)
{
    const thread_trap_page_watch_t *watch = 0x0;
    uint64_t addr = (uint64_t)(uintptr_t)info->si_addr;
    uint64_t top = regs->gpr[LDG_THREAD_REG_RSP];
    uint32_t slot = 0;

    if (sig == SIGSEGV && info->si_code == LDG_THREAD_TRAP_CODE_PRIV)
    {
        event->kind = LDG_THREAD_TRAP_PRIV;
        return LDG_ERR_AOK;
    }

    event->fault_addr = addr;
    event->access = thread_trap_fault_access_get(code);
    event->kind = LDG_THREAD_TRAP_FAULT;

    slot = thread_trap_page_watch_find(addr);
    if (slot == LDG_THREAD_TRAP_SLOT_NONE)
    {
        if (addr < top + thread_trap.page && top < addr + LDG_THREAD_TRAP_STACK_SPAN) { event->kind = LDG_THREAD_TRAP_STACK_OVERFLOW; }

        return LDG_ERR_AOK;
    }

    watch = &thread_trap.page_watch[slot];
    if (thread_trap_page_watch_en_set(watch, LDG_TRUTH_FALSE) != LDG_ERR_AOK) { return LDG_ERR_NOT_FOUND; }

    if (addr >= watch->addr && addr - watch->addr < watch->size && thread_trap_event_emit(id, LDG_THREAD_TRAP_PAGE_WATCH, slot, addr, event->access, (uint32_t)sig, regs) != LDG_ERR_AOK) { event->kind = LDG_THREAD_TRAP_PAGE_WATCH; }

    if (thread_trap_step_mark(id) == LDG_TRUTH_TRUE) { regs->rflags |= LDG_THREAD_TRAP_RFLAGS_STEP; }

    return LDG_ERR_EXISTS;
}

static uint32_t thread_trap_sig_kind_get(int32_t sig, const siginfo_t *info, uint64_t id, uint64_t code, ldg_thread_regs_t *regs, ldg_thread_trap_event_t *event)
{
    if (sig == SIGTRAP) { return thread_trap_step_kind_get(info, id, regs, &event->kind, &event->slot); }

    if (sig == SIGILL)
    {
        event->kind = LDG_THREAD_TRAP_ILLEGAL;
        if (info->si_code == LDG_THREAD_TRAP_CODE_ILLEGAL_PRIV) { event->kind = LDG_THREAD_TRAP_PRIV; }

        return LDG_ERR_AOK;
    }

    if (sig == SIGFPE)
    {
        if (info->si_code != LDG_THREAD_TRAP_CODE_DIV) { return LDG_ERR_NOT_FOUND; }

        event->kind = LDG_THREAD_TRAP_DIV;
        return LDG_ERR_AOK;
    }

    return thread_trap_fault_kind_get(sig, info, id, code, regs, event);
}

static void thread_trap_sig_cb(int32_t sig, siginfo_t *info, void *ctx)
{
    ldg_thread_trap_event_t event = LDG_STRUCT_ZERO_INIT;
    ldg_thread_regs_t regs = LDG_STRUCT_ZERO_INIT;
    const uint64_t *raw = 0x0;
    uint64_t id = 0;
    uint32_t res = 0;

    if (!info || !ctx) { return; }

    id = (uint64_t)ldg_syscall0(LDG_SYS_GETTID);
    raw = (const uint64_t *)(const void *)&((const ucontext_t *)ctx)->uc_mcontext;
    thread_uc_regs_ld(ctx, &regs);
    event.slot = LDG_THREAD_TRAP_SLOT_NONE;

    res = thread_trap_sig_kind_get(sig, info, id, raw[LDG_THREAD_TRAP_REG_FAULT_CODE], &regs, &event);
    if (res == LDG_ERR_EXISTS)
    {
        thread_uc_regs_st(ctx, &regs);
        return;
    }

    if (res == LDG_ERR_AOK) { res = thread_trap_event_emit(id, event.kind, event.slot, event.fault_addr, event.access, (uint32_t)sig, &regs); }

    if (res != LDG_ERR_AOK)
    {
        thread_trap_orig_run(sig, info, ctx);
        return;
    }

    if (event.kind == LDG_THREAD_TRAP_BREAK) { regs.rflags |= LDG_THREAD_TRAP_RFLAGS_RESUME; }

    thread_uc_regs_st(ctx, &regs);
}

static uint32_t thread_trap_slot_arm(const ldg_thread_ref_t *thread, uint32_t slot, uint64_t addr, uint32_t kind, uint32_t type, uint64_t len)
{
    struct perf_event_attr attr = LDG_STRUCT_ZERO_INIT;
    thread_trap_slot_t *entry = 0x0;
    int64_t fd = 0;
    uint32_t idx = 0;
    uint32_t pos = LDG_THREAD_TRAP_SLOT_NONE;

    if (LDG_UNLIKELY(thread->outside == LDG_TRUTH_TRUE)) { return LDG_ERR_UNSUPPORTED; }

    if (LDG_UNLIKELY(thread_trap.cb == 0x0 || thread->live != LDG_TRUTH_TRUE)) { return LDG_ERR_NOT_INIT; }

    for (idx = 0; idx < LDG_THREAD_TRAP_BREAK_MAX; idx++)
    {
        if (thread_trap.slot[idx].ready == LDG_TRUTH_TRUE && thread_trap.slot[idx].id == thread->id && thread_trap.slot[idx].slot == slot) { return LDG_ERR_EXISTS; }

        if (pos == LDG_THREAD_TRAP_SLOT_NONE && thread_trap.slot[idx].ready != LDG_TRUTH_TRUE) { pos = idx; }
    }

    if (LDG_UNLIKELY(pos == LDG_THREAD_TRAP_SLOT_NONE)) { return LDG_ERR_FULL; }

    entry = &thread_trap.slot[pos];
    attr.type = PERF_TYPE_BREAKPOINT;
    attr.size = sizeof(struct perf_event_attr);
    attr.bp_type = type;
    attr.bp_addr = addr;
    attr.bp_len = len;
    attr.sample_period = LDG_THREAD_TRAP_HIT_STEP;
    attr.exclude_kernel = LDG_TRUTH_TRUE;
    attr.exclude_hv = LDG_TRUTH_TRUE;
    attr.remove_on_exec = LDG_TRUTH_TRUE;
    attr.sigtrap = LDG_TRUTH_TRUE;
    attr.sig_data = pos;

    fd = ldg_syscall5(LDG_SYS_PERF_EVENT_OPEN, (int64_t)(uintptr_t)&attr, (int64_t)thread->id, LDG_THREAD_TRAP_CPU_NONE, LDG_THREAD_TRAP_FD_BASE_NONE, PERF_FLAG_FD_CLOEXEC);
    if (fd < 0)
    {
        if (fd + (int64_t)EACCES == 0 || fd + (int64_t)EPERM == 0) { return LDG_ERR_DENIED; }

        if (fd + (int64_t)ENOSPC == 0 || fd + (int64_t)EBUSY == 0) { return LDG_ERR_FULL; }

        if (fd + (int64_t)ESRCH == 0) { return LDG_ERR_NOT_FOUND; }

        return LDG_ERR_UNSUPPORTED;
    }

    entry->id = thread->id;
    entry->addr = addr;
    entry->fd = (int32_t)fd;
    entry->slot = slot;
    entry->kind = kind;
    entry->ready = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

static uint32_t thread_trap_slot_disarm(const ldg_thread_ref_t *thread, uint32_t slot)
{
    uint32_t idx = 0;

    for (idx = 0; idx < LDG_THREAD_TRAP_BREAK_MAX; idx++)
    {
        if (thread_trap.slot[idx].ready != LDG_TRUTH_TRUE || thread_trap.slot[idx].id != thread->id || thread_trap.slot[idx].slot != slot) { continue; }

        thread_trap.slot[idx].ready = LDG_TRUTH_FALSE;

        if (LDG_UNLIKELY(close(thread_trap.slot[idx].fd) != 0)) { return LDG_ERR_IO_CLOSE; }

        thread_trap.slot[idx].fd = LDG_THREAD_TRAP_FD_NONE;

        return LDG_ERR_AOK;
    }

    return LDG_ERR_NOT_FOUND;
}

uint32_t ldg_thread_trap_init(ldg_thread_trap_cb_t cb, void *content)
{
    struct sigaction desc = LDG_STRUCT_ZERO_INIT;
    uint32_t idx = 0;
    uint32_t back = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!cb)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(thread_trap.cb != 0x0)) { return LDG_ERR_BUSY; }

    res = ldg_sys_page_size_get(&thread_trap.page);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_mem_zero(thread_trap.slot, sizeof(thread_trap_slot_t) * LDG_THREAD_TRAP_BREAK_MAX);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    for (idx = 0; idx < LDG_THREAD_TRAP_BREAK_MAX; idx++) { thread_trap.slot[idx].fd = LDG_THREAD_TRAP_FD_NONE; }

    desc.sa_sigaction = thread_trap_sig_cb;
    desc.sa_flags = SA_SIGINFO | SA_NODEFER | LDG_THREAD_TRAP_SIG_FLAG_STACK;
    if (LDG_UNLIKELY(sigemptyset(&desc.sa_mask) != 0)) { return LDG_ERR_DENIED; }

    thread_trap.content = content;
    thread_trap.kind_mask = LDG_THREAD_TRAP_KIND_MASK_DEFAULT;
    thread_trap.cb = cb;

    for (idx = 0; idx < LDG_THREAD_TRAP_SIG_CUNT; idx++)
    {
        if (sigaction(thread_trap_sig_get(idx), &desc, &thread_trap.orig[idx]) == 0) { continue; }

        for (back = 0; back < idx; back++) { if (sigaction(thread_trap_sig_get(back), &thread_trap.orig[back], 0x0) != 0) { break; } }

        thread_trap.cb = 0x0;

        return LDG_ERR_DENIED;
    }

    return LDG_ERR_AOK;
}

uint32_t ldg_thread_trap_shutdown(void)
{
    uint32_t ret = LDG_ERR_AOK;
    uint32_t idx = 0;

    if (LDG_UNLIKELY(thread_trap.cb == 0x0)) { return LDG_ERR_NOT_INIT; }

    for (idx = 0; idx < LDG_THREAD_TRAP_BREAK_MAX; idx++)
    {
        if (thread_trap.slot[idx].ready != LDG_TRUTH_TRUE) { continue; }

        thread_trap.slot[idx].ready = LDG_TRUTH_FALSE;
        if (close(thread_trap.slot[idx].fd) != 0) { ret = LDG_ERR_IO_CLOSE; }
    }

    for (idx = 0; idx < LDG_THREAD_TRAP_SIG_CUNT; idx++) { if (sigaction(thread_trap_sig_get(idx), &thread_trap.orig[idx], 0x0) != 0) { ret = LDG_ERR_DENIED; } }

    thread_trap.cb = 0x0;
    thread_trap.content = 0x0;

    return ret;
}

uint32_t ldg_thread_trap_kind_mask_set(uint32_t mask)
{
    if (LDG_UNLIKELY(thread_trap.cb == 0x0)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY((mask >> LDG_THREAD_TRAP_KIND_CUNT) != 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    thread_trap.kind_mask = mask;

    return LDG_ERR_AOK;
}

uint32_t ldg_thread_trap_stack_set(void *buff, uint64_t size)
{
    stack_t stack = LDG_STRUCT_ZERO_INIT;
    int64_t code = 0;

    if (LDG_UNLIKELY(!buff)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(size == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    stack.ss_sp = buff;
    stack.ss_size = size;
    code = ldg_syscall2(LDG_THREAD_TRAP_SYS_STACK_SET, (int64_t)(uintptr_t)&stack, LDG_THREAD_TRAP_STACK_ORIG_NONE);
    if (LDG_UNLIKELY(code + (int64_t)ENOMEM == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(code != 0)) { return LDG_ERR_DENIED; }

    return LDG_ERR_AOK;
}

uint32_t ldg_thread_trap_break_arm(ldg_thread_ref_t *thread, uint32_t slot, uint64_t addr)
{
    if (LDG_UNLIKELY(!thread)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(slot >= LDG_THREAD_TRAP_SLOT_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    return thread_trap_slot_arm(thread, slot, addr, LDG_THREAD_TRAP_BREAK, HW_BREAKPOINT_X, LDG_THREAD_TRAP_EXEC_LEN);
}

uint32_t ldg_thread_trap_break_disarm(ldg_thread_ref_t *thread, uint32_t slot)
{
    if (LDG_UNLIKELY(!thread)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(slot >= LDG_THREAD_TRAP_SLOT_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    return thread_trap_slot_disarm(thread, slot);
}

uint32_t ldg_thread_trap_watch_arm(ldg_thread_ref_t *thread, uint32_t slot, uint64_t addr, uint32_t width, uint32_t access)
{
    uint32_t type = HW_BREAKPOINT_W;

    if (LDG_UNLIKELY(!thread)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(slot >= LDG_THREAD_TRAP_SLOT_MAX || width == 0 || width > LDG_THREAD_TRAP_WIDTH_MAX || !LDG_IS_POW2(width))) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(addr % width != 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (access == (LDG_THREAD_TRAP_ACCESS_RD | LDG_THREAD_TRAP_ACCESS_WR)) { type = HW_BREAKPOINT_RW; }
    else if (access != LDG_THREAD_TRAP_ACCESS_WR) { return LDG_ERR_FUNC_ARG_INVALID; }

    return thread_trap_slot_arm(thread, slot, addr, LDG_THREAD_TRAP_WATCH, type, width);
}

uint32_t ldg_thread_trap_watch_disarm(ldg_thread_ref_t *thread, uint32_t slot)
{
    if (LDG_UNLIKELY(!thread)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(slot >= LDG_THREAD_TRAP_SLOT_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    return thread_trap_slot_disarm(thread, slot);
}

static uint32_t thread_trap_page_flag_get(uint64_t base, uint64_t span, uint32_t *out)
{
    ldg_mem_region_t info = LDG_STRUCT_ZERO_INIT;
    ldg_sys_proc_t proc = LDG_STRUCT_ZERO_INIT;
    uint32_t res = 0;
    uint32_t ret = 0;

    *out = 0;
    res = ldg_sys_proc_open((uint32_t)getpid(), &proc);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    ret = ldg_mem_region_get(&proc, base, &info);
    res = ldg_sys_proc_close(&proc);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(info.committed != LDG_TRUTH_TRUE || base < info.base || base - info.base + span > info.size)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (info.readable) { *out |= PROT_READ; }

    if (info.writable) { *out |= PROT_WRITE; }

    if (info.executable) { *out |= PROT_EXEC; }

    return LDG_ERR_AOK;
}

uint32_t ldg_thread_trap_page_watch_arm(uint32_t slot, uint64_t addr, uint64_t size, uint32_t access)
{
    thread_trap_page_watch_t *watch = 0x0;
    uint64_t page = thread_trap.page;
    uint32_t res = 0;

    if (LDG_UNLIKELY(slot >= LDG_THREAD_TRAP_PAGE_WATCH_MAX || size == 0 || addr > UINT64_MAX - size)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(access != LDG_THREAD_TRAP_ACCESS_WR && access != (LDG_THREAD_TRAP_ACCESS_RD | LDG_THREAD_TRAP_ACCESS_WR))) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(thread_trap.cb == 0x0)) { return LDG_ERR_NOT_INIT; }

    watch = &thread_trap.page_watch[slot];
    if (LDG_UNLIKELY(watch->ready == LDG_TRUTH_TRUE)) { return LDG_ERR_EXISTS; }

    watch->addr = addr;
    watch->size = size;
    watch->base = addr - addr % page;
    watch->span = addr + size - watch->base;
    if (watch->span % page != 0) { watch->span += page - watch->span % page; }

    res = thread_trap_page_flag_get(watch->base, watch->span, &watch->orig);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    watch->access = access;
    watch->ready = LDG_TRUTH_TRUE;

    res = thread_trap_page_watch_en_set(watch, LDG_TRUTH_TRUE);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { watch->ready = LDG_TRUTH_FALSE; }

    return res;
}

uint32_t ldg_thread_trap_page_watch_disarm(uint32_t slot)
{
    thread_trap_page_watch_t *watch = 0x0;

    if (LDG_UNLIKELY(slot >= LDG_THREAD_TRAP_PAGE_WATCH_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    watch = &thread_trap.page_watch[slot];
    if (watch->ready != LDG_TRUTH_TRUE) { return LDG_ERR_NOT_FOUND; }

    watch->ready = LDG_TRUTH_FALSE;

    return thread_trap_page_watch_en_set(watch, LDG_TRUTH_FALSE);
}

uint32_t ldg_thread_trap_exit_arm(void)
{
    void (*func)(int32_t) = 0x0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(thread_trap.cb == 0x0)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(thread_trap.exit_ready == LDG_TRUTH_TRUE)) { return LDG_ERR_EXISTS; }

    func = _exit;
    res = ldg_mem_cpy(&thread_trap.exit_addr, &func, sizeof(func));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    thread_trap.exit_orig = *thread_trap.exit_addr;
    thread_trap.exit_ready = LDG_TRUTH_TRUE;

    res = thread_trap_exit_val_set(LDG_THREAD_TRAP_EXIT_BREAK_VAL);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { thread_trap.exit_ready = LDG_TRUTH_FALSE; }

    return res;
}

uint32_t ldg_thread_trap_exit_disarm(void)
{
    if (thread_trap.exit_ready != LDG_TRUTH_TRUE) { return LDG_ERR_NOT_FOUND; }

    thread_trap.exit_ready = LDG_TRUTH_FALSE;

    return thread_trap_exit_val_set(thread_trap.exit_orig);
}
