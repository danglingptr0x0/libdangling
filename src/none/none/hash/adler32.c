#include <stdint.h>

#include <dangling/hash/adler32.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>

#define LDG_HASH_ADLER32_MOD 65521U
#define LDG_HASH_ADLER32_SPAN_MAX 5552U
#define LDG_HASH_ADLER32_LOW_INIT 1U
#define LDG_HASH_ADLER32_HIGH_SHIFT 16U

uint32_t ldg_hash_adler32_init(ldg_hash_adler32_t *ctx)
{
    if (LDG_UNLIKELY(!ctx)) { return LDG_ERR_FUNC_ARG_NULL; }

    ctx->low = LDG_HASH_ADLER32_LOW_INIT;
    ctx->high = 0;

    return LDG_ERR_AOK;
}

uint32_t ldg_hash_adler32_update(ldg_hash_adler32_t *ctx, const uint8_t *src, uint64_t len)
{
    const uint8_t *span_end = 0x0;
    uint64_t span = 0;
    uint32_t low = 0;
    uint32_t high = 0;

    if (LDG_UNLIKELY(!ctx || (!src && len > 0))) { return LDG_ERR_FUNC_ARG_NULL; }

    low = ctx->low;
    high = ctx->high;

    while (len > 0)
    {
        span = (len < LDG_HASH_ADLER32_SPAN_MAX) ? len : LDG_HASH_ADLER32_SPAN_MAX;
        len = len - span;
        span_end = src + span;

        for (; src < span_end; src++)
        {
            low = low + *src;
            high = high + low;
        }

        low = low % LDG_HASH_ADLER32_MOD;
        high = high % LDG_HASH_ADLER32_MOD;
    }

    ctx->low = low;
    ctx->high = high;

    return LDG_ERR_AOK;
}

uint32_t ldg_hash_adler32_finish(const ldg_hash_adler32_t *ctx, uint32_t *out)
{
    if (LDG_UNLIKELY(!ctx || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = (ctx->high << LDG_HASH_ADLER32_HIGH_SHIFT) | ctx->low;

    return LDG_ERR_AOK;
}

uint32_t ldg_hash_adler32_compute(const uint8_t *src, uint64_t len, uint32_t *out)
{
    ldg_hash_adler32_t ctx = LDG_STRUCT_ZERO_INIT;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;

    ret = ldg_hash_adler32_init(&ctx);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_hash_adler32_update(&ctx, src, len);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    return ldg_hash_adler32_finish(&ctx, out);
}
