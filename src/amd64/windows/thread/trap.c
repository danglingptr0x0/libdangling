#include <stdint.h>
#include <windows.h>
#include <winternl.h>

#include <dangling/thread/trap.h>
#include <dangling/arch/atomic.h>
#include <dangling/core/bits.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/mem/cpy.h>
#include <dangling/sys/info.h>

#include "ctx.h"

#define LDG_THREAD_TRAP_CB_FIRST 1
#define LDG_THREAD_TRAP_EN_STEP 2
#define LDG_THREAD_TRAP_COND_BASE 16
#define LDG_THREAD_TRAP_COND_STEP 4
#define LDG_THREAD_TRAP_COND_MASK 0xFULL
#define LDG_THREAD_TRAP_COND_ACCESS_MASK 0x3ULL
#define LDG_THREAD_TRAP_COND_BREAK 0x0ULL
#define LDG_THREAD_TRAP_COND_WR 0x1ULL
#define LDG_THREAD_TRAP_COND_RD_WR 0x3ULL
#define LDG_THREAD_TRAP_LEN_BIT 2
#define LDG_THREAD_TRAP_LEN_WIDTH_MAX 0x2ULL
#define LDG_THREAD_TRAP_WIDTH_MAX 8
#define LDG_THREAD_TRAP_HIT_NONE 0
#define LDG_THREAD_TRAP_ADDR_NONE 0
#define LDG_THREAD_TRAP_STEP_MAX 64
#define LDG_THREAD_TRAP_STEP_ID_NONE 0
#define LDG_THREAD_TRAP_FAULT_ACCESS_WR 1
#define LDG_THREAD_TRAP_FAULT_ACCESS_EXEC 8
#define LDG_THREAD_TRAP_LIB L"ntdll.dll"
#define LDG_THREAD_TRAP_SYM_INFO_GET "NtQueryInformationThread"
#define LDG_THREAD_TRAP_SYM_EXIT "RtlExitUserProcess"
#define LDG_THREAD_TRAP_INFO_SUSPEND_CUNT 35
#define LDG_THREAD_TRAP_EXIT_BREAK_VAL 0xCCU

typedef NTSTATUS (NTAPI *thread_trap_info_get_cb_t)(HANDLE, ULONG, PVOID, ULONG, PULONG);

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

#define LDG_THREAD_TRAP_EXIT_CUNT 2
#define LDG_THREAD_TRAP_EXIT_PROC_IDX 1
#define LDG_THREAD_TRAP_SYM_PROC_EXIT "NtTerminateProcess"

typedef struct thread_trap_exit
{
    uint8_t *addr;
    uint8_t orig;
    uint8_t ready;
    uint8_t pudding[6];
} thread_trap_exit_t;

typedef struct thread_trap_state
{
    ldg_thread_trap_cb_t cb;
    void *content;
    void *handle;
    FARPROC info_sym;
    volatile uint64_t step_id[LDG_THREAD_TRAP_STEP_MAX];
    thread_trap_page_watch_t page_watch[LDG_THREAD_TRAP_PAGE_WATCH_MAX];
    thread_trap_exit_t exit[LDG_THREAD_TRAP_EXIT_CUNT];
    uint32_t kind_mask;
    uint8_t pudding[4];
} thread_trap_state_t;

static thread_trap_state_t thread_trap = { .cb = 0x0 };

static uint64_t thread_trap_en_bit_get(uint32_t slot)
{
    return (uint64_t)LDG_BIT(slot * LDG_THREAD_TRAP_EN_STEP);
}

static uint64_t thread_trap_cond_get(uint64_t val, uint32_t slot)
{
    return (val >> (LDG_THREAD_TRAP_COND_BASE + slot * LDG_THREAD_TRAP_COND_STEP)) & LDG_THREAD_TRAP_COND_MASK;
}

static void thread_trap_dr_set(CONTEXT *ctx, uint32_t slot, uint64_t addr)
{
    DWORD64 *dr = &ctx->Dr0;

    dr[slot] = (DWORD64)addr;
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
    DWORD orig = 0;
    DWORD flag = (DWORD)watch->orig;

    if (en == LDG_TRUTH_TRUE)
    {
        flag = PAGE_NOACCESS;
        if (watch->access == LDG_THREAD_TRAP_ACCESS_WR) { flag = PAGE_READONLY; }

        if (watch->access == LDG_THREAD_TRAP_ACCESS_WR && (watch->orig & (PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY | PAGE_EXECUTE_READ)) != 0) { flag = PAGE_EXECUTE_READ; }
    }

    if (LDG_UNLIKELY(!VirtualProtect((void *)(uintptr_t)watch->base, (SIZE_T)watch->span, flag, &orig))) { return LDG_ERR_DENIED; }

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

static uint32_t thread_trap_event_emit(uint32_t kind, uint32_t slot, uint64_t fault_addr, uint32_t access, uint32_t code, ldg_thread_regs_t *regs)
{
    ldg_thread_trap_event_t event = LDG_STRUCT_ZERO_INIT;
    ldg_thread_trap_cb_t cb = thread_trap.cb;

    if (!cb) { return LDG_ERR_NOT_INIT; }

    if ((thread_trap.kind_mask & (uint32_t)LDG_BIT(kind)) == 0) { return LDG_ERR_UNSUPPORTED; }

    event.thread_id = (uint64_t)GetCurrentThreadId();
    event.fault_addr = fault_addr;
    event.kind = kind;
    event.slot = slot;
    event.access = access;
    event.code = code;

    return cb(&event, regs, thread_trap.content);
}

static uint32_t thread_trap_exit_val_set(const thread_trap_exit_t *entry, uint8_t val)
{
    DWORD orig = 0;
    DWORD flag = 0;

    if (LDG_UNLIKELY(!VirtualProtect(entry->addr, sizeof(uint8_t), PAGE_EXECUTE_READWRITE, &orig))) { return LDG_ERR_DENIED; }

    *entry->addr = val;

    if (LDG_UNLIKELY(!VirtualProtect(entry->addr, sizeof(uint8_t), orig, &flag))) { return LDG_ERR_DENIED; }

    if (LDG_UNLIKELY(!FlushInstructionCache(GetCurrentProcess(), entry->addr, sizeof(uint8_t)))) { return LDG_ERR_DENIED; }

    return LDG_ERR_AOK;
}

static uint32_t thread_trap_exit_rst(void)
{
    uint32_t idx = 0;
    uint32_t res = 0;
    uint32_t ret = LDG_ERR_AOK;

    for (idx = 0; idx < LDG_THREAD_TRAP_EXIT_CUNT; idx++)
    {
        if (thread_trap.exit[idx].ready != LDG_TRUTH_TRUE) { continue; }

        thread_trap.exit[idx].ready = LDG_TRUTH_FALSE;
        res = thread_trap_exit_val_set(&thread_trap.exit[idx], thread_trap.exit[idx].orig);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { ret = LDG_ERR_DENIED; }
    }

    return ret;
}

static uint8_t thread_trap_exit_self_is(HANDLE proc)
{
    if (proc == 0x0 || proc == GetCurrentProcess()) { return LDG_TRUTH_TRUE; }

    if (GetProcessId(proc) == GetCurrentProcessId()) { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}

static LONG thread_trap_exit_event(CONTEXT *ctx, uint32_t idx)
{
    const thread_trap_exit_t *entry = &thread_trap.exit[idx];
    ldg_thread_regs_t regs = LDG_STRUCT_ZERO_INIT;
    uint32_t code = (uint32_t)ctx->Rcx;

    ctx->Rip = (DWORD64)(uintptr_t)entry->addr;
    if (thread_trap_exit_val_set(entry, entry->orig) != LDG_ERR_AOK) { return EXCEPTION_CONTINUE_SEARCH; }

    if (idx == LDG_THREAD_TRAP_EXIT_PROC_IDX)
    {
        code = (uint32_t)ctx->Rdx;
        if (thread_trap_exit_self_is((HANDLE)(uintptr_t)ctx->Rcx) != LDG_TRUTH_TRUE)
        {
            if (thread_trap_step_mark((uint64_t)GetCurrentThreadId()) == LDG_TRUTH_TRUE) { ctx->EFlags |= (DWORD)LDG_THREAD_TRAP_RFLAGS_STEP; }
            else { thread_trap.exit[idx].ready = LDG_TRUTH_FALSE; }

            return EXCEPTION_CONTINUE_EXECUTION;
        }
    }

    if (thread_trap_exit_rst() != LDG_ERR_AOK) { return EXCEPTION_CONTINUE_SEARCH; }

    thread_ctx_regs_ld(ctx, &regs);

    if (thread_trap_event_emit(LDG_THREAD_TRAP_EXIT, LDG_THREAD_TRAP_SLOT_NONE, regs.rip, LDG_THREAD_TRAP_ACCESS_EXEC, code, &regs) == LDG_ERR_AOK) { thread_ctx_regs_st(ctx, &regs); }

    return EXCEPTION_CONTINUE_EXECUTION;
}

static LONG thread_trap_page_watch_event(CONTEXT *ctx, uint32_t slot, uint64_t addr, uint32_t access, uint32_t code)
{
    const thread_trap_page_watch_t *watch = &thread_trap.page_watch[slot];
    ldg_thread_regs_t regs = LDG_STRUCT_ZERO_INIT;

    if (thread_trap_page_watch_en_set(watch, LDG_TRUTH_FALSE) != LDG_ERR_AOK) { return EXCEPTION_CONTINUE_SEARCH; }

    if (addr >= watch->addr && addr - watch->addr < watch->size)
    {
        thread_ctx_regs_ld(ctx, &regs);
        if (thread_trap_event_emit(LDG_THREAD_TRAP_PAGE_WATCH, slot, addr, access, code, &regs) == LDG_ERR_AOK) { thread_ctx_regs_st(ctx, &regs); }
    }

    if (thread_trap_step_mark((uint64_t)GetCurrentThreadId()) == LDG_TRUTH_TRUE) { ctx->EFlags |= (DWORD)LDG_THREAD_TRAP_RFLAGS_STEP; }

    return EXCEPTION_CONTINUE_EXECUTION;
}

static LONG thread_trap_step_event(CONTEXT *ctx, uint32_t *kind_out, uint32_t *slot_out)
{
    uint32_t idx = 0;

    *kind_out = LDG_THREAD_TRAP_STEP;
    *slot_out = LDG_THREAD_TRAP_SLOT_NONE;

    if (thread_trap_step_rst((uint64_t)GetCurrentThreadId()) == LDG_TRUTH_TRUE)
    {
        for (idx = 0; idx < LDG_THREAD_TRAP_PAGE_WATCH_MAX; idx++) { if (thread_trap.page_watch[idx].ready == LDG_TRUTH_TRUE && thread_trap_page_watch_en_set(&thread_trap.page_watch[idx], LDG_TRUTH_TRUE) != LDG_ERR_AOK) { thread_trap.page_watch[idx].ready = LDG_TRUTH_FALSE; } }

        for (idx = 0; idx < LDG_THREAD_TRAP_EXIT_CUNT; idx++) { if (thread_trap.exit[idx].ready == LDG_TRUTH_TRUE && thread_trap_exit_val_set(&thread_trap.exit[idx], LDG_THREAD_TRAP_EXIT_BREAK_VAL) != LDG_ERR_AOK) { thread_trap.exit[idx].ready = LDG_TRUTH_FALSE; } }

        ctx->Dr6 = LDG_THREAD_TRAP_HIT_NONE;
        return EXCEPTION_CONTINUE_EXECUTION;
    }

    for (idx = 0; idx < LDG_THREAD_TRAP_SLOT_MAX; idx++)
    {
        if ((ctx->Dr6 & (DWORD64)LDG_BIT(idx)) == 0 || (ctx->Dr7 & (DWORD64)thread_trap_en_bit_get(idx)) == 0) { continue; }

        *kind_out = LDG_THREAD_TRAP_WATCH;
        if ((thread_trap_cond_get((uint64_t)ctx->Dr7, idx) & LDG_THREAD_TRAP_COND_ACCESS_MASK) == LDG_THREAD_TRAP_COND_BREAK) { *kind_out = LDG_THREAD_TRAP_BREAK; }

        *slot_out = idx;
        break;
    }

    return EXCEPTION_CONTINUE_SEARCH;
}

static uint32_t thread_trap_fault_access_get(ULONG_PTR info)
{
    if (info == LDG_THREAD_TRAP_FAULT_ACCESS_WR) { return LDG_THREAD_TRAP_ACCESS_WR; }

    if (info == LDG_THREAD_TRAP_FAULT_ACCESS_EXEC) { return LDG_THREAD_TRAP_ACCESS_EXEC; }

    return LDG_THREAD_TRAP_ACCESS_RD;
}

static uint32_t thread_trap_kind_get(DWORD code)
{
    if (code == EXCEPTION_ILLEGAL_INSTRUCTION) { return LDG_THREAD_TRAP_ILLEGAL; }

    if (code == EXCEPTION_PRIV_INSTRUCTION) { return LDG_THREAD_TRAP_PRIV; }

    if (code == EXCEPTION_INT_DIVIDE_BY_ZERO) { return LDG_THREAD_TRAP_DIV; }

    if (code == EXCEPTION_STACK_OVERFLOW) { return LDG_THREAD_TRAP_STACK_OVERFLOW; }

    if (code == EXCEPTION_ACCESS_VIOLATION) { return LDG_THREAD_TRAP_FAULT; }

    if (code == EXCEPTION_SINGLE_STEP) { return LDG_THREAD_TRAP_STEP; }

    return LDG_THREAD_TRAP_KIND_CUNT;
}

static LONG CALLBACK thread_trap_event_cb(EXCEPTION_POINTERS *info)
{
    ldg_thread_regs_t regs = LDG_STRUCT_ZERO_INIT;
    const EXCEPTION_RECORD *desc = 0x0;
    CONTEXT *ctx = 0x0;
    uint64_t addr = 0;
    uint32_t kind = LDG_THREAD_TRAP_KIND_CUNT;
    uint32_t slot = LDG_THREAD_TRAP_SLOT_NONE;
    uint32_t access = LDG_THREAD_TRAP_ACCESS_NONE;

    if (!thread_trap.cb || !info || !info->ExceptionRecord || !info->ContextRecord) { return EXCEPTION_CONTINUE_SEARCH; }

    desc = info->ExceptionRecord;
    ctx = info->ContextRecord;

    if (desc->ExceptionCode == EXCEPTION_BREAKPOINT)
    {
        for (slot = 0; slot < LDG_THREAD_TRAP_EXIT_CUNT; slot++) { if (thread_trap.exit[slot].ready == LDG_TRUTH_TRUE && desc->ExceptionAddress == (void *)thread_trap.exit[slot].addr) { return thread_trap_exit_event(ctx, slot); } }

        return EXCEPTION_CONTINUE_SEARCH;
    }

    kind = thread_trap_kind_get(desc->ExceptionCode);
    if (kind == LDG_THREAD_TRAP_KIND_CUNT) { return EXCEPTION_CONTINUE_SEARCH; }

    if (kind == LDG_THREAD_TRAP_STEP && thread_trap_step_event(ctx, &kind, &slot) == EXCEPTION_CONTINUE_EXECUTION) { return EXCEPTION_CONTINUE_EXECUTION; }

    if (kind == LDG_THREAD_TRAP_FAULT)
    {
        access = thread_trap_fault_access_get(desc->ExceptionInformation[0]);
        addr = (uint64_t)desc->ExceptionInformation[1];
        slot = thread_trap_page_watch_find(addr);
        if (slot != LDG_THREAD_TRAP_SLOT_NONE) { return thread_trap_page_watch_event(ctx, slot, addr, access, (uint32_t)desc->ExceptionCode); }
    }

    thread_ctx_regs_ld(ctx, &regs);

    if (thread_trap_event_emit(kind, slot, addr, access, (uint32_t)desc->ExceptionCode, &regs) != LDG_ERR_AOK) { return EXCEPTION_CONTINUE_SEARCH; }

    if (kind == LDG_THREAD_TRAP_BREAK) { regs.rflags |= LDG_THREAD_TRAP_RFLAGS_RESUME; }

    thread_ctx_regs_st(ctx, &regs);
    if (kind == LDG_THREAD_TRAP_BREAK || kind == LDG_THREAD_TRAP_WATCH || kind == LDG_THREAD_TRAP_STEP) { ctx->Dr6 = LDG_THREAD_TRAP_HIT_NONE; }

    return EXCEPTION_CONTINUE_EXECUTION;
}

static uint8_t thread_trap_suspended_is(const ldg_thread_ref_t *thread)
{
    thread_trap_info_get_cb_t func = 0x0;
    FARPROC sym = thread_trap.info_sym;
    ULONG cunt = 0;
    uint32_t res = 0;

    if (thread->suspended == LDG_TRUTH_TRUE) { return LDG_TRUTH_TRUE; }

    if (LDG_UNLIKELY(!sym)) { return LDG_ERR_UNSUPPORTED; }

    res = ldg_mem_cpy(&func, &sym, sizeof(func));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return (uint8_t)res; }

    if (LDG_UNLIKELY(func((HANDLE)(uintptr_t)thread->handle, LDG_THREAD_TRAP_INFO_SUSPEND_CUNT, &cunt, sizeof(cunt), 0x0) < 0)) { return LDG_ERR_DENIED; }

    if (cunt != 0) { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}

static uint32_t thread_trap_slot_set(ldg_thread_ref_t *thread, uint32_t slot, uint64_t addr, uint64_t cond, uint8_t en)
{
    CONTEXT ctx = LDG_STRUCT_ZERO_INIT;
    uint64_t en_bit = 0;
    uint64_t mask = 0;
    uint32_t pos = 0;
    uint8_t suspended = LDG_TRUTH_FALSE;

    if (LDG_UNLIKELY(thread->outside == LDG_TRUTH_TRUE)) { return LDG_ERR_UNSUPPORTED; }

    if (LDG_UNLIKELY(thread_trap.cb == 0x0 || thread->live != LDG_TRUTH_TRUE)) { return LDG_ERR_NOT_INIT; }

    suspended = thread_trap_suspended_is(thread);
    if (LDG_UNLIKELY(suspended == LDG_TRUTH_FALSE)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(suspended != LDG_TRUTH_TRUE)) { return suspended; }

    ctx.ContextFlags = CONTEXT_DEBUG_REGISTERS;
    if (LDG_UNLIKELY(!GetThreadContext((HANDLE)(uintptr_t)thread->handle, &ctx))) { return LDG_ERR_DENIED; }

    en_bit = thread_trap_en_bit_get(slot);
    pos = LDG_THREAD_TRAP_COND_BASE + slot * LDG_THREAD_TRAP_COND_STEP;
    mask = LDG_THREAD_TRAP_COND_MASK << pos;

    if (en == LDG_TRUTH_TRUE && (ctx.Dr7 & (DWORD64)en_bit) != 0) { return LDG_ERR_EXISTS; }

    if (en != LDG_TRUTH_TRUE && (ctx.Dr7 & (DWORD64)en_bit) == 0) { return LDG_ERR_NOT_FOUND; }

    thread_trap_dr_set(&ctx, slot, addr);
    ctx.Dr7 &= ~(DWORD64)mask;

    if (en == LDG_TRUTH_TRUE) { ctx.Dr7 |= (DWORD64)en_bit | (DWORD64)(cond << pos); }
    else { ctx.Dr7 &= ~(DWORD64)en_bit; }

    if (LDG_UNLIKELY(!SetThreadContext((HANDLE)(uintptr_t)thread->handle, &ctx))) { return LDG_ERR_DENIED; }

    return LDG_ERR_AOK;
}

static uint32_t thread_trap_width_cond_get(uint32_t width, uint64_t *out)
{
    *out = 0;
    if (LDG_UNLIKELY(width == 0 || width > LDG_THREAD_TRAP_WIDTH_MAX || !LDG_IS_POW2(width))) { return LDG_ERR_FUNC_ARG_INVALID; }

    *out = width;
    (*out)--;
    if (width == LDG_THREAD_TRAP_WIDTH_MAX) { *out = LDG_THREAD_TRAP_LEN_WIDTH_MAX; }

    return LDG_ERR_AOK;
}

uint32_t ldg_thread_trap_init(ldg_thread_trap_cb_t cb, void *content)
{
    HMODULE lib = 0x0;

    if (LDG_UNLIKELY(!cb)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(thread_trap.cb != 0x0)) { return LDG_ERR_BUSY; }

    thread_trap.content = content;
    thread_trap.kind_mask = LDG_THREAD_TRAP_KIND_MASK_DEFAULT;
    thread_trap.info_sym = 0x0;
    thread_trap.cb = cb;

    lib = GetModuleHandleW(LDG_THREAD_TRAP_LIB);
    if (lib) { thread_trap.info_sym = GetProcAddress(lib, LDG_THREAD_TRAP_SYM_INFO_GET); }

    thread_trap.handle = AddVectoredExceptionHandler(LDG_THREAD_TRAP_CB_FIRST, thread_trap_event_cb);
    if (LDG_UNLIKELY(!thread_trap.handle))
    {
        thread_trap.cb = 0x0;
        return LDG_ERR_DENIED;
    }

    return LDG_ERR_AOK;
}

uint32_t ldg_thread_trap_shutdown(void)
{
    uint32_t ret = LDG_ERR_AOK;

    if (LDG_UNLIKELY(thread_trap.cb == 0x0)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(RemoveVectoredExceptionHandler(thread_trap.handle) == 0)) { ret = LDG_ERR_DENIED; }

    thread_trap.cb = 0x0;
    thread_trap.content = 0x0;
    thread_trap.handle = 0x0;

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
    ULONG cap = 0;

    if (LDG_UNLIKELY(!buff)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(size == 0 || size > MAXDWORD)) { return LDG_ERR_FUNC_ARG_INVALID; }

    cap = (ULONG)size;
    if (LDG_UNLIKELY(!SetThreadStackGuarantee(&cap))) { return LDG_ERR_DENIED; }

    return LDG_ERR_AOK;
}

uint32_t ldg_thread_trap_break_arm(ldg_thread_ref_t *thread, uint32_t slot, uint64_t addr)
{
    if (LDG_UNLIKELY(!thread)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(slot >= LDG_THREAD_TRAP_SLOT_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    return thread_trap_slot_set(thread, slot, addr, LDG_THREAD_TRAP_COND_BREAK, LDG_TRUTH_TRUE);
}

uint32_t ldg_thread_trap_break_disarm(ldg_thread_ref_t *thread, uint32_t slot)
{
    if (LDG_UNLIKELY(!thread)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(slot >= LDG_THREAD_TRAP_SLOT_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    return thread_trap_slot_set(thread, slot, LDG_THREAD_TRAP_ADDR_NONE, LDG_THREAD_TRAP_COND_BREAK, LDG_TRUTH_FALSE);
}

uint32_t ldg_thread_trap_watch_arm(ldg_thread_ref_t *thread, uint32_t slot, uint64_t addr, uint32_t width, uint32_t access)
{
    uint64_t cond = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!thread)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(slot >= LDG_THREAD_TRAP_SLOT_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    res = thread_trap_width_cond_get(width, &cond);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(addr % width != 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    cond <<= LDG_THREAD_TRAP_LEN_BIT;
    if (access == LDG_THREAD_TRAP_ACCESS_WR) { cond |= LDG_THREAD_TRAP_COND_WR; }
    else if (access == (LDG_THREAD_TRAP_ACCESS_RD | LDG_THREAD_TRAP_ACCESS_WR)) { cond |= LDG_THREAD_TRAP_COND_RD_WR; }
    else { return LDG_ERR_FUNC_ARG_INVALID; }

    return thread_trap_slot_set(thread, slot, addr, cond, LDG_TRUTH_TRUE);
}

uint32_t ldg_thread_trap_watch_disarm(ldg_thread_ref_t *thread, uint32_t slot)
{
    if (LDG_UNLIKELY(!thread)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(slot >= LDG_THREAD_TRAP_SLOT_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    return thread_trap_slot_set(thread, slot, LDG_THREAD_TRAP_ADDR_NONE, LDG_THREAD_TRAP_COND_BREAK, LDG_TRUTH_FALSE);
}

uint32_t ldg_thread_trap_page_watch_arm(uint32_t slot, uint64_t addr, uint64_t size, uint32_t access)
{
    MEMORY_BASIC_INFORMATION info = LDG_STRUCT_ZERO_INIT;
    thread_trap_page_watch_t *watch = 0x0;
    uint64_t page = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(slot >= LDG_THREAD_TRAP_PAGE_WATCH_MAX || size == 0 || addr > UINT64_MAX - size)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(access != LDG_THREAD_TRAP_ACCESS_WR && access != (LDG_THREAD_TRAP_ACCESS_RD | LDG_THREAD_TRAP_ACCESS_WR))) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(thread_trap.cb == 0x0)) { return LDG_ERR_NOT_INIT; }

    watch = &thread_trap.page_watch[slot];
    if (LDG_UNLIKELY(watch->ready == LDG_TRUTH_TRUE)) { return LDG_ERR_EXISTS; }

    res = ldg_sys_page_size_get(&page);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    watch->addr = addr;
    watch->size = size;
    watch->base = addr - addr % page;
    watch->span = addr + size - watch->base;
    if (watch->span % page != 0) { watch->span += page - watch->span % page; }

    if (LDG_UNLIKELY(VirtualQuery((void *)(uintptr_t)watch->base, &info, sizeof(info)) == 0)) { return LDG_ERR_DENIED; }

    if (LDG_UNLIKELY(info.State != MEM_COMMIT || (uint64_t)info.RegionSize < watch->span)) { return LDG_ERR_FUNC_ARG_INVALID; }

    watch->orig = (uint32_t)info.Protect;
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

static uint32_t thread_trap_exit_entry_arm(HMODULE lib, uint32_t idx)
{
    thread_trap_exit_t *entry = &thread_trap.exit[idx];
    FARPROC sym = 0x0;
    uint32_t res = 0;

    sym = GetProcAddress(lib, LDG_THREAD_TRAP_SYM_EXIT);
    if (idx == LDG_THREAD_TRAP_EXIT_PROC_IDX) { sym = GetProcAddress(lib, LDG_THREAD_TRAP_SYM_PROC_EXIT); }

    if (LDG_UNLIKELY(!sym)) { return LDG_ERR_UNSUPPORTED; }

    res = ldg_mem_cpy(&entry->addr, &sym, sizeof(sym));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    entry->orig = *entry->addr;
    entry->ready = LDG_TRUTH_TRUE;

    res = thread_trap_exit_val_set(entry, LDG_THREAD_TRAP_EXIT_BREAK_VAL);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { entry->ready = LDG_TRUTH_FALSE; }

    return res;
}

uint32_t ldg_thread_trap_exit_arm(void)
{
    HMODULE lib = 0x0;
    uint32_t idx = 0;
    uint32_t res = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(thread_trap.cb == 0x0)) { return LDG_ERR_NOT_INIT; }

    for (idx = 0; idx < LDG_THREAD_TRAP_EXIT_CUNT; idx++) { if (thread_trap.exit[idx].ready == LDG_TRUTH_TRUE) { return LDG_ERR_EXISTS; } }

    lib = GetModuleHandleW(LDG_THREAD_TRAP_LIB);
    if (LDG_UNLIKELY(!lib)) { return LDG_ERR_UNSUPPORTED; }

    for (idx = 0; ret == LDG_ERR_AOK && idx < LDG_THREAD_TRAP_EXIT_CUNT; idx++) { ret = thread_trap_exit_entry_arm(lib, idx); }

    if (ret == LDG_ERR_AOK) { return LDG_ERR_AOK; }

    res = thread_trap_exit_rst();
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ret;
}

uint32_t ldg_thread_trap_exit_disarm(void)
{
    uint32_t idx = 0;
    uint8_t found = LDG_TRUTH_FALSE;

    for (idx = 0; idx < LDG_THREAD_TRAP_EXIT_CUNT; idx++) { if (thread_trap.exit[idx].ready == LDG_TRUTH_TRUE) { found = LDG_TRUTH_TRUE; } }

    if (!found) { return LDG_ERR_NOT_FOUND; }

    return thread_trap_exit_rst();
}
