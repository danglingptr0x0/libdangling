#ifndef LDG_FMT_PNG_H
#define LDG_FMT_PNG_H

#include <stdint.h>
#include <dangling/core/macros.h>
#include <dangling/compress/deflate.h>

#define LDG_FMT_PNG_BPP_RGB 24U
#define LDG_FMT_PNG_BPP_RGBA 32U
#define LDG_FMT_PNG_SRC_CHANNEL_CUNT 3U

LDG_EXPORT uint32_t ldg_fmt_png_size_get(uint32_t width, uint32_t height, uint32_t bpp, uint64_t *out);
LDG_EXPORT uint32_t ldg_fmt_png_buff_size_get(uint32_t width, uint32_t height, uint32_t bpp, uint64_t *out);
LDG_EXPORT uint32_t ldg_fmt_png_encode(ldg_compress_deflate_ctx_t *ctx, const uint8_t *src, uint32_t width, uint32_t height, uint64_t stride, uint32_t bpp, uint8_t *buff, uint64_t buff_cap, uint8_t *dst, uint64_t cap, uint64_t *out_len);

#endif
