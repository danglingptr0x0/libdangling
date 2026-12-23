#ifndef LDG_HASH_CRC32_H
#define LDG_HASH_CRC32_H

#include <stdint.h>
#include <dangling/core/macros.h>

typedef struct ldg_hash_crc32
{
    uint32_t state;
} ldg_hash_crc32_t;

LDG_EXPORT uint32_t ldg_hash_crc32_init(ldg_hash_crc32_t *ctx);
LDG_EXPORT uint32_t ldg_hash_crc32_update(ldg_hash_crc32_t *ctx, const uint8_t *src, uint64_t len);
LDG_EXPORT uint32_t ldg_hash_crc32_finish(const ldg_hash_crc32_t *ctx, uint32_t *out);
LDG_EXPORT uint32_t ldg_hash_crc32_compute(const uint8_t *src, uint64_t len, uint32_t *out);

#endif
