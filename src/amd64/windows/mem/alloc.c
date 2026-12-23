#include <malloc.h>
#include <string.h>
#include <inttypes.h>
#include <windows.h>

#if !defined(_WIN64)
#error "32-bit Windows not supported; size_t truncation hazard"
#endif

#include <dangling/mem/alloc.h>
#include <dangling/mem/mem.h>
#include <dangling/mem/secure.h>
#include <dangling/core/err.h>
#include <dangling/core/arith.h>
#include <dangling/thread/sync.h>
#include <dangling/core/macros.h>
#include <dangling/arch/amd64/atomic.h>
#include <dangling/arch/amd64/fence.h>
#include <dangling/arch/amd64/cpu.h>
#include <dangling/str/fmt.h>

#define LDG_MEM_LEAK_FMT "mem: leak; addr: %p; size: %u64\n"
#define LDG_MEM_LEAK_LN_CAP 96
#define LDG_MEM_POOL_OP_STEP 1U

typedef struct ldg_mem_hdr
{
    uint64_t sentinel_front;
    struct ldg_mem_hdr *next;
    struct ldg_mem_hdr *prev;
    uint64_t size;
    uint64_t total_size;
    uint8_t pudding[24];
} LDG_ALIGNED ldg_mem_hdr_t;

typedef struct ldg_mem_state
{
    ldg_mem_hdr_t *alloc_list;
    ldg_mem_stats_t stats;
    uint8_t is_init;
    uint8_t is_locked;
    uint8_t pudding[54];
} LDG_ALIGNED ldg_mem_state_t;

static ldg_mem_state_t g_mem = { .is_init = LDG_TRUTH_FALSE, .is_locked = LDG_TRUTH_FALSE };
static ldg_mut_t g_mem_mut = { .is_init = LDG_TRUTH_FALSE };

static uint32_t ldg_mem_unlocked_leaks_dump(void)
{
    char ln[LDG_MEM_LEAK_LN_CAP] = LDG_ARR_ZERO_INIT;
    ldg_mem_hdr_t *hdr = 0x0;
    uint64_t leak_cunt = 0;
    uint64_t max_walk = 0;
    uint64_t ln_len = 0;
    DWORD written = 0;
    uint32_t ret = 0;

    max_walk = g_mem.stats.active_alloc_cunt;
    hdr = g_mem.alloc_list;
    while (hdr)
    {
        leak_cunt++;
        if (LDG_UNLIKELY(leak_cunt > max_walk)) { return LDG_ERR_MEM_CORRUPTION; }

        if (LDG_UNLIKELY(hdr->sentinel_front != LDG_MEM_SENTINEL)) { return LDG_ERR_MEM_CORRUPTION; }

        ret = ldg_str_fmt(ln, (uint64_t)sizeof(ln), &ln_len, LDG_MEM_LEAK_FMT, (void *)((uint8_t *)hdr + sizeof(ldg_mem_hdr_t)), hdr->size);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

        if (LDG_UNLIKELY(!WriteFile(GetStdHandle(STD_ERROR_HANDLE), ln, (DWORD)ln_len, &written, 0x0))) { return LDG_ERR_IO_WR; }

        hdr = hdr->next;
    }

    return LDG_ERR_AOK;
}

static uint32_t ldg_mem_sentinel_wr(uint8_t *user_ptr, uint64_t size)
{
    uint64_t sentinel = LDG_MEM_SENTINEL;

    if (LDG_UNLIKELY(!user_ptr)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(ldg_mem_secure_cpy(user_ptr + size, &sentinel, (uint64_t)sizeof(uint64_t)) != LDG_ERR_AOK)) { return LDG_ERR_MEM_BAD; }

    return LDG_ERR_AOK;
}

static uint32_t ldg_mem_sentinel_back_ck(const ldg_mem_hdr_t *hdr)
{
    uint8_t *user_ptr = 0x0;
    uint64_t sentinel = 0;

    if (LDG_UNLIKELY(!hdr)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(hdr->sentinel_front != LDG_MEM_SENTINEL)) { return LDG_ERR_MEM_CORRUPTION; }

    user_ptr = (uint8_t *)(uintptr_t)hdr + (uint64_t)sizeof(ldg_mem_hdr_t);
    if (LDG_UNLIKELY(ldg_mem_secure_cpy(&sentinel, user_ptr + hdr->size, (uint64_t)sizeof(uint64_t)) != LDG_ERR_AOK)) { return LDG_ERR_MEM_BAD; }

    if (LDG_UNLIKELY(sentinel != LDG_MEM_SENTINEL)) { return LDG_ERR_MEM_BAD; }

    return LDG_ERR_AOK;
}

static uint32_t ldg_mem_hdr_find(const void *ptr, ldg_mem_hdr_t **out)
{
    ldg_mem_hdr_t *hdr = 0x0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;

    if (LDG_UNLIKELY(!ptr)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY((uintptr_t)ptr < (uint64_t)sizeof(ldg_mem_hdr_t))) { return LDG_ERR_FUNC_ARG_INVALID; }

    hdr = (ldg_mem_hdr_t *)(void *)((uint8_t *)(uintptr_t)ptr - (uint64_t)sizeof(ldg_mem_hdr_t));

    if (LDG_UNLIKELY(hdr->sentinel_front != LDG_MEM_SENTINEL)) { return LDG_ERR_MEM_CORRUPTION; }

    *out = hdr;

    return LDG_ERR_AOK;
}

static uint32_t ldg_mem_unlocked_alloc(uint64_t size, void **out)
{
    ldg_mem_hdr_t *hdr = 0x0;
    uint8_t *raw = 0x0;
    uint8_t *user_ptr = 0x0;
    void *raw_tmp = 0x0;
    uint64_t total_size = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;

    if (LDG_UNLIKELY(size == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(g_mem.is_init != LDG_TRUTH_TRUE)) { LDG_ERRLOG_ERR("mem: subsystem not init"); return LDG_ERR_NOT_INIT; }

    ret = ldg_arith_uint64_add((uint64_t)sizeof(ldg_mem_hdr_t), size, &total_size);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_OVERFLOW; }

    ret = ldg_arith_uint64_add(total_size, (uint64_t)sizeof(uint64_t), &total_size);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_OVERFLOW; }

    ret = ldg_arith_uint64_add(total_size, (uint64_t)(LDG_AMD64_CACHE_LN_WIDTH - 1), &total_size);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_OVERFLOW; }

    total_size &= ~((uint64_t)LDG_AMD64_CACHE_LN_WIDTH - 1);

    raw_tmp = _aligned_malloc((size_t)total_size, LDG_AMD64_CACHE_LN_WIDTH);
    if (LDG_UNLIKELY(!raw_tmp)) { return LDG_ERR_ALLOC_NULL; }

    raw = (uint8_t *)raw_tmp;

    if (LDG_UNLIKELY(memset(raw, 0, total_size) != raw))
    {
        _aligned_free(raw);
        return LDG_ERR_MEM_BAD;
    }

    hdr = (ldg_mem_hdr_t *)(void *)raw;
    user_ptr = raw + (uint64_t)sizeof(ldg_mem_hdr_t);

    hdr->sentinel_front = LDG_MEM_SENTINEL;
    hdr->size = size;
    hdr->total_size = total_size;
    hdr->next = g_mem.alloc_list;
    hdr->prev = 0x0;

    ret = ldg_mem_sentinel_wr(user_ptr, size);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        _aligned_free(raw);
        return ret;
    }

    {
        uint64_t new_bytes = 0;
        ret = ldg_arith_uint64_add(g_mem.stats.bytes_alloc, size, &new_bytes);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
        {
            _aligned_free(raw);
            return LDG_ERR_OVERFLOW;
        }

        if (g_mem.alloc_list) { g_mem.alloc_list->prev = hdr; }

        g_mem.alloc_list = hdr;
        g_mem.stats.bytes_alloc = new_bytes;
    }
    g_mem.stats.alloc_cunt++;
    g_mem.stats.active_alloc_cunt++;

    if (g_mem.stats.bytes_alloc > g_mem.stats.bytes_peak) { g_mem.stats.bytes_peak = g_mem.stats.bytes_alloc; }

    *out = user_ptr;

    return LDG_ERR_AOK;
}

static uint32_t ldg_mem_unlocked_dealloc(void *ptr)
{
    ldg_mem_hdr_t *hdr = 0x0;
    uint64_t poison_len = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!ptr)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(g_mem.is_init != LDG_TRUTH_TRUE)) { LDG_ERRLOG_ERR("mem: subsystem not init"); return LDG_ERR_NOT_INIT; }

    ret = ldg_mem_hdr_find(ptr, &hdr);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_MEM_CORRUPTION; }

    ret = ldg_mem_sentinel_back_ck(hdr);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_MEM_CORRUPTION; }

    if (LDG_UNLIKELY(hdr->size > g_mem.stats.bytes_alloc)) { return LDG_ERR_MEM_CORRUPTION; }

    if (LDG_UNLIKELY(g_mem.stats.active_alloc_cunt == 0)) { return LDG_ERR_MEM_CORRUPTION; }

    ret = ldg_arith_uint64_add((uint64_t)sizeof(ldg_mem_hdr_t), hdr->size, &poison_len);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_MEM_CORRUPTION; }

    ret = ldg_arith_uint64_add(poison_len, (uint64_t)sizeof(uint64_t), &poison_len);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_MEM_CORRUPTION; }

    if (LDG_UNLIKELY(poison_len > hdr->total_size)) { return LDG_ERR_MEM_CORRUPTION; }

    if (hdr->prev) { hdr->prev->next = hdr->next; }
    else { g_mem.alloc_list = hdr->next; }

    if (hdr->next) { hdr->next->prev = hdr->prev; }

    g_mem.stats.bytes_alloc -= hdr->size;
    g_mem.stats.dealloc_cunt++;
    g_mem.stats.active_alloc_cunt--;

    memset((uint8_t *)ptr - (uint64_t)sizeof(ldg_mem_hdr_t), LDG_MEM_POISON_BYTE, poison_len);

    _aligned_free(hdr);

    return LDG_ERR_AOK;
}

uint32_t ldg_mem_init(void)
{
    uint32_t ret = 0;

    if (g_mem_mut.is_init != LDG_TRUTH_TRUE)
    {
        ret = ldg_mut_init(&g_mem_mut, LDG_TRUTH_FALSE);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
    }

    ret = ldg_mut_lock(&g_mem_mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (g_mem.is_init == LDG_TRUTH_TRUE) { ldg_mut_unlock(&g_mem_mut); return LDG_ERR_AOK; }

    if (LDG_UNLIKELY(memset(&g_mem, 0, (uint64_t)sizeof(ldg_mem_state_t)) != &g_mem))
    {
        ldg_mut_unlock(&g_mem_mut);
        return LDG_ERR_MEM_BAD;
    }

    g_mem.is_init = LDG_TRUTH_TRUE;

    ldg_mut_unlock(&g_mem_mut);

    return LDG_ERR_AOK;
}

uint32_t ldg_mem_shutdown(void)
{
    uint32_t ret = 0;

    ret = ldg_mut_lock(&g_mem_mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(g_mem.is_init != LDG_TRUTH_TRUE))
    {
        LDG_ERRLOG_ERR("mem: subsystem not init");
        ldg_mut_unlock(&g_mem_mut);
        return LDG_ERR_NOT_INIT;
    }

    if (LDG_UNLIKELY(g_mem.stats.active_alloc_cunt > 0))
    {
        ret = ldg_mem_unlocked_leaks_dump();

        ldg_mut_unlock(&g_mem_mut);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

        return LDG_ERR_BUSY;
    }

    if (LDG_UNLIKELY(memset(&g_mem, 0, (uint64_t)sizeof(ldg_mem_state_t)) != &g_mem))
    {
        ldg_mut_unlock(&g_mem_mut);
        return LDG_ERR_MEM_BAD;
    }

    ldg_mut_unlock(&g_mem_mut);

    return LDG_ERR_AOK;
}

uint32_t ldg_mem_lock(void)
{
    uint32_t ret = 0;

    ret = ldg_mut_lock(&g_mem_mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(g_mem.is_init != LDG_TRUTH_TRUE))
    {
        LDG_ERRLOG_ERR("mem: subsystem not init");
        ldg_mut_unlock(&g_mem_mut);
        return LDG_ERR_NOT_INIT;
    }

    g_mem.is_locked = LDG_TRUTH_TRUE;

    ldg_mut_unlock(&g_mem_mut);

    return LDG_ERR_AOK;
}

uint8_t ldg_mem_locked_is(void)
{
    uint8_t locked = 0;
    uint32_t ret = 0;

    ret = ldg_mut_lock(&g_mem_mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return (uint8_t)ret; }

    if (LDG_UNLIKELY(g_mem.is_init != LDG_TRUTH_TRUE))
    {
        LDG_ERRLOG_ERR("mem: subsystem not init");
        ldg_mut_unlock(&g_mem_mut);
        return (uint8_t)LDG_ERR_NOT_INIT;
    }

    locked = g_mem.is_locked;
    ldg_mut_unlock(&g_mem_mut);

    if (locked) { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}

uint32_t ldg_mem_alloc(uint64_t size, void **out)
{
    uint32_t ret = 0;

    ret = ldg_mut_lock(&g_mem_mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(g_mem.is_locked == LDG_TRUTH_TRUE)) { ldg_mut_unlock(&g_mem_mut); return LDG_ERR_DENIED; }

    ret = ldg_mem_unlocked_alloc(size, out);

    ldg_mut_unlock(&g_mem_mut);

    return ret;
}

uint32_t ldg_mem_fd_alloc(uint64_t size, void **out)
{
    uint32_t ret = 0;

    ret = ldg_mut_lock(&g_mem_mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_mem_unlocked_alloc(size, out);

    ldg_mut_unlock(&g_mem_mut);

    return ret;
}

uint32_t ldg_mem_realloc(void *ptr, uint64_t size, void **out)
{
    ldg_mem_hdr_t *hdr = 0x0;
    void *new_ptr = 0x0;
    uint64_t cpy_size = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;

    if (LDG_UNLIKELY(size == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(!ptr)) { return ldg_mem_alloc(size, out); }

    ret = ldg_mut_lock(&g_mem_mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(g_mem.is_init != LDG_TRUTH_TRUE))
    {
        LDG_ERRLOG_ERR("mem: subsystem not init");
        ldg_mut_unlock(&g_mem_mut);
        return LDG_ERR_NOT_INIT;
    }

    if (LDG_UNLIKELY(g_mem.is_locked == LDG_TRUTH_TRUE))
    {
        ldg_mut_unlock(&g_mem_mut);
        return LDG_ERR_DENIED;
    }

    ret = ldg_mem_hdr_find(ptr, &hdr);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        ldg_mut_unlock(&g_mem_mut);
        return LDG_ERR_MEM_CORRUPTION;
    }

    ret = ldg_mem_sentinel_back_ck(hdr);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        ldg_mut_unlock(&g_mem_mut);
        return LDG_ERR_MEM_CORRUPTION;
    }

    ret = ldg_mem_unlocked_alloc(size, &new_ptr);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        ldg_mut_unlock(&g_mem_mut);
        return ret;
    }

    cpy_size = (hdr->size < size) ? hdr->size : size;
    if (LDG_UNLIKELY(ldg_mem_secure_cpy(new_ptr, ptr, cpy_size) != LDG_ERR_AOK))
    {
        ldg_mem_unlocked_dealloc(new_ptr);
        ldg_mut_unlock(&g_mem_mut);
        return LDG_ERR_MEM_BAD;
    }

    ret = ldg_mem_unlocked_dealloc(ptr);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        ldg_mem_unlocked_dealloc(new_ptr);
        *out = ptr;
        ldg_mut_unlock(&g_mem_mut);
        return ret;
    }

    *out = new_ptr;

    ldg_mut_unlock(&g_mem_mut);

    return LDG_ERR_AOK;
}

uint32_t ldg_mem_dealloc(void *ptr)
{
    uint32_t ret = 0;

    ret = ldg_mut_lock(&g_mem_mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_mem_unlocked_dealloc(ptr);

    ldg_mut_unlock(&g_mem_mut);

    return ret;
}

static uint32_t ldg_mem_pool_op_lock(ldg_mem_pool_t *pool)
{
    uint32_t ret = 0;

    ldg_atomic_uint32_add_get(&pool->active_op_cunt, LDG_MEM_POOL_OP_STEP);
    ldg_fence_full();

    if (LDG_UNLIKELY(ldg_atomic_uint8_ld_get(&pool->is_destroying) == LDG_TRUTH_TRUE))
    {
        ldg_atomic_uint32_sub_get(&pool->active_op_cunt, LDG_MEM_POOL_OP_STEP);
        return LDG_ERR_INVALID;
    }

    ret = ldg_mut_lock(&pool->mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        ldg_atomic_uint32_sub_get(&pool->active_op_cunt, LDG_MEM_POOL_OP_STEP);
        return ret;
    }

    return LDG_ERR_AOK;
}

static uint32_t ldg_mem_pool_op_unlock(ldg_mem_pool_t *pool)
{
    uint32_t ret = 0;

    ret = ldg_mut_unlock(&pool->mut);
    ldg_atomic_uint32_sub_get(&pool->active_op_cunt, LDG_MEM_POOL_OP_STEP);

    return ret;
}

uint32_t ldg_mem_pool_create(uint64_t item_size, uint64_t cap, ldg_mem_pool_t **out)
{
    ldg_mem_pool_t *pool = 0x0;
    void *pool_tmp = 0x0;
    void *buff = 0x0;
    uint64_t aligned_item_size = 0;
    uint64_t buff_size = 0;
    uint64_t idx = 0;
    uint8_t *item = 0x0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;

    if (LDG_UNLIKELY(cap == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    ret = ldg_mut_lock(&g_mem_mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(g_mem.is_init != LDG_TRUTH_TRUE))
    {
        LDG_ERRLOG_ERR("mem: subsystem not init");
        ldg_mut_unlock(&g_mem_mut);
        return LDG_ERR_NOT_INIT;
    }

    if (LDG_UNLIKELY(g_mem.is_locked == LDG_TRUTH_TRUE)) { ldg_mut_unlock(&g_mem_mut); return LDG_ERR_DENIED; }

    if (LDG_UNLIKELY(g_mem.stats.pool_cunt >= LDG_MEM_POOL_MAX))
    {
        ldg_mut_unlock(&g_mem_mut);
        return LDG_ERR_FULL;
    }

    ret = ldg_mem_unlocked_alloc((uint64_t)sizeof(ldg_mem_pool_t), &pool_tmp);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        ldg_mut_unlock(&g_mem_mut);
        return ret;
    }

    pool = (ldg_mem_pool_t *)pool_tmp;

    if (item_size == 0)
    {
        ret = ldg_mem_unlocked_alloc(cap, &buff);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
        {
            ldg_mem_unlocked_dealloc(pool);
            ldg_mut_unlock(&g_mem_mut);
            return LDG_ERR_ALLOC_NULL;
        }

        pool->buff = buff;
        pool->free_list = 0x0;
        pool->item_size = 0;
        pool->cap = cap;
        pool->alloc_cunt = 0;
        pool->buff_size = cap;
        pool->mode.bump_offset = 0;
        pool->is_var = LDG_TRUTH_TRUE;
        pool->is_destroying = LDG_TRUTH_FALSE;

        ret = ldg_mut_init(&pool->mut, LDG_TRUTH_FALSE);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
        {
            ldg_mem_unlocked_dealloc(buff);
            ldg_mem_unlocked_dealloc(pool);
            ldg_mut_unlock(&g_mem_mut);
            return ret;
        }

        g_mem.stats.pool_cunt++;
        ldg_mut_unlock(&g_mem_mut);

        *out = pool;

        return LDG_ERR_AOK;
    }

    ret = ldg_arith_uint64_add(item_size, (uint64_t)sizeof(void *), &aligned_item_size);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        ldg_mem_unlocked_dealloc(pool);
        ldg_mut_unlock(&g_mem_mut);
        return LDG_ERR_OVERFLOW;
    }

    ret = ldg_arith_uint64_add(aligned_item_size, (uint64_t)(LDG_AMD64_CACHE_LN_WIDTH - 1), &aligned_item_size);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        ldg_mem_unlocked_dealloc(pool);
        ldg_mut_unlock(&g_mem_mut);
        return LDG_ERR_OVERFLOW;
    }

    aligned_item_size &= ~((uint64_t)LDG_AMD64_CACHE_LN_WIDTH - 1);

    if (LDG_UNLIKELY(ldg_arith_uint64_mul(aligned_item_size, cap, &buff_size) != LDG_ERR_AOK))
    {
        ldg_mem_unlocked_dealloc(pool);
        ldg_mut_unlock(&g_mem_mut);
        return LDG_ERR_OVERFLOW;
    }

    ret = ldg_mem_unlocked_alloc(buff_size, &buff);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        ldg_mem_unlocked_dealloc(pool);
        ldg_mut_unlock(&g_mem_mut);
        return LDG_ERR_ALLOC_NULL;
    }

    pool->buff = buff;
    pool->item_size = aligned_item_size;
    pool->cap = cap;
    pool->alloc_cunt = 0;
    pool->buff_size = buff_size;
    pool->mode.user_item_size = item_size;
    pool->is_var = LDG_TRUTH_FALSE;
    pool->is_destroying = LDG_TRUTH_FALSE;

    pool->free_list = pool->buff;
    for (idx = 0; idx < cap - 1; idx++)
    {
        item = pool->buff + (idx * aligned_item_size);
        *(uint8_t **)(void *)(item) = pool->buff + ((idx + 1) * aligned_item_size);
    }
    item = pool->buff + ((cap - 1) * aligned_item_size);
    *(uint8_t **)(void *)(item) = 0x0;

    ret = ldg_mut_init(&pool->mut, LDG_TRUTH_FALSE);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        ldg_mem_unlocked_dealloc(buff);
        ldg_mem_unlocked_dealloc(pool);
        ldg_mut_unlock(&g_mem_mut);
        return ret;
    }

    g_mem.stats.pool_cunt++;
    ldg_mut_unlock(&g_mem_mut);

    *out = pool;

    return LDG_ERR_AOK;
}

uint32_t ldg_mem_pool_alloc(ldg_mem_pool_t *pool, uint64_t size, void **out)
{
    uint8_t *item = 0x0;
    uint64_t aligned = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;

    if (LDG_UNLIKELY(!pool)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_mem_pool_op_lock(pool);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(pool->is_destroying == LDG_TRUTH_TRUE)) { ldg_mem_pool_op_unlock(pool); return LDG_ERR_INVALID; }

    if (pool->is_var == LDG_TRUTH_TRUE)
    {
        if (LDG_UNLIKELY(size == 0)) { ldg_mem_pool_op_unlock(pool); return LDG_ERR_FUNC_ARG_INVALID; }

        aligned = (pool->mode.bump_offset + LDG_MEM_POOL_VAR_ALIGN - 1) & ~((uint64_t)LDG_MEM_POOL_VAR_ALIGN - 1);
        if (LDG_UNLIKELY(aligned < pool->mode.bump_offset)) { ldg_mem_pool_op_unlock(pool); return LDG_ERR_OVERFLOW; }

        if (LDG_UNLIKELY(aligned + size < aligned)) { ldg_mem_pool_op_unlock(pool); return LDG_ERR_OVERFLOW; }

        if (LDG_UNLIKELY(aligned + size > pool->cap)) { ldg_mem_pool_op_unlock(pool); return LDG_ERR_MEM_POOL_FULL; }

        item = pool->buff + aligned;
        if (LDG_UNLIKELY(memset(item, 0, size) != item)) { ldg_mem_pool_op_unlock(pool); return LDG_ERR_MEM_BAD; }

        pool->mode.bump_offset = aligned + size;
        pool->alloc_cunt++;

        *out = item;

        ldg_mem_pool_op_unlock(pool);

        return LDG_ERR_AOK;
    }

    if (LDG_UNLIKELY(size != pool->mode.user_item_size)) { ldg_mem_pool_op_unlock(pool); return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(!pool->free_list)) { ldg_mem_pool_op_unlock(pool); return LDG_ERR_MEM_POOL_FULL; }

    item = pool->free_list;
    pool->free_list = *(uint8_t **)(void *)(item);
    pool->alloc_cunt++;

    if (LDG_UNLIKELY(memset(item, 0, pool->mode.user_item_size) != item))
    {
        *(uint8_t **)(void *)(item) = pool->free_list;
        pool->free_list = item;
        pool->alloc_cunt--;
        ldg_mem_pool_op_unlock(pool);
        return LDG_ERR_MEM_BAD;
    }

    *out = item;

    ldg_mem_pool_op_unlock(pool);

    return LDG_ERR_AOK;
}

uint32_t ldg_mem_pool_dealloc(ldg_mem_pool_t *pool, void *ptr)
{
    uint8_t *item = 0x0;
    uint8_t *walk = 0x0;
    uint64_t walk_cunt = 0;
    uint64_t max_free = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!pool || !ptr)) { return LDG_ERR_FUNC_ARG_NULL; }

    item = (uint8_t *)ptr;

    ret = ldg_mem_pool_op_lock(pool);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(pool->is_destroying == LDG_TRUTH_TRUE)) { ldg_mem_pool_op_unlock(pool); return LDG_ERR_INVALID; }

    if (LDG_UNLIKELY(pool->is_var == LDG_TRUTH_TRUE))
    {
        ldg_mem_pool_op_unlock(pool);
        return LDG_ERR_UNSUPPORTED;
    }

    if (LDG_UNLIKELY(item < pool->buff || item >= pool->buff + pool->buff_size))
    {
        ldg_mem_pool_op_unlock(pool);
        return LDG_ERR_BOUNDS;
    }

    if (LDG_UNLIKELY((uintptr_t)(item - pool->buff) % pool->item_size != 0))
    {
        ldg_mem_pool_op_unlock(pool);
        return LDG_ERR_MEM_ALIGNMENT;
    }

    if (LDG_UNLIKELY(pool->alloc_cunt == 0))
    {
        ldg_mem_pool_op_unlock(pool);
        return LDG_ERR_MEM_DOUBLE_FREE;
    }

    max_free = pool->cap - pool->alloc_cunt;
    walk = pool->free_list;
    while (walk)
    {
        if (LDG_UNLIKELY(walk == item))
        {
            ldg_mem_pool_op_unlock(pool);
            return LDG_ERR_MEM_DOUBLE_FREE;
        }

        walk_cunt++;
        if (LDG_UNLIKELY(walk_cunt > max_free))
        {
            ldg_mem_pool_op_unlock(pool);
            return LDG_ERR_MEM_CORRUPTION;
        }

        walk = *(uint8_t **)(void *)(walk);
    }

    if (LDG_UNLIKELY(memset(item, LDG_MEM_POISON_BYTE, pool->item_size) != item))
    {
        ldg_mem_pool_op_unlock(pool);
        return LDG_ERR_MEM_BAD;
    }

    *(uint8_t **)(void *)(item) = pool->free_list;
    pool->free_list = item;
    pool->alloc_cunt--;

    ldg_mem_pool_op_unlock(pool);

    return LDG_ERR_AOK;
}

uint32_t ldg_mem_pool_destroy(ldg_mem_pool_t **pool)
{
    void *buff = 0x0;
    uint64_t spin_cunt = 0;
    uint32_t ret = 0;
    uint8_t expected = LDG_TRUTH_FALSE;

    if (LDG_UNLIKELY(!pool || !*pool)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(ldg_atomic_uint8_cas_is(&(*pool)->is_destroying, &expected, LDG_TRUTH_TRUE) != LDG_TRUTH_TRUE)) { return LDG_ERR_INVALID; }

    ldg_fence_full();

    while (ldg_atomic_uint32_ld_get(&(*pool)->active_op_cunt) > 0)
    {
        if (LDG_UNLIKELY(spin_cunt >= LDG_MEM_POOL_DESTROY_SPIN_MAX))
        {
            LDG_ERRLOG_ERR("mem: pool destroy abandoned; active ops outstanding");
            ldg_atomic_uint8_st_set(&(*pool)->is_destroying, LDG_TRUTH_FALSE);
            return LDG_ERR_BUSY;
        }

        spin_cunt++;
        ldg_cpu_spin();
    }

    buff = (*pool)->buff;

    ret = ldg_mem_dealloc(buff);

    if (LDG_UNLIKELY(ldg_mut_destroy(&(*pool)->mut) != LDG_ERR_AOK && ret == LDG_ERR_AOK)) { ret = LDG_ERR_BUSY; }

    if (LDG_LIKELY(ldg_mem_dealloc(*pool) == LDG_ERR_AOK)) { *pool = 0x0; }
    else if (ret == LDG_ERR_AOK) { ret = LDG_ERR_MEM_BAD; }

    if (LDG_UNLIKELY(ldg_mut_lock(&g_mem_mut) != LDG_ERR_AOK)) { return (ret != LDG_ERR_AOK) ? ret : LDG_ERR_BUSY; }

    if (LDG_UNLIKELY(g_mem.stats.pool_cunt == 0))
    {
        ldg_mut_unlock(&g_mem_mut);
        return (ret != LDG_ERR_AOK) ? ret : LDG_ERR_MEM_CORRUPTION;
    }

    g_mem.stats.pool_cunt--;
    ldg_mut_unlock(&g_mem_mut);

    return ret;
}

uint32_t ldg_mem_pool_rst(ldg_mem_pool_t *pool)
{
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!pool)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_mem_pool_op_lock(pool);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(pool->is_destroying == LDG_TRUTH_TRUE)) { ldg_mem_pool_op_unlock(pool); return LDG_ERR_INVALID; }

    if (LDG_UNLIKELY(pool->is_var != LDG_TRUTH_TRUE))
    {
        ldg_mem_pool_op_unlock(pool);
        return LDG_ERR_UNSUPPORTED;
    }

    if (LDG_UNLIKELY(memset(pool->buff, 0, pool->cap) != pool->buff))
    {
        ldg_mem_pool_op_unlock(pool);
        return LDG_ERR_MEM_BAD;
    }

    pool->mode.bump_offset = 0;
    pool->alloc_cunt = 0;

    ldg_mem_pool_op_unlock(pool);

    return LDG_ERR_AOK;
}

uint64_t ldg_mem_pool_remaining_get(ldg_mem_pool_t *pool)
{
    uint64_t aligned = 0;
    uint64_t remaining = 0;

    if (LDG_UNLIKELY(!pool)) { return UINT64_MAX; }

    if (LDG_UNLIKELY(ldg_mem_pool_op_lock(pool) != LDG_ERR_AOK)) { return UINT64_MAX; }

    if (LDG_UNLIKELY(pool->is_destroying == LDG_TRUTH_TRUE)) { ldg_mem_pool_op_unlock(pool); return UINT64_MAX; }

    if (pool->is_var == LDG_TRUTH_TRUE)
    {
        aligned = (pool->mode.bump_offset + LDG_MEM_POOL_VAR_ALIGN - 1) & ~((uint64_t)LDG_MEM_POOL_VAR_ALIGN - 1);
        if (LDG_UNLIKELY(aligned < pool->mode.bump_offset)) { ldg_mem_pool_op_unlock(pool); return UINT64_MAX; }

        if (LDG_UNLIKELY(aligned >= pool->cap)) { ldg_mem_pool_op_unlock(pool); return 0; }

        remaining = pool->cap - aligned;
    }
    else { remaining = pool->cap - pool->alloc_cunt; }

    ldg_mem_pool_op_unlock(pool);

    return remaining;
}

uint64_t ldg_mem_pool_used_get(ldg_mem_pool_t *pool)
{
    uint64_t used = 0;

    if (LDG_UNLIKELY(!pool)) { return UINT64_MAX; }

    if (LDG_UNLIKELY(ldg_mem_pool_op_lock(pool) != LDG_ERR_AOK)) { return UINT64_MAX; }

    if (LDG_UNLIKELY(pool->is_destroying == LDG_TRUTH_TRUE)) { ldg_mem_pool_op_unlock(pool); return UINT64_MAX; }

    if (pool->is_var == LDG_TRUTH_TRUE) { used = pool->mode.bump_offset; }

    ldg_mem_pool_op_unlock(pool);

    return used;
}

uint64_t ldg_mem_pool_cap_get(ldg_mem_pool_t *pool)
{
    uint64_t cap = 0;

    if (LDG_UNLIKELY(!pool)) { return UINT64_MAX; }

    if (LDG_UNLIKELY(ldg_mem_pool_op_lock(pool) != LDG_ERR_AOK)) { return UINT64_MAX; }

    if (LDG_UNLIKELY(pool->is_destroying == LDG_TRUTH_TRUE)) { ldg_mem_pool_op_unlock(pool); return UINT64_MAX; }

    cap = pool->cap;

    ldg_mem_pool_op_unlock(pool);

    return cap;
}

uint8_t ldg_mem_pool_var_is(ldg_mem_pool_t *pool)
{
    uint8_t var = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!pool)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_mem_pool_op_lock(pool);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return (uint8_t)ret; }

    if (LDG_UNLIKELY(pool->is_destroying == LDG_TRUTH_TRUE)) { ldg_mem_pool_op_unlock(pool); return LDG_ERR_CLOSED; }

    var = (pool->is_var == LDG_TRUTH_TRUE) ? LDG_TRUTH_TRUE : LDG_TRUTH_FALSE;

    ldg_mem_pool_op_unlock(pool);

    return var;
}

uint32_t ldg_mem_stats_get(ldg_mem_stats_t *stats)
{
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!stats)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_mut_lock(&g_mem_mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(g_mem.is_init != LDG_TRUTH_TRUE))
    {
        LDG_ERRLOG_ERR("mem: subsystem not init");
        ldg_mut_unlock(&g_mem_mut);
        return LDG_ERR_NOT_INIT;
    }

    *stats = g_mem.stats;
    ldg_mut_unlock(&g_mem_mut);

    return LDG_ERR_AOK;
}

uint32_t ldg_mem_leaks_dump(void)
{
    uint32_t ret = 0;

    ret = ldg_mut_lock(&g_mem_mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(g_mem.is_init != LDG_TRUTH_TRUE))
    {
        LDG_ERRLOG_ERR("mem: subsystem not init");
        ldg_mut_unlock(&g_mem_mut);
        return LDG_ERR_NOT_INIT;
    }

    ret = ldg_mem_unlocked_leaks_dump();

    ldg_mut_unlock(&g_mem_mut);

    return ret;
}

uint8_t ldg_mem_valid_is(const void *ptr)
{
    ldg_mem_hdr_t *hdr = 0x0;
    uint32_t ret = 0;

    ret = ldg_mut_lock(&g_mem_mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return (uint8_t)ret; }

    if (LDG_UNLIKELY(g_mem.is_init != LDG_TRUTH_TRUE))
    {
        LDG_ERRLOG_ERR("mem: subsystem not init");
        ldg_mut_unlock(&g_mem_mut);
        return (uint8_t)LDG_ERR_NOT_INIT;
    }

    ret = ldg_mem_hdr_find(ptr, &hdr);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        ldg_mut_unlock(&g_mem_mut);
        return LDG_TRUTH_FALSE;
    }

    ret = ldg_mem_sentinel_back_ck(hdr);

    ldg_mut_unlock(&g_mem_mut);

    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_TRUTH_FALSE; }

    return LDG_TRUTH_TRUE;
}

uint64_t ldg_mem_size_get(const void *ptr)
{
    ldg_mem_hdr_t *hdr = 0x0;
    uint64_t size = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(ldg_mut_lock(&g_mem_mut) != LDG_ERR_AOK)) { return UINT64_MAX; }

    if (LDG_UNLIKELY(g_mem.is_init != LDG_TRUTH_TRUE))
    {
        LDG_ERRLOG_ERR("mem: subsystem not init");
        ldg_mut_unlock(&g_mem_mut);
        return UINT64_MAX;
    }

    ret = ldg_mem_hdr_find(ptr, &hdr);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        ldg_mut_unlock(&g_mem_mut);
        return UINT64_MAX;
    }

    size = hdr->size;

    ldg_mut_unlock(&g_mem_mut);

    return size;
}
