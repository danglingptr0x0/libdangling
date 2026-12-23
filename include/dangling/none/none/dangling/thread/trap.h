#ifndef LDG_THREAD_TRAP_H
#define LDG_THREAD_TRAP_H

#include <stdint.h>
#include <dangling/core/macros.h>
#include <dangling/thread/ref.h>

#define LDG_THREAD_TRAP_SLOT_MAX 4
#define LDG_THREAD_TRAP_SLOT_NONE UINT32_MAX
#define LDG_THREAD_TRAP_RFLAGS_STEP 0x100ULL
#define LDG_THREAD_TRAP_RFLAGS_RESUME 0x10000ULL

typedef enum ldg_thread_trap_kind
{
    LDG_THREAD_TRAP_BREAK = 0,
    LDG_THREAD_TRAP_STEP,
    LDG_THREAD_TRAP_ILLEGAL,
    LDG_THREAD_TRAP_FAULT,
    LDG_THREAD_TRAP_DIV,
    LDG_THREAD_TRAP_PRIV,
    LDG_THREAD_TRAP_STACK_OVERFLOW,
    LDG_THREAD_TRAP_WATCH,
    LDG_THREAD_TRAP_PAGE_WATCH,
    LDG_THREAD_TRAP_EXIT,
    LDG_THREAD_TRAP_KIND_CUNT
} ldg_thread_trap_kind_t;

#define LDG_THREAD_TRAP_ACCESS_NONE 0x0U
#define LDG_THREAD_TRAP_ACCESS_RD 0x1U
#define LDG_THREAD_TRAP_ACCESS_WR 0x2U
#define LDG_THREAD_TRAP_ACCESS_EXEC 0x4U
#define LDG_THREAD_TRAP_PAGE_WATCH_MAX 8
#define LDG_THREAD_TRAP_KIND_MASK_DEFAULT 0x7U

typedef struct ldg_thread_trap_event
{
    uint64_t thread_id;
    uint64_t fault_addr;
    uint32_t kind;
    uint32_t slot;
    uint32_t access;
    uint32_t code;
} ldg_thread_trap_event_t;

typedef uint32_t (*ldg_thread_trap_cb_t)(const ldg_thread_trap_event_t *event, ldg_thread_regs_t *regs, void *content);

LDG_EXPORT uint32_t ldg_thread_trap_init(ldg_thread_trap_cb_t cb, void *content);
LDG_EXPORT uint32_t ldg_thread_trap_kind_mask_set(uint32_t mask);
LDG_EXPORT uint32_t ldg_thread_trap_stack_set(void *buff, uint64_t size);
LDG_EXPORT uint32_t ldg_thread_trap_watch_arm(ldg_thread_ref_t *thread, uint32_t slot, uint64_t addr, uint32_t width, uint32_t access);
LDG_EXPORT uint32_t ldg_thread_trap_watch_disarm(ldg_thread_ref_t *thread, uint32_t slot);
LDG_EXPORT uint32_t ldg_thread_trap_page_watch_arm(uint32_t slot, uint64_t addr, uint64_t size, uint32_t access);
LDG_EXPORT uint32_t ldg_thread_trap_page_watch_disarm(uint32_t slot);
LDG_EXPORT uint32_t ldg_thread_trap_exit_arm(void);
LDG_EXPORT uint32_t ldg_thread_trap_exit_disarm(void);
LDG_EXPORT uint32_t ldg_thread_trap_shutdown(void);
LDG_EXPORT uint32_t ldg_thread_trap_break_arm(ldg_thread_ref_t *thread, uint32_t slot, uint64_t addr);
LDG_EXPORT uint32_t ldg_thread_trap_break_disarm(ldg_thread_ref_t *thread, uint32_t slot);

#endif
