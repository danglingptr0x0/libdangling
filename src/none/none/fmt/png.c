#include <stdint.h>

#include <dangling/fmt/png.h>
#include <dangling/compress/deflate.h>
#include <dangling/hash/crc32.h>
#include <dangling/mem/cpy.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/core/bits.h>

#define LDG_FMT_PNG_SIGNATURE "\x89PNG\r\n\x1A\n"
#define LDG_FMT_PNG_SIGNATURE_SIZE 8U
#define LDG_FMT_PNG_CHUNK_LEN_SIZE 4U
#define LDG_FMT_PNG_CHUNK_TYPE_SIZE 4U
#define LDG_FMT_PNG_CHUNK_CRC_SIZE 4U
#define LDG_FMT_PNG_CHUNK_OVERHEAD (LDG_FMT_PNG_CHUNK_LEN_SIZE + LDG_FMT_PNG_CHUNK_TYPE_SIZE + LDG_FMT_PNG_CHUNK_CRC_SIZE)
#define LDG_FMT_PNG_CHUNK_DATA_OFF (LDG_FMT_PNG_CHUNK_LEN_SIZE + LDG_FMT_PNG_CHUNK_TYPE_SIZE)
#define LDG_FMT_PNG_CHUNK_LEN_MAX 0x7FFFFFFFU
#define LDG_FMT_PNG_TYPE_IHDR "IHDR"
#define LDG_FMT_PNG_TYPE_IDAT "IDAT"
#define LDG_FMT_PNG_TYPE_IEND "IEND"
#define LDG_FMT_PNG_IHDR_DATA_SIZE 13U
#define LDG_FMT_PNG_IEND_DATA_SIZE 0U
#define LDG_FMT_PNG_IHDR_OFF_WIDTH 0U
#define LDG_FMT_PNG_IHDR_OFF_HEIGHT 4U
#define LDG_FMT_PNG_IHDR_OFF_BIT_DEPTH 8U
#define LDG_FMT_PNG_IHDR_OFF_COLOR_TYPE 9U
#define LDG_FMT_PNG_BIT_DEPTH 8U
#define LDG_FMT_PNG_COLOR_TYPE_RGB 2U
#define LDG_FMT_PNG_COLOR_TYPE_RGBA 6U
#define LDG_FMT_PNG_DIM_MAX 0x7FFFFFFFU
#define LDG_FMT_PNG_FILTER_BYTE_SIZE 1U
#define LDG_FMT_PNG_FILTER_NONE 0U
#define LDG_FMT_PNG_FILTER_SUB 1U
#define LDG_FMT_PNG_FILTER_UP 2U
#define LDG_FMT_PNG_FILTER_MEAN 3U
#define LDG_FMT_PNG_FILTER_PAETH 4U
#define LDG_FMT_PNG_FILTER_CUNT 5U
#define LDG_FMT_PNG_FILTER_MEAN_SHIFT 1U
#define LDG_FMT_PNG_FILTER_COST_SIGN 0x80U
#define LDG_FMT_PNG_FILTER_COST_WRAP 0x100U
#define LDG_FMT_PNG_ZLIB_OVERHEAD 6U
#define LDG_FMT_PNG_DEFLATE_LIT_BITS_MAX 9U
#define LDG_FMT_PNG_DEFLATE_FRAME_BITS 10U
#define LDG_FMT_PNG_BYTE_CEIL_BIAS 7U
#define LDG_FMT_PNG_ALPHA_OPAQUE 0xFFU
#define LDG_FMT_PNG_RED_IDX 0U
#define LDG_FMT_PNG_GREEN_IDX 1U
#define LDG_FMT_PNG_BLUE_IDX 2U
#define LDG_FMT_PNG_ALPHA_IDX 3U
#define LDG_FMT_PNG_BE_SECOND_IDX 1U
#define LDG_FMT_PNG_BE_THIRD_IDX 2U
#define LDG_FMT_PNG_BE_FOURTH_IDX 3U

static void png_be32_put(uint8_t *dst, uint32_t val)
{
    dst[0] = (uint8_t)((val >> LDG_BYTE_SHIFT_3) & LDG_BYTE_MASK);
    dst[LDG_FMT_PNG_BE_SECOND_IDX] = (uint8_t)((val >> LDG_BYTE_SHIFT_2) & LDG_BYTE_MASK);
    dst[LDG_FMT_PNG_BE_THIRD_IDX] = (uint8_t)((val >> LDG_BYTE_SHIFT_1) & LDG_BYTE_MASK);
    dst[LDG_FMT_PNG_BE_FOURTH_IDX] = (uint8_t)(val & LDG_BYTE_MASK);
}

static uint32_t png_dim_ck(uint32_t width, uint32_t height, uint32_t bpp, uint64_t *out_filtered_size, uint64_t *out_total)
{
    uint64_t filtered_size = 0;
    uint64_t zlib_bound = 0;

    if (LDG_UNLIKELY(width == 0 || height == 0 || width > LDG_FMT_PNG_DIM_MAX || height > LDG_FMT_PNG_DIM_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(bpp != LDG_FMT_PNG_BPP_RGB && bpp != LDG_FMT_PNG_BPP_RGBA)) { return LDG_ERR_FUNC_ARG_INVALID; }

    filtered_size = (LDG_FMT_PNG_FILTER_BYTE_SIZE + ((uint64_t)width * (bpp / LDG_BYTE_BITS))) * height;
    if (LDG_UNLIKELY(filtered_size > UINT32_MAX)) { return LDG_ERR_OVERFLOW; }

    zlib_bound = LDG_FMT_PNG_ZLIB_OVERHEAD + (((filtered_size * LDG_FMT_PNG_DEFLATE_LIT_BITS_MAX) + LDG_FMT_PNG_DEFLATE_FRAME_BITS + LDG_FMT_PNG_BYTE_CEIL_BIAS) / LDG_BYTE_BITS);
    if (LDG_UNLIKELY(zlib_bound > LDG_FMT_PNG_CHUNK_LEN_MAX)) { return LDG_ERR_OVERFLOW; }

    *out_filtered_size = filtered_size;
    *out_total = LDG_FMT_PNG_SIGNATURE_SIZE + (LDG_FMT_PNG_CHUNK_OVERHEAD + LDG_FMT_PNG_IHDR_DATA_SIZE) + (LDG_FMT_PNG_CHUNK_OVERHEAD + zlib_bound) + (LDG_FMT_PNG_CHUNK_OVERHEAD + LDG_FMT_PNG_IEND_DATA_SIZE);

    return LDG_ERR_AOK;
}

static uint32_t png_chunk_close(uint8_t *chunk, uint32_t data_len)
{
    uint32_t crc = 0;
    uint32_t ret = 0;

    png_be32_put(chunk, data_len);

    ret = ldg_hash_crc32_compute(chunk + LDG_FMT_PNG_CHUNK_LEN_SIZE, (uint64_t)LDG_FMT_PNG_CHUNK_TYPE_SIZE + data_len, &crc);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    png_be32_put(chunk + LDG_FMT_PNG_CHUNK_DATA_OFF + data_len, crc);

    return LDG_ERR_AOK;
}

static void png_raw_fill(const uint8_t *src, uint32_t width, uint32_t height, uint64_t stride, uint32_t pxl_size, uint8_t *buff)
{
    const uint8_t *src_px = 0x0;
    uint8_t *dst_px = 0x0;
    uint32_t row = 0;
    uint32_t col = 0;

    dst_px = buff;

    for (row = 0; row < height; row++)
    {
        *dst_px = (uint8_t)LDG_FMT_PNG_FILTER_NONE;
        dst_px += LDG_FMT_PNG_FILTER_BYTE_SIZE;

        for (col = 0; col < width; col++)
        {
            src_px = src + ((uint64_t)row * stride) + ((uint64_t)col * LDG_FMT_PNG_SRC_CHANNEL_CUNT);
            dst_px[LDG_FMT_PNG_RED_IDX] = src_px[LDG_FMT_PNG_RED_IDX];
            dst_px[LDG_FMT_PNG_GREEN_IDX] = src_px[LDG_FMT_PNG_GREEN_IDX];
            dst_px[LDG_FMT_PNG_BLUE_IDX] = src_px[LDG_FMT_PNG_BLUE_IDX];

            if (pxl_size > LDG_FMT_PNG_SRC_CHANNEL_CUNT) { dst_px[LDG_FMT_PNG_ALPHA_IDX] = (uint8_t)LDG_FMT_PNG_ALPHA_OPAQUE; }

            dst_px += pxl_size;
        }
    }
}

static uint32_t png_dist_get(uint32_t lhs, uint32_t rhs)
{
    if (lhs > rhs) { return lhs - rhs; }

    return rhs - lhs;
}

static uint32_t png_paeth_get(uint32_t before, uint32_t above, uint32_t above_before)
{
    uint32_t dist_before = 0;
    uint32_t dist_above = 0;
    uint32_t dist_above_before = 0;

    dist_before = png_dist_get(above, above_before);
    dist_above = png_dist_get(before, above_before);
    dist_above_before = png_dist_get(before + above, above_before + above_before);

    if (dist_before <= dist_above && dist_before <= dist_above_before) { return before; }

    if (dist_above <= dist_above_before) { return above; }

    return above_before;
}

static uint32_t png_filtered_get(uint32_t filter, const uint8_t *data, const uint8_t *prev, uint64_t idx, uint32_t pxl_size)
{
    uint32_t curr = 0;
    uint32_t before = 0;
    uint32_t above = 0;
    uint32_t above_before = 0;
    uint32_t predictor = 0;

    curr = data[idx];

    if (idx >= pxl_size) { before = data[idx - pxl_size]; }

    if (prev) { above = prev[idx]; }

    if (prev && idx >= pxl_size) { above_before = prev[idx - pxl_size]; }

    if (filter == LDG_FMT_PNG_FILTER_SUB) { predictor = before; }
    else if (filter == LDG_FMT_PNG_FILTER_UP) { predictor = above; }
    else if (filter == LDG_FMT_PNG_FILTER_MEAN) { predictor = (before + above) >> LDG_FMT_PNG_FILTER_MEAN_SHIFT; }
    else if (filter == LDG_FMT_PNG_FILTER_PAETH) { predictor = png_paeth_get(before, above, above_before); }

    return (curr - predictor) & LDG_BYTE_MASK;
}

static void png_ln_filter(uint8_t *ln, const uint8_t *prev, uint64_t ln_size, uint32_t pxl_size)
{
    uint8_t *data = 0x0;
    uint64_t cost_best = UINT64_MAX;
    uint64_t cost = 0;
    uint64_t idx = 0;
    uint32_t filter_best = LDG_FMT_PNG_FILTER_NONE;
    uint32_t filter = 0;
    uint32_t filtered = 0;

    data = ln + LDG_FMT_PNG_FILTER_BYTE_SIZE;

    for (filter = 0; filter < LDG_FMT_PNG_FILTER_CUNT; filter++)
    {
        cost = 0;

        for (idx = 0; idx < ln_size; idx++)
        {
            filtered = png_filtered_get(filter, data, prev, idx, pxl_size);

            if (filtered < LDG_FMT_PNG_FILTER_COST_SIGN) { cost += filtered; }
            else { cost += LDG_FMT_PNG_FILTER_COST_WRAP - filtered; }
        }

        if (cost < cost_best)
        {
            cost_best = cost;
            filter_best = filter;
        }
    }

    idx = ln_size;

    while (idx > 0)
    {
        idx--;
        data[idx] = (uint8_t)png_filtered_get(filter_best, data, prev, idx, pxl_size);
    }

    ln[0] = (uint8_t)filter_best;
}

uint32_t ldg_fmt_png_size_get(uint32_t width, uint32_t height, uint32_t bpp, uint64_t *out)
{
    uint64_t filtered_size = 0;
    uint64_t total = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;

    ret = png_dim_ck(width, height, bpp, &filtered_size, &total);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    *out = total;

    return LDG_ERR_AOK;
}

uint32_t ldg_fmt_png_buff_size_get(uint32_t width, uint32_t height, uint32_t bpp, uint64_t *out)
{
    uint64_t filtered_size = 0;
    uint64_t total = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;

    ret = png_dim_ck(width, height, bpp, &filtered_size, &total);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    *out = filtered_size;

    return LDG_ERR_AOK;
}

uint32_t ldg_fmt_png_encode(ldg_compress_deflate_ctx_t *ctx, const uint8_t *src, uint32_t width, uint32_t height, uint64_t stride, uint32_t bpp, uint8_t *buff, uint64_t buff_cap, uint8_t *dst, uint64_t cap, uint64_t *out_len)
{
    uint8_t *chunk = 0x0;
    uint8_t *ln = 0x0;
    const uint8_t *prev = 0x0;
    uint64_t filtered_size = 0;
    uint64_t total = 0;
    uint64_t ln_size = 0;
    uint64_t zlib_len = 0;
    uint32_t pxl_size = 0;
    uint32_t row = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!ctx || !src || !buff || !dst || !out_len)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_len = 0;

    ret = png_dim_ck(width, height, bpp, &filtered_size, &total);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(stride < (uint64_t)width * LDG_FMT_PNG_SRC_CHANNEL_CUNT)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(buff_cap < filtered_size || cap < total)) { return LDG_ERR_FULL; }

    pxl_size = bpp / LDG_BYTE_BITS;
    ln_size = (uint64_t)width * pxl_size;

    png_raw_fill(src, width, height, stride, pxl_size, buff);

    row = height;

    while (row > 0)
    {
        row--;
        ln = buff + ((uint64_t)row * (ln_size + LDG_FMT_PNG_FILTER_BYTE_SIZE));
        prev = 0x0;

        if (row > 0) { prev = ln - ln_size; }

        png_ln_filter(ln, prev, ln_size, pxl_size);
    }

    ret = ldg_mem_cpy(dst, LDG_FMT_PNG_SIGNATURE, LDG_FMT_PNG_SIGNATURE_SIZE);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    chunk = dst + LDG_FMT_PNG_SIGNATURE_SIZE;

    ret = ldg_mem_zero(chunk, LDG_FMT_PNG_CHUNK_OVERHEAD + LDG_FMT_PNG_IHDR_DATA_SIZE);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_mem_cpy(chunk + LDG_FMT_PNG_CHUNK_LEN_SIZE, LDG_FMT_PNG_TYPE_IHDR, LDG_FMT_PNG_CHUNK_TYPE_SIZE);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    png_be32_put(chunk + LDG_FMT_PNG_CHUNK_DATA_OFF + LDG_FMT_PNG_IHDR_OFF_WIDTH, width);
    png_be32_put(chunk + LDG_FMT_PNG_CHUNK_DATA_OFF + LDG_FMT_PNG_IHDR_OFF_HEIGHT, height);
    chunk[LDG_FMT_PNG_CHUNK_DATA_OFF + LDG_FMT_PNG_IHDR_OFF_BIT_DEPTH] = (uint8_t)LDG_FMT_PNG_BIT_DEPTH;
    chunk[LDG_FMT_PNG_CHUNK_DATA_OFF + LDG_FMT_PNG_IHDR_OFF_COLOR_TYPE] = (uint8_t)LDG_FMT_PNG_COLOR_TYPE_RGB;

    if (bpp == LDG_FMT_PNG_BPP_RGBA) { chunk[LDG_FMT_PNG_CHUNK_DATA_OFF + LDG_FMT_PNG_IHDR_OFF_COLOR_TYPE] = (uint8_t)LDG_FMT_PNG_COLOR_TYPE_RGBA; }

    ret = png_chunk_close(chunk, LDG_FMT_PNG_IHDR_DATA_SIZE);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    chunk += LDG_FMT_PNG_CHUNK_OVERHEAD + LDG_FMT_PNG_IHDR_DATA_SIZE;

    ret = ldg_mem_cpy(chunk + LDG_FMT_PNG_CHUNK_LEN_SIZE, LDG_FMT_PNG_TYPE_IDAT, LDG_FMT_PNG_CHUNK_TYPE_SIZE);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_compress_deflate(ctx, buff, filtered_size, chunk + LDG_FMT_PNG_CHUNK_DATA_OFF, cap - (uint64_t)(chunk - dst) - LDG_FMT_PNG_CHUNK_OVERHEAD - (LDG_FMT_PNG_CHUNK_OVERHEAD + LDG_FMT_PNG_IEND_DATA_SIZE), &zlib_len);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = png_chunk_close(chunk, (uint32_t)zlib_len);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    chunk += LDG_FMT_PNG_CHUNK_OVERHEAD + zlib_len;

    ret = ldg_mem_cpy(chunk + LDG_FMT_PNG_CHUNK_LEN_SIZE, LDG_FMT_PNG_TYPE_IEND, LDG_FMT_PNG_CHUNK_TYPE_SIZE);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = png_chunk_close(chunk, LDG_FMT_PNG_IEND_DATA_SIZE);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    chunk += LDG_FMT_PNG_CHUNK_OVERHEAD + LDG_FMT_PNG_IEND_DATA_SIZE;

    *out_len = (uint64_t)(chunk - dst);

    return LDG_ERR_AOK;
}
