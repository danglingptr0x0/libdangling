#ifndef LDG_STORE_DATAPACK_H
#define LDG_STORE_DATAPACK_H

#include <stdint.h>
#include <dangling/core/macros.h>
#include <dangling/io/file.h>
#include <dangling/mem/alloc.h>

#define LDG_STORE_DATAPACK_ALIGN 4096
#define LDG_STORE_DATAPACK_ENTRY_CAP_MAX 1048576

typedef enum ldg_store_datapack_kind
{
    LDG_STORE_DATAPACK_KIND_RAW,
    LDG_STORE_DATAPACK_KIND_DEFLATE
} ldg_store_datapack_kind_t;

typedef struct ldg_store_datapack ldg_store_datapack_t;

typedef struct ldg_store_datapack_hdr
{
    uint64_t item_size;
    uint64_t cap;
    uint64_t used;
    uint64_t entry_cap;
    uint64_t entry_cunt;
    uint32_t rev;
    uint32_t align;
} ldg_store_datapack_hdr_t;

typedef struct ldg_store_datapack_entry
{
    uint64_t id;
    uint64_t off;
    uint64_t size;
    uint64_t orig_size;
    uint32_t cksum;
    uint32_t orig_cksum;
    uint32_t kind;
    uint8_t pudding[4];
} ldg_store_datapack_entry_t;

LDG_EXPORT uint32_t ldg_store_datapack_fmt(ldg_io_file_t *file, void *buff, uint64_t buff_size, uint64_t item_size, uint64_t cap, uint64_t entry_cap);
LDG_EXPORT uint32_t ldg_store_datapack_hdr_get(ldg_io_file_t *file, void *buff, uint64_t buff_size, ldg_store_datapack_hdr_t *out);
LDG_EXPORT uint32_t ldg_store_datapack_pool_size_get(uint64_t entry_cap, uint64_t *out);
LDG_EXPORT uint32_t ldg_store_datapack_create(ldg_mem_pool_t *pool, ldg_io_file_t *file, ldg_store_datapack_t **out);
LDG_EXPORT uint32_t ldg_store_datapack_uncreate(ldg_store_datapack_t **datapack);
LDG_EXPORT uint32_t ldg_store_datapack_entry_add(ldg_store_datapack_t *datapack, uint64_t id, uint64_t size, uint64_t orig_size, uint32_t kind, uint32_t cksum, uint32_t orig_cksum);
LDG_EXPORT uint32_t ldg_store_datapack_entry_remove(ldg_store_datapack_t *datapack, uint64_t id);
LDG_EXPORT uint32_t ldg_store_datapack_entry_info_get(const ldg_store_datapack_t *datapack, uint64_t id, ldg_store_datapack_entry_t *out);
LDG_EXPORT uint32_t ldg_store_datapack_slot_get(const ldg_store_datapack_t *datapack, uint64_t slot, ldg_store_datapack_entry_t *out);
LDG_EXPORT uint32_t ldg_store_datapack_entry_rd(ldg_store_datapack_t *datapack, uint64_t id, uint64_t off, void *dst, uint64_t len, uint64_t *out);
LDG_EXPORT uint32_t ldg_store_datapack_entry_wr(ldg_store_datapack_t *datapack, uint64_t id, uint64_t off, const void *src, uint64_t len);
LDG_EXPORT uint32_t ldg_store_datapack_entry_verify(ldg_store_datapack_t *datapack, uint64_t id, void *buff, uint64_t buff_size);
LDG_EXPORT uint32_t ldg_store_datapack_rst(ldg_store_datapack_t *datapack);
LDG_EXPORT uint32_t ldg_store_datapack_sync(ldg_store_datapack_t *datapack);
LDG_EXPORT uint64_t ldg_store_datapack_used_get(const ldg_store_datapack_t *datapack);
LDG_EXPORT uint64_t ldg_store_datapack_remaining_get(const ldg_store_datapack_t *datapack);
LDG_EXPORT uint64_t ldg_store_datapack_cap_get(const ldg_store_datapack_t *datapack);

#endif
