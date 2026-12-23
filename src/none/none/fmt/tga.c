#include <stdint.h>

#include <dangling/fmt/tga.h>
#include <dangling/mem/cpy.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/core/bits.h>

#define LDG_FMT_TGA_IMG_TYPE_TRUE_COLOR 2U
#define LDG_FMT_TGA_OFF_IMG_TYPE 2U
#define LDG_FMT_TGA_OFF_WIDTH 12U
#define LDG_FMT_TGA_OFF_HEIGHT 14U
#define LDG_FMT_TGA_OFF_PXL_DEPTH 16U
#define LDG_FMT_TGA_OFF_IMG_DESC 17U
#define LDG_FMT_TGA_HIGH_BYTE_OFF 1U
#define LDG_FMT_TGA_FOOTER_OFF_SIGNATURE 8U
#define LDG_FMT_TGA_SIGNATURE "TRUEVISION-XFILE."
#define LDG_FMT_TGA_SIGNATURE_SIZE 18U
#define LDG_FMT_TGA_ALPHA_BITS 8U
#define LDG_FMT_TGA_ALPHA_OPAQUE 0xFFU
#define LDG_FMT_TGA_DIM_MAX ((uint32_t)UINT16_MAX)
#define LDG_FMT_TGA_RED_IDX 0U
#define LDG_FMT_TGA_GREEN_IDX 1U
#define LDG_FMT_TGA_BLUE_IDX 2U
#define LDG_FMT_TGA_ALPHA_IDX 3U

static void tga_le16_put(uint8_t *dst, uint32_t off, uint32_t val)
{
    dst[off] = (uint8_t)(val & LDG_BYTE_MASK);
    dst[off + LDG_FMT_TGA_HIGH_BYTE_OFF] = (uint8_t)((val >> LDG_BYTE_SHIFT_1) & LDG_BYTE_MASK);
}

uint32_t ldg_fmt_tga_size_get(uint32_t width, uint32_t height, uint32_t bpp, uint64_t *out)
{
    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;

    if (LDG_UNLIKELY(width == 0 || height == 0 || width > LDG_FMT_TGA_DIM_MAX || height > LDG_FMT_TGA_DIM_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(bpp != LDG_FMT_TGA_BPP_RGB && bpp != LDG_FMT_TGA_BPP_RGBA)) { return LDG_ERR_FUNC_ARG_INVALID; }

    *out = LDG_FMT_TGA_HDR_SIZE + ((uint64_t)width * height * (bpp / LDG_BYTE_BITS)) + LDG_FMT_TGA_FOOTER_SIZE;

    return LDG_ERR_AOK;
}

uint32_t ldg_fmt_tga_encode(const uint8_t *src, uint32_t width, uint32_t height, uint64_t stride, uint32_t bpp, uint8_t *dst, uint64_t cap, uint64_t *out_len)
{
    const uint8_t *src_px = 0x0;
    uint8_t *dst_px = 0x0;
    uint64_t total = 0;
    uint32_t pxl_size = 0;
    uint32_t img_desc = 0;
    uint32_t row = 0;
    uint32_t col = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!src || !dst || !out_len)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_len = 0;

    ret = ldg_fmt_tga_size_get(width, height, bpp, &total);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(stride < (uint64_t)width * LDG_FMT_TGA_SRC_CHANNEL_CUNT)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(cap < total)) { return LDG_ERR_FULL; }

    ret = ldg_mem_zero(dst, total);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    pxl_size = bpp / LDG_BYTE_BITS;

    if (bpp == LDG_FMT_TGA_BPP_RGBA) { img_desc = LDG_FMT_TGA_ALPHA_BITS; }

    dst[LDG_FMT_TGA_OFF_IMG_TYPE] = (uint8_t)LDG_FMT_TGA_IMG_TYPE_TRUE_COLOR;
    tga_le16_put(dst, LDG_FMT_TGA_OFF_WIDTH, width);
    tga_le16_put(dst, LDG_FMT_TGA_OFF_HEIGHT, height);
    dst[LDG_FMT_TGA_OFF_PXL_DEPTH] = (uint8_t)bpp;
    dst[LDG_FMT_TGA_OFF_IMG_DESC] = (uint8_t)img_desc;

    dst_px = dst + LDG_FMT_TGA_HDR_SIZE;
    row = height;

    while (row > 0)
    {
        row--;

        for (col = 0; col < width; col++)
        {
            src_px = src + ((uint64_t)row * stride) + ((uint64_t)col * LDG_FMT_TGA_SRC_CHANNEL_CUNT);
            dst_px[LDG_FMT_TGA_RED_IDX] = src_px[LDG_FMT_TGA_BLUE_IDX];
            dst_px[LDG_FMT_TGA_GREEN_IDX] = src_px[LDG_FMT_TGA_GREEN_IDX];
            dst_px[LDG_FMT_TGA_BLUE_IDX] = src_px[LDG_FMT_TGA_RED_IDX];

            if (bpp == LDG_FMT_TGA_BPP_RGBA) { dst_px[LDG_FMT_TGA_ALPHA_IDX] = (uint8_t)LDG_FMT_TGA_ALPHA_OPAQUE; }

            dst_px += pxl_size;
        }
    }

    ret = ldg_mem_cpy(dst_px + LDG_FMT_TGA_FOOTER_OFF_SIGNATURE, LDG_FMT_TGA_SIGNATURE, LDG_FMT_TGA_SIGNATURE_SIZE);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    *out_len = total;

    return LDG_ERR_AOK;
}
