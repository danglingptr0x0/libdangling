#ifndef LDG_STORE_TABLE_H
#define LDG_STORE_TABLE_H

#include <stdint.h>
#include <dangling/core/macros.h>
#include <dangling/mem/alloc.h>

typedef struct ldg_store_table ldg_store_table_t;

typedef struct ldg_store_table_conf
{
    const char *path;
    uint32_t rec_size;
    uint32_t rec_cap;
    uint32_t schema_rev;
    uint8_t pudding[4];
} ldg_store_table_conf_t;

LDG_EXPORT uint32_t ldg_store_table_conf_default_get(ldg_store_table_conf_t *out);
LDG_EXPORT uint32_t ldg_store_table_pool_size_get(const ldg_store_table_conf_t *conf, uint64_t *out);
LDG_EXPORT uint32_t ldg_store_table_create(ldg_mem_pool_t *pool, const ldg_store_table_conf_t *conf, ldg_store_table_t **out);
LDG_EXPORT uint32_t ldg_store_table_uncreate(ldg_store_table_t **table);
LDG_EXPORT uint32_t ldg_store_table_rec_add(ldg_store_table_t *table, const void *src, uint64_t *out);
LDG_EXPORT uint32_t ldg_store_table_rec_set(ldg_store_table_t *table, uint64_t id, const void *src);
LDG_EXPORT uint32_t ldg_store_table_rec_get(const ldg_store_table_t *table, uint64_t id, void *dst);
LDG_EXPORT uint32_t ldg_store_table_rec_remove(ldg_store_table_t *table, uint64_t id);
LDG_EXPORT uint8_t ldg_store_table_rec_alive_is(const ldg_store_table_t *table, uint64_t id);
LDG_EXPORT uint32_t ldg_store_table_rec_next(const ldg_store_table_t *table, uint32_t *cursor, uint64_t *out);
LDG_EXPORT uint32_t ldg_store_table_rec_cunt_get(const ldg_store_table_t *table);
LDG_EXPORT uint32_t ldg_store_table_sync(ldg_store_table_t *table);
LDG_EXPORT uint32_t ldg_store_table_checkpoint(ldg_store_table_t *table);

#endif
