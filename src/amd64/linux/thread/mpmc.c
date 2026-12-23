#include <string.h>
#include <time.h>

#include <dangling/thread/mpmc.h>
#include <dangling/core/err.h>
#include <dangling/mem/secure.h>
#include <dangling/mem/alloc.h>
#include <dangling/core/macros.h>
#include <dangling/arch/amd64/atomic.h>
#include <dangling/arch/amd64/fence.h>
#include <dangling/arch/amd64/cpu.h>

#define MPMC_MAX_SPIN 1024
#define MPMC_WAIT_MAX_ITER 4096

static uint64_t mpmc_monotonic_ms_get(void)
{
    struct timespec ts = { 0 };

    if (LDG_UNLIKELY(clock_gettime(CLOCK_MONOTONIC, &ts) != 0)) { return UINT64_MAX; }

    return (uint64_t)ts.tv_sec * LDG_MS_PER_SEC + (uint64_t)ts.tv_nsec / LDG_NS_PER_MS;
}

static uint32_t mpmc_slot_get(ldg_mpmc_queue_t *queue, uint64_t idx, ldg_mpmc_slot_t **out)
{
    if (LDG_UNLIKELY(!queue || !queue->buff || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(idx >= queue->cap)) { return LDG_ERR_BOUNDS; }

    *out = (ldg_mpmc_slot_t *)(void *)(queue->buff + (idx * queue->slot_size));

    return LDG_ERR_AOK;
}

static uint8_t mpmc_cap_pow2_is(uint64_t cap)
{
    if (cap == 0) { return LDG_TRUTH_FALSE; }

    if ((cap & (cap - 1)) == 0) { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}

uint32_t ldg_mpmc_init(ldg_mpmc_queue_t *queue, uint64_t item_size, uint64_t cap)
{
    uint64_t idx = 0;
    uint64_t slot_data_offset = 0;
    ldg_mpmc_slot_t *slot = 0x0;
    uint32_t ret = 0;
    void *buff_tmp = 0x0;

    if (LDG_UNLIKELY(!queue)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(item_size == 0 || cap == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(mpmc_cap_pow2_is(cap) != LDG_TRUTH_TRUE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(memset(queue, 0, sizeof(ldg_mpmc_queue_t)) != queue)) { return LDG_ERR_MEM_BAD; }

    slot_data_offset = LDG_AMD64_CACHE_LN_WIDTH;
    if (LDG_UNLIKELY(item_size > UINT64_MAX - slot_data_offset)) { return LDG_ERR_OVERFLOW; }

    queue->slot_size = LDG_ALIGNED_UP(slot_data_offset + item_size);
    queue->item_size = item_size;
    queue->cap = cap;
    queue->mask = cap - 1;

    if (LDG_UNLIKELY(cap != 0 && queue->slot_size > UINT64_MAX / cap)) { return LDG_ERR_OVERFLOW; }

    ret = ldg_mem_alloc(queue->slot_size * cap, &buff_tmp);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    queue->buff = (uint8_t *)buff_tmp;

    if (LDG_UNLIKELY(memset(queue->buff, 0, queue->slot_size * cap) != queue->buff)) { ldg_mem_dealloc(queue->buff); queue->buff = 0x0; return LDG_ERR_MEM_BAD; }

    for (idx = 0; idx < cap; idx++)
    {
        if (LDG_UNLIKELY(mpmc_slot_get(queue, idx, &slot) != LDG_ERR_AOK)) { ldg_mem_dealloc(queue->buff); queue->buff = 0x0; return LDG_ERR_MEM_BAD; }

        ldg_atomic_uint64_st_set(&slot->seq, idx);
    }

    queue->hd = 0;
    queue->tail = 0;

    if (LDG_UNLIKELY(ldg_mut_init(&queue->wait_mut, LDG_TRUTH_FALSE) != LDG_ERR_AOK))
    {
        ldg_mem_dealloc(queue->buff);
        queue->buff = 0x0;
        return LDG_ERR_ALLOC_NULL;
    }

    if (LDG_UNLIKELY(ldg_cond_init(&queue->wait_cond, LDG_TRUTH_FALSE) != LDG_ERR_AOK))
    {
        ldg_mut_destroy(&queue->wait_mut);
        ldg_mem_dealloc(queue->buff);
        queue->buff = 0x0;
        return LDG_ERR_ALLOC_NULL;
    }

    return LDG_ERR_AOK;
}

uint32_t ldg_mpmc_shutdown(ldg_mpmc_queue_t *queue)
{
    uint32_t ret = LDG_ERR_AOK;

    if (LDG_UNLIKELY(!queue)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_cond_bcast(&queue->wait_cond);

    if (LDG_UNLIKELY(ldg_cond_destroy(&queue->wait_cond) != LDG_ERR_AOK && ret == LDG_ERR_AOK)) { ret = LDG_ERR_BUSY; }

    if (LDG_UNLIKELY(ldg_mut_destroy(&queue->wait_mut) != LDG_ERR_AOK && ret == LDG_ERR_AOK)) { ret = LDG_ERR_BUSY; }

    if (queue->buff)
    {
        if (LDG_UNLIKELY(ldg_mem_dealloc(queue->buff) != LDG_ERR_AOK && ret == LDG_ERR_AOK)) { ret = LDG_ERR_MEM_BAD; }

        queue->buff = 0x0;
    }

    queue->slot_size = 0;
    queue->item_size = 0;
    queue->cap = 0;
    queue->mask = 0;
    queue->hd = 0;
    queue->tail = 0;

    return ret;
}

uint32_t ldg_mpmc_push(ldg_mpmc_queue_t *queue, const void *item)
{
    uint64_t pos = 0;
    uint64_t seq = 0;
    uint32_t spin = 0;
    ldg_mpmc_slot_t *slot = 0x0;

    if (LDG_UNLIKELY(!queue || !item)) { return LDG_ERR_FUNC_ARG_NULL; }

    for (spin = 0; spin < MPMC_MAX_SPIN; spin++)
    {
        pos = ldg_atomic_uint64_ld_get(&queue->hd);
        if (LDG_UNLIKELY(pos > UINT64_MAX - queue->cap)) { return LDG_ERR_OVERFLOW; }

        if (LDG_UNLIKELY(mpmc_slot_get(queue, pos & queue->mask, &slot) != LDG_ERR_AOK)) { return LDG_ERR_MEM_BAD; }

        seq = ldg_atomic_uint64_ld_get(&slot->seq);

        if (seq == pos) { if (ldg_atomic_uint64_cas_is(&queue->hd, &pos, pos + 1) == LDG_TRUTH_TRUE) { break; } }
        else if (seq < pos) { return LDG_ERR_FULL; }
        else { ldg_cpu_spin(); }
    }

    if (LDG_UNLIKELY(spin >= MPMC_MAX_SPIN)) { return LDG_ERR_AGAIN; }

    if (LDG_UNLIKELY(ldg_mem_secure_cpy(slot->data, item, queue->item_size) != LDG_ERR_AOK)) { return LDG_ERR_MEM_BAD; }

    ldg_atomic_uint64_st_set(&slot->seq, pos + 1);

    ldg_cond_sig(&queue->wait_cond);

    return LDG_ERR_AOK;
}

uint32_t ldg_mpmc_pop(ldg_mpmc_queue_t *queue, void *item_out)
{
    uint64_t pos = 0;
    uint64_t seq = 0;
    uint32_t spin = 0;
    ldg_mpmc_slot_t *slot = 0x0;

    if (LDG_UNLIKELY(!queue || !item_out)) { return LDG_ERR_FUNC_ARG_NULL; }

    for (spin = 0; spin < MPMC_MAX_SPIN; spin++)
    {
        pos = ldg_atomic_uint64_ld_get(&queue->tail);
        if (LDG_UNLIKELY(pos > UINT64_MAX - queue->cap)) { return LDG_ERR_OVERFLOW; }

        if (LDG_UNLIKELY(mpmc_slot_get(queue, pos & queue->mask, &slot) != LDG_ERR_AOK)) { return LDG_ERR_MEM_BAD; }

        seq = ldg_atomic_uint64_ld_get(&slot->seq);

        if (seq == pos + 1) { if (ldg_atomic_uint64_cas_is(&queue->tail, &pos, pos + 1) == LDG_TRUTH_TRUE) { break; } }
        else if (seq < pos + 1) { return LDG_ERR_EMPTY; }
        else { ldg_cpu_spin(); }
    }

    if (LDG_UNLIKELY(spin >= MPMC_MAX_SPIN)) { return LDG_ERR_AGAIN; }

    if (LDG_UNLIKELY(ldg_mem_secure_cpy(item_out, slot->data, queue->item_size) != LDG_ERR_AOK)) { return LDG_ERR_MEM_BAD; }

    ldg_atomic_uint64_st_set(&slot->seq, pos + queue->cap);

    return LDG_ERR_AOK;
}

uint32_t ldg_mpmc_wait(ldg_mpmc_queue_t *queue, void *item_out, uint64_t timeout_ms)
{
    uint32_t ret = 0;
    uint32_t iter = 0;
    uint64_t deadline_ms = 0;
    uint64_t now_ms = 0;
    uint64_t remaining = 0;

    if (LDG_UNLIKELY(!queue || !item_out)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_mpmc_pop(queue, item_out);
    if (ret == LDG_ERR_AOK) { return LDG_ERR_AOK; }

    if (LDG_UNLIKELY(ret != LDG_ERR_EMPTY)) { return ret; }

    now_ms = mpmc_monotonic_ms_get();
    if (LDG_UNLIKELY(now_ms == UINT64_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(timeout_ms > UINT64_MAX - now_ms)) { deadline_ms = UINT64_MAX; }
    else { deadline_ms = now_ms + timeout_ms; }

    ret = ldg_mut_lock(&queue->wait_mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_BUSY; }

    for (iter = 0; iter < MPMC_WAIT_MAX_ITER; iter++)
    {
        ret = ldg_mpmc_pop(queue, item_out);
        if (ret == LDG_ERR_AOK) { break; }

        if (LDG_UNLIKELY(ret != LDG_ERR_EMPTY)) { ldg_mut_unlock(&queue->wait_mut); return ret; }

        now_ms = mpmc_monotonic_ms_get();
        if (now_ms >= deadline_ms) { ldg_mut_unlock(&queue->wait_mut); return LDG_ERR_TIMEOUT; }

        remaining = deadline_ms - now_ms;

        if (ldg_cond_timedwait(&queue->wait_cond, &queue->wait_mut, remaining) != LDG_ERR_AOK)
        {
            ldg_mut_unlock(&queue->wait_mut);
            return LDG_ERR_TIMEOUT;
        }
    }

    if (LDG_UNLIKELY(iter >= MPMC_WAIT_MAX_ITER)) { ldg_mut_unlock(&queue->wait_mut); return LDG_ERR_TIMEOUT; }

    ldg_mut_unlock(&queue->wait_mut);

    return LDG_ERR_AOK;
}

uint64_t ldg_mpmc_cunt_get(const ldg_mpmc_queue_t *queue)
{
    uint64_t hd = 0;
    uint64_t tail = 0;

    if (LDG_UNLIKELY(!queue)) { return UINT64_MAX; }

    hd = ldg_atomic_uint64_ld_get(&queue->hd);
    tail = ldg_atomic_uint64_ld_get(&queue->tail);

    if (hd >= tail) { return hd - tail; }

    return 0;
}

uint8_t ldg_mpmc_empty_is(const ldg_mpmc_queue_t *queue)
{
    if (LDG_UNLIKELY(!queue)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (ldg_atomic_uint64_ld_get(&queue->hd) == ldg_atomic_uint64_ld_get(&queue->tail)) { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}

uint8_t ldg_mpmc_full_is(const ldg_mpmc_queue_t *queue)
{
    uint64_t hd = 0;
    uint64_t tail = 0;

    if (LDG_UNLIKELY(!queue)) { return LDG_ERR_FUNC_ARG_NULL; }

    hd = ldg_atomic_uint64_ld_get(&queue->hd);
    tail = ldg_atomic_uint64_ld_get(&queue->tail);

    if (hd < tail) { return LDG_TRUTH_FALSE; }

    if ((hd - tail) >= queue->cap) { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}
