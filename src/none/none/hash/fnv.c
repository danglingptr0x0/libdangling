#include <stdint.h>

#include <dangling/hash/fnv.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/proto/emiemi.h>

uint32_t ldg_hash_fnv_init(ldg_hash_fnv_t *ctx)
{
    if (LDG_UNLIKELY(!ctx)) { return LDG_ERR_FUNC_ARG_NULL; }

    ctx->digest = LDG_EMIEMI_FNV1A_OFFSET;

    return LDG_ERR_AOK;
}

uint32_t ldg_hash_fnv_update(ldg_hash_fnv_t *ctx, const uint8_t *src, uint64_t len)
{
    const uint8_t *end = 0x0;
    uint32_t digest = 0;

    if (LDG_UNLIKELY(!ctx || (!src && len > 0))) { return LDG_ERR_FUNC_ARG_NULL; }

    if (len == 0) { return LDG_ERR_AOK; }

    digest = ctx->digest;
    end = src + len;

    for (; src < end; src++)
    {
        digest = digest ^ (uint32_t)*src;
        digest = digest * LDG_EMIEMI_FNV1A_PRIME;
    }

    ctx->digest = digest;

    return LDG_ERR_AOK;
}

uint32_t ldg_hash_fnv_digest_get(const ldg_hash_fnv_t *ctx, uint32_t *out)
{
    if (LDG_UNLIKELY(!ctx || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = ctx->digest;

    return LDG_ERR_AOK;
}
