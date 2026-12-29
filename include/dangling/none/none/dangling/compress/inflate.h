#ifndef LDG_COMPRESS_INFLATE_H
#define LDG_COMPRESS_INFLATE_H

#include <stdint.h>

#include <dangling/core/macros.h>
#include <dangling/mem/alloc.h>

typedef struct ldg_compress_inflate_ctx ldg_compress_inflate_ctx_t;

LDG_EXPORT uint32_t ldg_compress_inflate_ctx_create(ldg_mem_pool_t *pool, ldg_compress_inflate_ctx_t **out);
LDG_EXPORT uint32_t ldg_compress_inflate_ctx_uncreate(ldg_compress_inflate_ctx_t **ctx);
LDG_EXPORT uint64_t ldg_compress_inflate_ctx_pool_size_get(void);
LDG_EXPORT uint32_t ldg_compress_inflate_ctx_rst(ldg_compress_inflate_ctx_t *ctx);
LDG_EXPORT uint32_t ldg_compress_inflate_feed(ldg_compress_inflate_ctx_t *ctx, const uint8_t *src, uint64_t src_len, uint8_t *dst, uint64_t dst_cap, uint64_t *src_len_out, uint64_t *dst_len_out);
LDG_EXPORT uint32_t ldg_compress_inflate(const uint8_t *src, uint64_t src_len, uint8_t *dst, uint64_t dst_cap, uint64_t *out);

#endif
