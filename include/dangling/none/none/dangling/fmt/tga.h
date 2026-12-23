#ifndef LDG_FMT_TGA_H
#define LDG_FMT_TGA_H

#include <stdint.h>
#include <dangling/core/macros.h>

#define LDG_FMT_TGA_BPP_RGB 24U
#define LDG_FMT_TGA_BPP_RGBA 32U
#define LDG_FMT_TGA_SRC_CHANNEL_CUNT 3U
#define LDG_FMT_TGA_HDR_SIZE 18U
#define LDG_FMT_TGA_FOOTER_SIZE 26U

LDG_EXPORT uint32_t ldg_fmt_tga_size_get(uint32_t width, uint32_t height, uint32_t bpp, uint64_t *out);
LDG_EXPORT uint32_t ldg_fmt_tga_encode(const uint8_t *src, uint32_t width, uint32_t height, uint64_t stride, uint32_t bpp, uint8_t *dst, uint64_t cap, uint64_t *out_len);

#endif
