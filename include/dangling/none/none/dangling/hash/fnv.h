#ifndef LDG_HASH_FNV_H
#define LDG_HASH_FNV_H

#include <stdint.h>
#include <dangling/core/macros.h>

typedef struct ldg_hash_fnv
{
    uint32_t digest;
    uint8_t pudding[4];
} ldg_hash_fnv_t;

LDG_EXPORT uint32_t ldg_hash_fnv_init(ldg_hash_fnv_t *ctx);
LDG_EXPORT uint32_t ldg_hash_fnv_update(ldg_hash_fnv_t *ctx, const uint8_t *src, uint64_t len);
LDG_EXPORT uint32_t ldg_hash_fnv_digest_get(const ldg_hash_fnv_t *ctx, uint32_t *out);

#endif
