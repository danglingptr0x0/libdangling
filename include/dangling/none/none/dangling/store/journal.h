#ifndef LDG_STORE_JOURNAL_H
#define LDG_STORE_JOURNAL_H

#include <stdint.h>
#include <dangling/core/macros.h>
#include <dangling/mem/alloc.h>

typedef struct ldg_store_journal ldg_store_journal_t;
typedef uint32_t (*ldg_store_journal_rollup_cb_t)(void *user, uint32_t kind, uint64_t stamp, const void *data, uint32_t len, void *rollup);

typedef struct ldg_store_journal_conf
{
    const char *dir;
    uint64_t seg_span;
    ldg_store_journal_rollup_cb_t rollup_cb;
    void *rollup_user;
    uint32_t rec_max;
    uint32_t rollup_size;
    uint32_t schema_rev;
    uint8_t pudding[4];
} ldg_store_journal_conf_t;

typedef struct ldg_store_journal_iter
{
    ldg_store_journal_t *journal;
    uint64_t generation;
    uint64_t low;
    uint64_t high;
    uint64_t idx;
    uint64_t seg;
    uint64_t pos;
    uint64_t group_end;
    uint64_t seg_end;
    uint64_t last_stamp;
} ldg_store_journal_iter_t;

LDG_EXPORT uint32_t ldg_store_journal_conf_default_get(ldg_store_journal_conf_t *out);
LDG_EXPORT uint32_t ldg_store_journal_pool_size_get(const ldg_store_journal_conf_t *conf, uint64_t *out);
LDG_EXPORT uint32_t ldg_store_journal_create(ldg_mem_pool_t *pool, const ldg_store_journal_conf_t *conf, ldg_store_journal_t **out);
LDG_EXPORT uint32_t ldg_store_journal_uncreate(ldg_store_journal_t **journal);
LDG_EXPORT uint32_t ldg_store_journal_append(ldg_store_journal_t *journal, uint32_t kind, uint64_t stamp, const void *data, uint32_t len);
LDG_EXPORT uint32_t ldg_store_journal_sync(ldg_store_journal_t *journal);
LDG_EXPORT uint32_t ldg_store_journal_iter_begin(ldg_store_journal_t *journal, uint64_t low, uint64_t high, ldg_store_journal_iter_t *iter);
LDG_EXPORT uint32_t ldg_store_journal_iter_next(ldg_store_journal_iter_t *iter, uint32_t *out_kind, uint64_t *out_stamp, void *dst, uint32_t cap, uint32_t *out_len);
LDG_EXPORT uint32_t ldg_store_journal_rollup_get(ldg_store_journal_t *journal, uint64_t seg, void *dst);
LDG_EXPORT uint32_t ldg_store_journal_prune(ldg_store_journal_t *journal, uint64_t seg_before);

#endif
