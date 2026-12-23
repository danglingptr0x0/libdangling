#include <stdint.h>

#include <dangling/hash/crc32.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/core/bits.h>

#define LDG_HASH_CRC32_STATE_INIT 0xFFFFFFFFU
#define LDG_HASH_CRC32_XOR_OUT 0xFFFFFFFFU
#define LDG_HASH_CRC32_NIBBLE_CUNT 16U
#define LDG_HASH_CRC32_NIBBLE_TABLE_INIT { 0x00000000U, 0x1DB71064U, 0x3B6E20C8U, 0x26D930ACU, 0x76DC4190U, 0x6B6B51F4U, 0x4DB26158U, 0x5005713CU, 0xEDB88320U, 0xF00F9344U, 0xD6D6A3E8U, 0xCB61B38CU, 0x9B64C2B0U, 0x86D3D2D4U, 0xA00AE278U, 0xBDBDF21CU }

uint32_t ldg_hash_crc32_init(ldg_hash_crc32_t *ctx)
{
    if (LDG_UNLIKELY(!ctx)) { return LDG_ERR_FUNC_ARG_NULL; }

    ctx->state = LDG_HASH_CRC32_STATE_INIT;

    return LDG_ERR_AOK;
}

uint32_t ldg_hash_crc32_update(ldg_hash_crc32_t *ctx, const uint8_t *src, uint64_t len)
{
    const uint32_t nibble_table[LDG_HASH_CRC32_NIBBLE_CUNT] = LDG_HASH_CRC32_NIBBLE_TABLE_INIT;
    const uint8_t *end = 0x0;
    uint32_t state = 0;

    if (LDG_UNLIKELY(!ctx || (!src && len > 0))) { return LDG_ERR_FUNC_ARG_NULL; }

    state = ctx->state;
    end = src + len;

    for (; src < end; src++)
    {
        state = state ^ *src;
        state = (state >> LDG_NIBBLE_BITS) ^ nibble_table[state & LDG_NIBBLE_MASK];
        state = (state >> LDG_NIBBLE_BITS) ^ nibble_table[state & LDG_NIBBLE_MASK];
    }

    ctx->state = state;

    return LDG_ERR_AOK;
}

uint32_t ldg_hash_crc32_finish(const ldg_hash_crc32_t *ctx, uint32_t *out)
{
    if (LDG_UNLIKELY(!ctx || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = ctx->state ^ LDG_HASH_CRC32_XOR_OUT;

    return LDG_ERR_AOK;
}

uint32_t ldg_hash_crc32_compute(const uint8_t *src, uint64_t len, uint32_t *out)
{
    ldg_hash_crc32_t ctx = LDG_STRUCT_ZERO_INIT;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;

    ret = ldg_hash_crc32_init(&ctx);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_hash_crc32_update(&ctx, src, len);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    return ldg_hash_crc32_finish(&ctx, out);
}
