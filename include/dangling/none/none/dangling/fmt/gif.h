#ifndef LDG_FMT_GIF_H
#define LDG_FMT_GIF_H

#include <stdint.h>
#include <dangling/core/macros.h>

#define LDG_FMT_GIF_SRC_CHANNEL_CUNT 3U

LDG_EXPORT uint32_t ldg_fmt_gif_size_get(uint32_t width, uint32_t height, uint64_t *out);
LDG_EXPORT uint32_t ldg_fmt_gif_buff_size_get(uint64_t *out);
LDG_EXPORT uint32_t ldg_fmt_gif_encode(const uint8_t *src, uint32_t width, uint32_t height, uint64_t stride, void *buff, uint64_t buff_cap, uint8_t *dst, uint64_t cap, uint64_t *out_len);

#endif
