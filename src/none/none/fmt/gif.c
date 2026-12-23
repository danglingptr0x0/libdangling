#include <stdint.h>

#include <dangling/fmt/gif.h>
#include <dangling/mem/cpy.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/core/bits.h>

#define LDG_FMT_GIF_SIGNATURE "GIF89a"
#define LDG_FMT_GIF_SIGNATURE_SIZE 6U
#define LDG_FMT_GIF_OFF_SCREEN_WIDTH 6U
#define LDG_FMT_GIF_OFF_SCREEN_HEIGHT 8U
#define LDG_FMT_GIF_OFF_SCREEN_FLAGS 10U
#define LDG_FMT_GIF_SCREEN_FLAGS 0xF7U
#define LDG_FMT_GIF_OFF_COLOR_TABLE 13U
#define LDG_FMT_GIF_COLOR_CUNT 256U
#define LDG_FMT_GIF_COLOR_TABLE_SIZE (LDG_FMT_GIF_COLOR_CUNT * LDG_FMT_GIF_SRC_CHANNEL_CUNT)
#define LDG_FMT_GIF_OFF_IMG_DESC (LDG_FMT_GIF_OFF_COLOR_TABLE + LDG_FMT_GIF_COLOR_TABLE_SIZE)
#define LDG_FMT_GIF_IMG_DESC_SIZE 10U
#define LDG_FMT_GIF_IMG_SEP 0x2CU
#define LDG_FMT_GIF_IMG_DESC_OFF_WIDTH 5U
#define LDG_FMT_GIF_IMG_DESC_OFF_HEIGHT 7U
#define LDG_FMT_GIF_OFF_MIN_CODE_SIZE (LDG_FMT_GIF_OFF_IMG_DESC + LDG_FMT_GIF_IMG_DESC_SIZE)
#define LDG_FMT_GIF_MIN_CODE_SIZE_SIZE 1U
#define LDG_FMT_GIF_OFF_DATA (LDG_FMT_GIF_OFF_MIN_CODE_SIZE + LDG_FMT_GIF_MIN_CODE_SIZE_SIZE)
#define LDG_FMT_GIF_HIGH_BYTE_OFF 1U
#define LDG_FMT_GIF_BLK_TERM 0x00U
#define LDG_FMT_GIF_TRAILER 0x3BU
#define LDG_FMT_GIF_TAIL_SIZE 2U
#define LDG_FMT_GIF_SUB_BLK_MAX 255U
#define LDG_FMT_GIF_SUB_BLK_CEIL_BIAS 254U
#define LDG_FMT_GIF_BYTE_CEIL_BIAS 7U
#define LDG_FMT_GIF_DIM_MAX ((uint32_t)UINT16_MAX)
#define LDG_FMT_GIF_LZW_MIN_CODE_SIZE 8U
#define LDG_FMT_GIF_LZW_CODE_SIZE_INIT 9U
#define LDG_FMT_GIF_LZW_CODE_SIZE_MAX 12U
#define LDG_FMT_GIF_LZW_CLEAR 256U
#define LDG_FMT_GIF_LZW_END 257U
#define LDG_FMT_GIF_LZW_FIRST_FREE 258U
#define LDG_FMT_GIF_LZW_NEXT_LIMIT 4095U
#define LDG_FMT_GIF_LZW_CODES_PER_CLEAR (LDG_FMT_GIF_LZW_NEXT_LIMIT - LDG_FMT_GIF_LZW_FIRST_FREE)
#define LDG_FMT_GIF_LZW_CTL_CODE_CUNT 2U
#define LDG_FMT_GIF_DICTIONARY_SLOT_CUNT 5003U
#define LDG_FMT_GIF_DICTIONARY_KEY_SHIFT 12U
#define LDG_FMT_GIF_DICTIONARY_CODE_MASK 0xFFFU
#define LDG_FMT_GIF_DICTIONARY_EMPTY 0U
#define LDG_FMT_GIF_CUBE_LVL_CUNT 6U
#define LDG_FMT_GIF_CUBE_LVL_MAX 5U
#define LDG_FMT_GIF_CUBE_SIZE 216U
#define LDG_FMT_GIF_GRAY_LVL_MAX 39U
#define LDG_FMT_GIF_GRAY_ROUND 19U
#define LDG_FMT_GIF_CHANNEL_MAX 255U
#define LDG_FMT_GIF_CHANNEL_ROUND 127U
#define LDG_FMT_GIF_MEAN_ROUND 1U
#define LDG_FMT_GIF_RED_IDX 0U
#define LDG_FMT_GIF_GREEN_IDX 1U
#define LDG_FMT_GIF_BLUE_IDX 2U
#define LDG_FMT_GIF_DICTIONARY_SIZE (LDG_FMT_GIF_DICTIONARY_SLOT_CUNT * (uint64_t)sizeof(uint32_t))
#define LDG_FMT_GIF_PALETTE_SLOT_CUNT 512U
#define LDG_FMT_GIF_PALETTE_SLOT_MASK (LDG_FMT_GIF_PALETTE_SLOT_CUNT - 1U)
#define LDG_FMT_GIF_PALETTE_HASH_MUL 2654435761U
#define LDG_FMT_GIF_PALETTE_HASH_SHIFT 23U
#define LDG_FMT_GIF_PALETTE_KEY_BIAS 1U
#define LDG_FMT_GIF_PALETTE_KEY_NONE 0U
#define LDG_FMT_GIF_PALETTE_PROBE_STEP 1U
#define LDG_FMT_GIF_PALETTE_KEY_SIZE (LDG_FMT_GIF_PALETTE_SLOT_CUNT * (uint64_t)sizeof(uint32_t))
#define LDG_FMT_GIF_PALETTE_IDX_SIZE (LDG_FMT_GIF_PALETTE_SLOT_CUNT * (uint64_t)sizeof(uint8_t))
#define LDG_FMT_GIF_BUFF_SIZE (LDG_FMT_GIF_DICTIONARY_SIZE + LDG_FMT_GIF_PALETTE_KEY_SIZE + LDG_FMT_GIF_PALETTE_IDX_SIZE)

typedef struct gif_palette
{
    uint32_t *key;
    uint8_t *idx;
    uint32_t cunt;
    uint8_t is_exact;
    uint8_t pudding[3];
} gif_palette_t;

typedef struct gif_stream
{
    uint8_t *dst;
    uint64_t pos;
    uint64_t blk_len_pos;
    uint32_t blk_len;
    uint32_t bit_buff;
    uint32_t bit_cunt;
    uint32_t code_size;
    uint32_t next;
    uint8_t pudding[4];
} gif_stream_t;

static void gif_le16_put(uint8_t *dst, uint64_t off, uint32_t val)
{
    dst[off] = (uint8_t)(val & LDG_BYTE_MASK);
    dst[off + LDG_FMT_GIF_HIGH_BYTE_OFF] = (uint8_t)((val >> LDG_BYTE_SHIFT_1) & LDG_BYTE_MASK);
}

static uint32_t gif_dim_ck(uint32_t width, uint32_t height, uint64_t *out_total)
{
    uint64_t pxl_cunt = 0;
    uint64_t code_cunt = 0;
    uint64_t data_size = 0;
    uint64_t blk_cunt = 0;

    if (LDG_UNLIKELY(width == 0 || height == 0 || width > LDG_FMT_GIF_DIM_MAX || height > LDG_FMT_GIF_DIM_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    pxl_cunt = (uint64_t)width * height;
    code_cunt = pxl_cunt + (pxl_cunt / LDG_FMT_GIF_LZW_CODES_PER_CLEAR) + LDG_FMT_GIF_LZW_CTL_CODE_CUNT;
    data_size = ((code_cunt * LDG_FMT_GIF_LZW_CODE_SIZE_MAX) + LDG_FMT_GIF_BYTE_CEIL_BIAS) / LDG_BYTE_BITS;
    blk_cunt = (data_size + LDG_FMT_GIF_SUB_BLK_CEIL_BIAS) / LDG_FMT_GIF_SUB_BLK_MAX;

    *out_total = LDG_FMT_GIF_OFF_DATA + data_size + blk_cunt + LDG_FMT_GIF_TAIL_SIZE;

    return LDG_ERR_AOK;
}

static uint32_t gif_dist_square_get(uint32_t lhs, uint32_t rhs)
{
    uint32_t dist = 0;

    dist = lhs - rhs;

    if (rhs > lhs) { dist = rhs - lhs; }

    return dist * dist;
}

static uint32_t gif_gray_val_get(uint32_t lvl)
{
    return ((lvl * LDG_FMT_GIF_CHANNEL_MAX) + LDG_FMT_GIF_GRAY_ROUND) / LDG_FMT_GIF_GRAY_LVL_MAX;
}

static uint32_t gif_cube_lvl_get(uint32_t val)
{
    return ((val * LDG_FMT_GIF_CUBE_LVL_MAX) + LDG_FMT_GIF_CHANNEL_ROUND) / LDG_FMT_GIF_CHANNEL_MAX;
}

static uint32_t gif_cube_val_get(uint32_t lvl)
{
    return (lvl * LDG_FMT_GIF_CHANNEL_MAX) / LDG_FMT_GIF_CUBE_LVL_MAX;
}

static void gif_color_table_wr(uint8_t *dst)
{
    uint8_t *entry = 0x0;
    uint32_t idx = 0;
    uint32_t gray = 0;

    entry = dst;

    for (idx = 0; idx < LDG_FMT_GIF_CUBE_SIZE; idx++)
    {
        entry[LDG_FMT_GIF_RED_IDX] = (uint8_t)gif_cube_val_get(idx / (LDG_FMT_GIF_CUBE_LVL_CUNT * LDG_FMT_GIF_CUBE_LVL_CUNT));
        entry[LDG_FMT_GIF_GREEN_IDX] = (uint8_t)gif_cube_val_get((idx / LDG_FMT_GIF_CUBE_LVL_CUNT) % LDG_FMT_GIF_CUBE_LVL_CUNT);
        entry[LDG_FMT_GIF_BLUE_IDX] = (uint8_t)gif_cube_val_get(idx % LDG_FMT_GIF_CUBE_LVL_CUNT);
        entry += LDG_FMT_GIF_SRC_CHANNEL_CUNT;
    }

    for (idx = LDG_FMT_GIF_CUBE_SIZE; idx < LDG_FMT_GIF_COLOR_CUNT; idx++)
    {
        gray = gif_gray_val_get(idx - LDG_FMT_GIF_CUBE_SIZE);
        entry[LDG_FMT_GIF_RED_IDX] = (uint8_t)gray;
        entry[LDG_FMT_GIF_GREEN_IDX] = (uint8_t)gray;
        entry[LDG_FMT_GIF_BLUE_IDX] = (uint8_t)gray;
        entry += LDG_FMT_GIF_SRC_CHANNEL_CUNT;
    }
}

static uint32_t gif_color_idx_get(const uint8_t *px)
{
    uint32_t red = 0;
    uint32_t green = 0;
    uint32_t blue = 0;
    uint32_t red_lvl = 0;
    uint32_t green_lvl = 0;
    uint32_t blue_lvl = 0;
    uint32_t mean = 0;
    uint32_t gray_lvl = 0;
    uint32_t gray = 0;
    uint32_t dist_cube = 0;
    uint32_t dist_gray = 0;

    red = px[LDG_FMT_GIF_RED_IDX];
    green = px[LDG_FMT_GIF_GREEN_IDX];
    blue = px[LDG_FMT_GIF_BLUE_IDX];
    red_lvl = gif_cube_lvl_get(red);
    green_lvl = gif_cube_lvl_get(green);
    blue_lvl = gif_cube_lvl_get(blue);
    mean = (red + green + blue + LDG_FMT_GIF_MEAN_ROUND) / LDG_FMT_GIF_SRC_CHANNEL_CUNT;
    gray_lvl = ((mean * LDG_FMT_GIF_GRAY_LVL_MAX) + LDG_FMT_GIF_CHANNEL_ROUND) / LDG_FMT_GIF_CHANNEL_MAX;
    gray = gif_gray_val_get(gray_lvl);

    dist_cube = gif_dist_square_get(red, gif_cube_val_get(red_lvl)) + gif_dist_square_get(green, gif_cube_val_get(green_lvl)) + gif_dist_square_get(blue, gif_cube_val_get(blue_lvl));
    dist_gray = gif_dist_square_get(red, gray) + gif_dist_square_get(green, gray) + gif_dist_square_get(blue, gray);

    if (dist_gray < dist_cube) { return LDG_FMT_GIF_CUBE_SIZE + gray_lvl; }

    return (((red_lvl * LDG_FMT_GIF_CUBE_LVL_CUNT) + green_lvl) * LDG_FMT_GIF_CUBE_LVL_CUNT) + blue_lvl;
}

static uint32_t gif_palette_key_get(const uint8_t *px)
{
    uint32_t rgb = 0;

    rgb = ((uint32_t)px[LDG_FMT_GIF_RED_IDX] << LDG_BYTE_SHIFT_2) | ((uint32_t)px[LDG_FMT_GIF_GREEN_IDX] << LDG_BYTE_SHIFT_1) | (uint32_t)px[LDG_FMT_GIF_BLUE_IDX];

    return rgb + LDG_FMT_GIF_PALETTE_KEY_BIAS;
}

static uint32_t gif_palette_slot_get(const uint32_t *key, uint32_t val)
{
    uint32_t slot = 0;

    slot = (val * LDG_FMT_GIF_PALETTE_HASH_MUL) >> LDG_FMT_GIF_PALETTE_HASH_SHIFT;

    while (key[slot] != LDG_FMT_GIF_PALETTE_KEY_NONE && key[slot] != val) { slot = (slot + LDG_FMT_GIF_PALETTE_PROBE_STEP) & LDG_FMT_GIF_PALETTE_SLOT_MASK; }

    return slot;
}

static uint32_t gif_palette_build(gif_palette_t *pal, const uint8_t *src, uint32_t width, uint32_t height, uint64_t stride, uint8_t *table)
{
    const uint8_t *px = 0x0;
    uint8_t *entry = 0x0;
    uint32_t val = 0;
    uint32_t last = LDG_FMT_GIF_PALETTE_KEY_NONE;
    uint32_t slot = 0;
    uint32_t row = 0;
    uint32_t col = 0;
    uint32_t ret = 0;

    pal->cunt = 0;
    pal->is_exact = LDG_TRUTH_FALSE;

    ret = ldg_mem_zero(pal->key, LDG_FMT_GIF_PALETTE_KEY_SIZE);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    for (row = 0; row < height; row++)
    {
        for (col = 0; col < width; col++)
        {
            px = src + ((uint64_t)row * stride) + ((uint64_t)col * LDG_FMT_GIF_SRC_CHANNEL_CUNT);
            val = gif_palette_key_get(px);

            if (val == last) { continue; }

            last = val;
            slot = gif_palette_slot_get(pal->key, val);

            if (pal->key[slot] == val) { continue; }

            if (pal->cunt == LDG_FMT_GIF_COLOR_CUNT) { return LDG_ERR_AOK; }

            pal->key[slot] = val;
            pal->idx[slot] = (uint8_t)pal->cunt;
            entry = table + ((uint64_t)pal->cunt * LDG_FMT_GIF_SRC_CHANNEL_CUNT);
            entry[LDG_FMT_GIF_RED_IDX] = px[LDG_FMT_GIF_RED_IDX];
            entry[LDG_FMT_GIF_GREEN_IDX] = px[LDG_FMT_GIF_GREEN_IDX];
            entry[LDG_FMT_GIF_BLUE_IDX] = px[LDG_FMT_GIF_BLUE_IDX];
            pal->cunt++;
        }
    }

    pal->is_exact = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

static uint32_t gif_px_idx_get(const gif_palette_t *pal, const uint8_t *px)
{
    if (pal->is_exact == LDG_TRUTH_TRUE) { return pal->idx[gif_palette_slot_get(pal->key, gif_palette_key_get(px))]; }

    return gif_color_idx_get(px);
}

static void gif_byte_put(gif_stream_t *stream, uint32_t val)
{
    if (stream->blk_len == 0)
    {
        stream->blk_len_pos = stream->pos;
        stream->pos++;
    }

    stream->dst[stream->pos] = (uint8_t)val;
    stream->pos++;
    stream->blk_len++;

    if (stream->blk_len == LDG_FMT_GIF_SUB_BLK_MAX)
    {
        stream->dst[stream->blk_len_pos] = (uint8_t)LDG_FMT_GIF_SUB_BLK_MAX;
        stream->blk_len = 0;
    }
}

static void gif_code_put(gif_stream_t *stream, uint32_t code)
{
    stream->bit_buff = stream->bit_buff | (code << stream->bit_cunt);
    stream->bit_cunt += stream->code_size;

    while (stream->bit_cunt >= LDG_BYTE_BITS)
    {
        gif_byte_put(stream, stream->bit_buff & LDG_BYTE_MASK);
        stream->bit_buff = stream->bit_buff >> LDG_BYTE_BITS;
        stream->bit_cunt -= LDG_BYTE_BITS;
    }

    if (stream->next >= LDG_BIT(stream->code_size) && stream->code_size < LDG_FMT_GIF_LZW_CODE_SIZE_MAX) { stream->code_size++; }
}

static void gif_stream_finish(gif_stream_t *stream)
{
    if (stream->bit_cunt > 0)
    {
        gif_byte_put(stream, stream->bit_buff & LDG_BYTE_MASK);
        stream->bit_buff = 0;
        stream->bit_cunt = 0;
    }

    if (stream->blk_len > 0) { stream->dst[stream->blk_len_pos] = (uint8_t)stream->blk_len; }

    stream->dst[stream->pos] = (uint8_t)LDG_FMT_GIF_BLK_TERM;
    stream->pos++;
    stream->dst[stream->pos] = (uint8_t)LDG_FMT_GIF_TRAILER;
    stream->pos++;
}

static uint32_t gif_dictionary_slot_get(const uint32_t *dictionary, uint32_t key)
{
    uint32_t slot = 0;

    slot = key % LDG_FMT_GIF_DICTIONARY_SLOT_CUNT;

    while (dictionary[slot] != LDG_FMT_GIF_DICTIONARY_EMPTY && (dictionary[slot] >> LDG_FMT_GIF_DICTIONARY_KEY_SHIFT) != key)
    {
        slot++;

        if (slot == LDG_FMT_GIF_DICTIONARY_SLOT_CUNT) { slot = 0; }
    }

    return slot;
}

static uint32_t gif_lzw_rst(gif_stream_t *stream, uint32_t *dictionary)
{
    stream->next = LDG_FMT_GIF_LZW_FIRST_FREE;
    stream->code_size = LDG_FMT_GIF_LZW_CODE_SIZE_INIT;

    return ldg_mem_zero(dictionary, LDG_FMT_GIF_DICTIONARY_SLOT_CUNT * (uint64_t)sizeof(uint32_t));
}

static uint32_t gif_lzw_wr(gif_stream_t *stream, uint32_t *dictionary, const gif_palette_t *pal, const uint8_t *src, uint32_t width, uint32_t height, uint64_t stride)
{
    uint32_t prefix = 0;
    uint32_t color = 0;
    uint32_t key = 0;
    uint32_t slot = 0;
    uint32_t row = 0;
    uint32_t col = 0;
    uint32_t ret = 0;
    uint8_t prefix_set = LDG_TRUTH_FALSE;

    ret = gif_lzw_rst(stream, dictionary);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    gif_code_put(stream, LDG_FMT_GIF_LZW_CLEAR);

    for (row = 0; row < height; row++)
    {
        for (col = 0; col < width; col++)
        {
            color = gif_px_idx_get(pal, src + ((uint64_t)row * stride) + ((uint64_t)col * LDG_FMT_GIF_SRC_CHANNEL_CUNT));

            if (prefix_set == LDG_TRUTH_FALSE)
            {
                prefix = color;
                prefix_set = LDG_TRUTH_TRUE;
                continue;
            }

            key = (prefix << LDG_BYTE_BITS) | color;
            slot = gif_dictionary_slot_get(dictionary, key);

            if (dictionary[slot] != LDG_FMT_GIF_DICTIONARY_EMPTY)
            {
                prefix = dictionary[slot] & LDG_FMT_GIF_DICTIONARY_CODE_MASK;
                continue;
            }

            gif_code_put(stream, prefix);

            if (stream->next >= LDG_FMT_GIF_LZW_NEXT_LIMIT)
            {
                gif_code_put(stream, LDG_FMT_GIF_LZW_CLEAR);

                ret = gif_lzw_rst(stream, dictionary);
                if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
            }
            else
            {
                dictionary[slot] = (key << LDG_FMT_GIF_DICTIONARY_KEY_SHIFT) | stream->next;
                stream->next++;
            }

            prefix = color;
        }
    }

    gif_code_put(stream, prefix);
    gif_code_put(stream, LDG_FMT_GIF_LZW_END);

    return LDG_ERR_AOK;
}

uint32_t ldg_fmt_gif_size_get(uint32_t width, uint32_t height, uint64_t *out)
{
    uint64_t total = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;

    ret = gif_dim_ck(width, height, &total);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    *out = total;

    return LDG_ERR_AOK;
}

uint32_t ldg_fmt_gif_buff_size_get(uint64_t *out)
{
    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = LDG_FMT_GIF_BUFF_SIZE;

    return LDG_ERR_AOK;
}

uint32_t ldg_fmt_gif_encode(const uint8_t *src, uint32_t width, uint32_t height, uint64_t stride, void *buff, uint64_t buff_cap, uint8_t *dst, uint64_t cap, uint64_t *out_len)
{
    gif_stream_t stream = LDG_STRUCT_ZERO_INIT;
    gif_palette_t pal = LDG_STRUCT_ZERO_INIT;
    uint32_t *dictionary = 0x0;
    uint64_t total = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!src || !buff || !dst || !out_len)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_len = 0;

    ret = gif_dim_ck(width, height, &total);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(stride < (uint64_t)width * LDG_FMT_GIF_SRC_CHANNEL_CUNT)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(((uintptr_t)buff & LDG_WORD_MASK) != 0)) { return LDG_ERR_MEM_ALIGNMENT; }

    if (LDG_UNLIKELY(buff_cap < LDG_FMT_GIF_BUFF_SIZE || cap < total)) { return LDG_ERR_FULL; }

    dictionary = buff;
    pal.key = dictionary + LDG_FMT_GIF_DICTIONARY_SLOT_CUNT;
    pal.idx = (uint8_t *)(pal.key + LDG_FMT_GIF_PALETTE_SLOT_CUNT);

    ret = ldg_mem_zero(dst, LDG_FMT_GIF_OFF_DATA);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_mem_cpy(dst, LDG_FMT_GIF_SIGNATURE, LDG_FMT_GIF_SIGNATURE_SIZE);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    gif_le16_put(dst, LDG_FMT_GIF_OFF_SCREEN_WIDTH, width);
    gif_le16_put(dst, LDG_FMT_GIF_OFF_SCREEN_HEIGHT, height);
    dst[LDG_FMT_GIF_OFF_SCREEN_FLAGS] = (uint8_t)LDG_FMT_GIF_SCREEN_FLAGS;

    ret = gif_palette_build(&pal, src, width, height, stride, dst + LDG_FMT_GIF_OFF_COLOR_TABLE);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (pal.is_exact != LDG_TRUTH_TRUE)
    {
        ret = ldg_mem_zero(dst + LDG_FMT_GIF_OFF_COLOR_TABLE, LDG_FMT_GIF_COLOR_TABLE_SIZE);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

        gif_color_table_wr(dst + LDG_FMT_GIF_OFF_COLOR_TABLE);
    }

    dst[LDG_FMT_GIF_OFF_IMG_DESC] = (uint8_t)LDG_FMT_GIF_IMG_SEP;
    gif_le16_put(dst, LDG_FMT_GIF_OFF_IMG_DESC + LDG_FMT_GIF_IMG_DESC_OFF_WIDTH, width);
    gif_le16_put(dst, LDG_FMT_GIF_OFF_IMG_DESC + LDG_FMT_GIF_IMG_DESC_OFF_HEIGHT, height);
    dst[LDG_FMT_GIF_OFF_MIN_CODE_SIZE] = (uint8_t)LDG_FMT_GIF_LZW_MIN_CODE_SIZE;

    stream.dst = dst;
    stream.pos = LDG_FMT_GIF_OFF_DATA;

    ret = gif_lzw_wr(&stream, dictionary, &pal, src, width, height, stride);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    gif_stream_finish(&stream);

    *out_len = stream.pos;

    return LDG_ERR_AOK;
}
