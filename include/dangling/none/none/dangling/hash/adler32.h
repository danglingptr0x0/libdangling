#ifndef LDG_HASH_ADLER32_H
#define LDG_HASH_ADLER32_H

#include <stdint.h>
#include <dangling/core/macros.h>

typedef struct ldg_hash_adler32
{
    uint32_t low;
    uint32_t high;
} ldg_hash_adler32_t;

LDG_EXPORT uint32_t ldg_hash_adler32_init(ldg_hash_adler32_t *ctx);
LDG_EXPORT uint32_t ldg_hash_adler32_update(ldg_hash_adler32_t *ctx, const uint8_t *src, uint64_t len);
LDG_EXPORT uint32_t ldg_hash_adler32_finish(const ldg_hash_adler32_t *ctx, uint32_t *out);
LDG_EXPORT uint32_t ldg_hash_adler32_compute(const uint8_t *src, uint64_t len, uint32_t *out);

#endif
