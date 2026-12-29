#include <stdint.h>

#include <dangling/compress/inflate.h>
#include <dangling/core/bits.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/hash/adler32.h>
#include <dangling/mem/alloc.h>
#include <dangling/mem/cpy.h>

#define LDG_INFLATE_WIN_SIZE 32768
#define LDG_INFLATE_WIN_MASK 32767
#define LDG_INFLATE_CODE_LEN_MAX 15
#define LDG_INFLATE_CODE_LEN_CUNT 16
#define LDG_INFLATE_CODE_FIRST_CUNT 2
#define LDG_INFLATE_LOW_BIT_MASK 1
#define LDG_INFLATE_LEN_SYM_MAX 288
#define LDG_INFLATE_DIST_SYM_MAX 30
#define LDG_INFLATE_DYNAMIC_SYM_MAX 19
#define LDG_INFLATE_SYM_MASK 0x01FF
#define LDG_INFLATE_LEN_MASK 0xF000
#define LDG_INFLATE_LEN_SHIFT 12
#define LDG_INFLATE_SYM_END 256
#define LDG_INFLATE_SYM_LEN_FIRST 257
#define LDG_INFLATE_LEN_CODE_CUNT 29
#define LDG_INFLATE_LEN_FINAL 28
#define LDG_INFLATE_LEN_MIN 3
#define LDG_INFLATE_LEN_MAX 258
#define LDG_INFLATE_LEN_STEP_CUNT 4
#define LDG_INFLATE_DIST_STEP_CUNT 2
#define LDG_INFLATE_FINAL_BIT_CUNT 1
#define LDG_INFLATE_KIND_BIT_CUNT 2
#define LDG_INFLATE_HDR_BIT_CUNT 3
#define LDG_INFLATE_KIND_RAW 0
#define LDG_INFLATE_KIND_FIXED 1
#define LDG_INFLATE_KIND_DYNAMIC 2
#define LDG_INFLATE_RAW_LEN_BIT_CUNT 16
#define LDG_INFLATE_RAW_LEN_MASK 0xFFFF
#define LDG_INFLATE_FIXED_BIT_CUNT 8
#define LDG_INFLATE_FIXED_LITERAL_LOW_CUNT 144
#define LDG_INFLATE_FIXED_LITERAL_BIT_CUNT 9
#define LDG_INFLATE_FIXED_LEN_LOW_END 280
#define LDG_INFLATE_FIXED_LEN_BIT_CUNT 7
#define LDG_INFLATE_FIXED_DIST_BIT_CUNT 5
#define LDG_INFLATE_DYNAMIC_HDR_BIT_CUNT 14
#define LDG_INFLATE_LEN_CUNT_BIT_CUNT 5
#define LDG_INFLATE_DIST_CUNT_BIT_CUNT 5
#define LDG_INFLATE_DYNAMIC_CUNT_BIT_CUNT 4
#define LDG_INFLATE_DYNAMIC_CUNT_MIN 4
#define LDG_INFLATE_DYNAMIC_LEN_BIT_CUNT 3
#define LDG_INFLATE_DYNAMIC_SIDE_FIRST 4
#define LDG_INFLATE_DYNAMIC_SIDE_CUNT 2
#define LDG_INFLATE_DYNAMIC_MID 8
#define LDG_INFLATE_DYNAMIC_MID_LOW 7
#define LDG_INFLATE_RUN_SYM_CUNT 3
#define LDG_INFLATE_RUN_CPY 16
#define LDG_INFLATE_RUN_ZERO 17
#define LDG_INFLATE_RUN_CPY_BIT_CUNT 2
#define LDG_INFLATE_RUN_ZERO_BIT_CUNT 3
#define LDG_INFLATE_RUN_ZERO_FULL_BIT_CUNT 7
#define LDG_INFLATE_RUN_MIN 3
#define LDG_INFLATE_RUN_ZERO_FULL_MIN 11
#define LDG_INFLATE_HDR_LEN 2
#define LDG_INFLATE_HDR_KIND_DEFLATE 8
#define LDG_INFLATE_HDR_WIN_MAX 7
#define LDG_INFLATE_HDR_CK_MOD 31
#define LDG_INFLATE_HDR_FLAG_MASK 0x20
#define LDG_INFLATE_CKSUM_LEN 4

typedef enum inflate_stage
{
    INFLATE_STAGE_HDR,
    INFLATE_STAGE_RAW_LEN,
    INFLATE_STAGE_RAW_CK,
    INFLATE_STAGE_RAW_CPY,
    INFLATE_STAGE_DYNAMIC_HDR,
    INFLATE_STAGE_DYNAMIC_LEN,
    INFLATE_STAGE_DYNAMIC_SYM,
    INFLATE_STAGE_LITERAL,
    INFLATE_STAGE_LEN_EXTRA,
    INFLATE_STAGE_DIST,
    INFLATE_STAGE_DIST_EXTRA,
    INFLATE_STAGE_CPY,
    INFLATE_STAGE_COMPLETE,
    INFLATE_STAGE_FAIL
} inflate_stage_t;

typedef struct inflate_state
{
    const uint8_t *src;
    uint8_t *dst;
    uint8_t *win;
    uint64_t src_len;
    uint64_t src_pos;
    uint64_t dst_cap;
    uint64_t dst_pos;
    uint32_t win_pos;
    uint32_t win_cunt;
    uint32_t bit_buff;
    uint32_t bit_cunt;
    uint32_t stage;
    uint32_t final;
    uint32_t rest;
    uint32_t dist;
    uint32_t sym;
    uint32_t idx;
    uint32_t code_len;
    uint32_t len_sym_cunt;
    uint32_t dist_sym_cunt;
    uint32_t dynamic_sym_cunt;
    uint16_t len_cunt[LDG_INFLATE_CODE_LEN_CUNT];
    uint16_t dist_cunt[LDG_INFLATE_CODE_LEN_CUNT];
    uint16_t dynamic_cunt[LDG_INFLATE_CODE_LEN_CUNT];
    uint16_t len_code[LDG_INFLATE_LEN_SYM_MAX];
    uint16_t dist_code[LDG_INFLATE_DIST_SYM_MAX];
    uint16_t dynamic_code[LDG_INFLATE_DYNAMIC_SYM_MAX];
    uint8_t pudding[6];
} inflate_state_t;

struct ldg_compress_inflate_ctx
{
    inflate_state_t state;
    uint8_t win[LDG_INFLATE_WIN_SIZE];
};

static uint32_t inflate_bit_fill(inflate_state_t *state)
{
    if (state->src_pos >= state->src_len) { return LDG_ERR_AGAIN; }

    state->bit_buff |= (uint32_t)state->src[state->src_pos] << state->bit_cunt;
    state->src_pos++;
    state->bit_cunt += LDG_BYTE_BITS;

    return LDG_ERR_AOK;
}

static uint32_t inflate_bit_reserve(inflate_state_t *state, uint32_t cunt)
{
    uint32_t res = 0;

    while (state->bit_cunt < cunt)
    {
        res = inflate_bit_fill(state);
        if (res != LDG_ERR_AOK) { return res; }
    }

    return LDG_ERR_AOK;
}

static void inflate_bit_consume(inflate_state_t *state, uint32_t cunt)
{
    state->bit_buff >>= cunt;
    state->bit_cunt -= cunt;
}

static uint32_t inflate_bit_get(inflate_state_t *state, uint32_t cunt)
{
    uint32_t val = state->bit_buff & ~(UINT32_MAX << cunt);

    inflate_bit_consume(state, cunt);

    return val;
}

static void inflate_out_put(inflate_state_t *state, uint8_t val)
{
    state->dst[state->dst_pos] = val;
    state->dst_pos++;

    if (!state->win) { return; }

    state->win[state->win_pos] = val;
    state->win_pos++;
    state->win_pos &= LDG_INFLATE_WIN_MASK;
    if (state->win_cunt < LDG_INFLATE_WIN_SIZE) { state->win_cunt++; }
}

static uint8_t inflate_win_get(const inflate_state_t *state, uint32_t dist)
{
    if (!state->win) { return state->dst[state->dst_pos - dist]; }

    return state->win[(state->win_pos - dist) & LDG_INFLATE_WIN_MASK];
}

static uint8_t inflate_dist_ok_is(const inflate_state_t *state, uint32_t dist)
{
    if (!state->win && (uint64_t)dist <= state->dst_pos) { return LDG_TRUTH_TRUE; }

    if (state->win && dist <= state->win_cunt) { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}

static uint32_t inflate_sym_find(const inflate_state_t *state, const uint16_t *cunt, const uint16_t *code, uint32_t *sym_out, uint32_t *len_out)
{
    uint32_t val = 0;
    uint32_t first = 0;
    uint32_t idx = 0;
    uint32_t pos = 0;
    uint32_t num = 0;

    for (pos = 0; pos < LDG_INFLATE_CODE_LEN_MAX; pos++)
    {
        if (pos >= state->bit_cunt) { return LDG_ERR_AGAIN; }

        val |= (state->bit_buff >> pos) & LDG_INFLATE_LOW_BIT_MASK;
        num = cunt[pos + 1];
        if (val < first + num)
        {
            *sym_out = (uint32_t)code[idx + (val - first)] & LDG_INFLATE_SYM_MASK;
            *len_out = pos;
            (*len_out)++;
            return LDG_ERR_AOK;
        }

        idx += num;
        first += num;
        first += first;
        val += val;
    }

    return LDG_ERR_INVALID;
}

static uint32_t inflate_sym_rd(inflate_state_t *state, const uint16_t *cunt, const uint16_t *code, uint32_t *sym_out, uint32_t *len_out)
{
    uint32_t res = 0;

    while (LDG_TRUTH_TRUE)
    {
        res = inflate_sym_find(state, cunt, code, sym_out, len_out);
        if (res != LDG_ERR_AGAIN) { return res; }

        res = inflate_bit_fill(state);
        if (res != LDG_ERR_AOK) { return res; }
    }
}

static uint32_t inflate_code_fill(uint16_t *cunt, uint16_t *code, uint32_t num, uint32_t *out)
{
    uint16_t off[LDG_INFLATE_CODE_LEN_CUNT] = LDG_ARR_ZERO_INIT;
    uint32_t idx = 0;
    uint32_t len = 0;
    uint32_t rest = LDG_INFLATE_CODE_FIRST_CUNT;
    uint32_t at = 0;

    *out = 0;

    for (len = 0; len < LDG_INFLATE_CODE_LEN_CUNT; len++) { cunt[len] = 0; }

    for (idx = 0; idx < num; idx++) { cunt[code[idx] >> LDG_INFLATE_LEN_SHIFT]++; }

    if (cunt[0] == num) { return LDG_ERR_AOK; }

    for (len = 1; len < LDG_INFLATE_CODE_LEN_CUNT; len++)
    {
        if (LDG_UNLIKELY((uint32_t)cunt[len] > rest)) { return LDG_ERR_INVALID; }

        rest -= (uint32_t)cunt[len];
        rest += rest;
    }

    for (len = 1; len < LDG_INFLATE_CODE_LEN_MAX; len++) { off[len + 1] = (uint16_t)(off[len] + cunt[len]); }

    for (idx = 0; idx < num; idx++)
    {
        len = (uint32_t)code[idx] >> LDG_INFLATE_LEN_SHIFT;
        if (len == 0) { continue; }

        at = off[len];
        code[at] = (uint16_t)(((uint32_t)code[at] & LDG_INFLATE_LEN_MASK) | idx);
        off[len]++;
    }

    *out = rest;

    return LDG_ERR_AOK;
}

static void inflate_code_len_set(inflate_state_t *state, uint32_t idx, uint32_t len)
{
    uint16_t *slot = (idx < state->len_sym_cunt) ? &state->len_code[idx] : &state->dist_code[idx - state->len_sym_cunt];

    *slot = (uint16_t)(((uint32_t)*slot & LDG_INFLATE_SYM_MASK) | (len << LDG_INFLATE_LEN_SHIFT));
    state->code_len = len;
}

static void inflate_len_get(uint32_t idx, uint32_t *base_out, uint32_t *extra_out)
{
    *extra_out = 0;
    *base_out = idx + LDG_INFLATE_LEN_MIN;

    if (idx == LDG_INFLATE_LEN_FINAL)
    {
        *base_out = LDG_INFLATE_LEN_MAX;
        return;
    }

    if (idx < LDG_INFLATE_LEN_STEP_CUNT) { return; }

    *extra_out = (idx - LDG_INFLATE_LEN_STEP_CUNT) / LDG_INFLATE_LEN_STEP_CUNT;
    *base_out = ((LDG_INFLATE_LEN_STEP_CUNT + (idx % LDG_INFLATE_LEN_STEP_CUNT)) << *extra_out) + LDG_INFLATE_LEN_MIN;
}

static void inflate_dist_get(uint32_t idx, uint32_t *base_out, uint32_t *extra_out)
{
    *extra_out = 0;
    *base_out = idx;

    if (idx >= LDG_INFLATE_DIST_STEP_CUNT)
    {
        *extra_out = (idx - LDG_INFLATE_DIST_STEP_CUNT) / LDG_INFLATE_DIST_STEP_CUNT;
        *base_out = (LDG_INFLATE_DIST_STEP_CUNT + (idx % LDG_INFLATE_DIST_STEP_CUNT)) << *extra_out;
    }

    (*base_out)++;
}

static uint32_t inflate_dynamic_slot_get(uint32_t idx)
{
    uint32_t slot = 0;
    uint32_t half = 0;

    if (idx < LDG_INFLATE_RUN_SYM_CUNT) { slot = LDG_INFLATE_RUN_CPY + idx; }
    else if (idx >= LDG_INFLATE_DYNAMIC_SIDE_FIRST)
    {
        half = (idx - LDG_INFLATE_DYNAMIC_SIDE_FIRST) / LDG_INFLATE_DYNAMIC_SIDE_CUNT;
        slot = LDG_INFLATE_DYNAMIC_MID + half;
        if ((idx - LDG_INFLATE_DYNAMIC_SIDE_FIRST) % LDG_INFLATE_DYNAMIC_SIDE_CUNT != 0) { slot = LDG_INFLATE_DYNAMIC_MID_LOW - half; }
    }

    return slot;
}

static uint32_t inflate_fixed_fill(inflate_state_t *state)
{
    uint32_t idx = 0;
    uint32_t len = 0;
    uint32_t rest = 0;
    uint32_t res = 0;

    for (idx = 0; idx < LDG_INFLATE_LEN_SYM_MAX; idx++)
    {
        len = LDG_INFLATE_FIXED_BIT_CUNT;
        if (idx >= LDG_INFLATE_FIXED_LITERAL_LOW_CUNT && idx < LDG_INFLATE_SYM_END) { len = LDG_INFLATE_FIXED_LITERAL_BIT_CUNT; }

        if (idx >= LDG_INFLATE_SYM_END && idx < LDG_INFLATE_FIXED_LEN_LOW_END) { len = LDG_INFLATE_FIXED_LEN_BIT_CUNT; }

        state->len_code[idx] = (uint16_t)(len << LDG_INFLATE_LEN_SHIFT);
    }

    for (idx = 0; idx < LDG_INFLATE_DIST_SYM_MAX; idx++) { state->dist_code[idx] = (uint16_t)(LDG_INFLATE_FIXED_DIST_BIT_CUNT << LDG_INFLATE_LEN_SHIFT); }

    res = inflate_code_fill(state->len_cunt, state->len_code, LDG_INFLATE_LEN_SYM_MAX, &rest);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return inflate_code_fill(state->dist_cunt, state->dist_code, LDG_INFLATE_DIST_SYM_MAX, &rest);
}

static uint32_t inflate_dynamic_fill(inflate_state_t *state)
{
    uint32_t rest = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(((uint32_t)state->len_code[LDG_INFLATE_SYM_END] >> LDG_INFLATE_LEN_SHIFT) == 0)) { return LDG_ERR_INVALID; }

    res = inflate_code_fill(state->len_cunt, state->len_code, state->len_sym_cunt, &rest);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(rest != 0 && (uint32_t)state->len_cunt[0] + (uint32_t)state->len_cunt[1] != state->len_sym_cunt)) { return LDG_ERR_INVALID; }

    res = inflate_code_fill(state->dist_cunt, state->dist_code, state->dist_sym_cunt, &rest);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(rest != 0 && (uint32_t)state->dist_cunt[0] + (uint32_t)state->dist_cunt[1] != state->dist_sym_cunt)) { return LDG_ERR_INVALID; }

    return LDG_ERR_AOK;
}

static uint32_t inflate_hdr_rd(inflate_state_t *state)
{
    uint32_t kind = 0;
    uint32_t res = 0;

    res = inflate_bit_reserve(state, LDG_INFLATE_HDR_BIT_CUNT);
    if (res != LDG_ERR_AOK) { return res; }

    state->final = inflate_bit_get(state, LDG_INFLATE_FINAL_BIT_CUNT);
    kind = inflate_bit_get(state, LDG_INFLATE_KIND_BIT_CUNT);

    if (kind == LDG_INFLATE_KIND_RAW)
    {
        inflate_bit_consume(state, state->bit_cunt % LDG_BYTE_BITS);
        state->stage = INFLATE_STAGE_RAW_LEN;
        return LDG_ERR_AOK;
    }

    if (kind == LDG_INFLATE_KIND_FIXED)
    {
        state->stage = INFLATE_STAGE_LITERAL;
        return inflate_fixed_fill(state);
    }

    if (LDG_UNLIKELY(kind != LDG_INFLATE_KIND_DYNAMIC)) { return LDG_ERR_INVALID; }

    state->stage = INFLATE_STAGE_DYNAMIC_HDR;

    return LDG_ERR_AOK;
}

static uint32_t inflate_raw_len_rd(inflate_state_t *state)
{
    uint32_t res = 0;

    res = inflate_bit_reserve(state, LDG_INFLATE_RAW_LEN_BIT_CUNT);
    if (res != LDG_ERR_AOK) { return res; }

    state->rest = inflate_bit_get(state, LDG_INFLATE_RAW_LEN_BIT_CUNT);
    state->stage = INFLATE_STAGE_RAW_CK;

    return LDG_ERR_AOK;
}

static uint32_t inflate_raw_ck(inflate_state_t *state)
{
    uint32_t res = 0;

    res = inflate_bit_reserve(state, LDG_INFLATE_RAW_LEN_BIT_CUNT);
    if (res != LDG_ERR_AOK) { return res; }

    if (LDG_UNLIKELY((state->rest ^ LDG_INFLATE_RAW_LEN_MASK) != inflate_bit_get(state, LDG_INFLATE_RAW_LEN_BIT_CUNT))) { return LDG_ERR_INVALID; }

    state->stage = INFLATE_STAGE_RAW_CPY;

    return LDG_ERR_AOK;
}

static uint32_t inflate_raw_cpy(inflate_state_t *state)
{
    while (state->rest > 0)
    {
        if (state->dst_pos >= state->dst_cap) { return LDG_ERR_FULL; }

        if (state->src_pos >= state->src_len) { return LDG_ERR_AGAIN; }

        inflate_out_put(state, state->src[state->src_pos]);
        state->src_pos++;
        state->rest--;
    }

    state->stage = INFLATE_STAGE_HDR;
    if (state->final != 0) { state->stage = INFLATE_STAGE_COMPLETE; }

    return LDG_ERR_AOK;
}

static uint32_t inflate_dynamic_hdr_rd(inflate_state_t *state)
{
    uint32_t idx = 0;
    uint32_t res = 0;

    res = inflate_bit_reserve(state, LDG_INFLATE_DYNAMIC_HDR_BIT_CUNT);
    if (res != LDG_ERR_AOK) { return res; }

    state->len_sym_cunt = inflate_bit_get(state, LDG_INFLATE_LEN_CUNT_BIT_CUNT) + LDG_INFLATE_SYM_LEN_FIRST;
    state->dist_sym_cunt = inflate_bit_get(state, LDG_INFLATE_DIST_CUNT_BIT_CUNT);
    state->dist_sym_cunt++;
    state->dynamic_sym_cunt = inflate_bit_get(state, LDG_INFLATE_DYNAMIC_CUNT_BIT_CUNT) + LDG_INFLATE_DYNAMIC_CUNT_MIN;

    if (LDG_UNLIKELY(state->len_sym_cunt > LDG_INFLATE_LEN_SYM_MAX || state->dist_sym_cunt > LDG_INFLATE_DIST_SYM_MAX)) { return LDG_ERR_INVALID; }

    for (idx = 0; idx < LDG_INFLATE_DYNAMIC_SYM_MAX; idx++) { state->dynamic_code[idx] = 0; }

    state->idx = 0;
    state->stage = INFLATE_STAGE_DYNAMIC_LEN;

    return LDG_ERR_AOK;
}

static uint32_t inflate_dynamic_len_rd(inflate_state_t *state)
{
    uint32_t rest = 0;
    uint32_t slot = 0;
    uint32_t res = 0;

    while (state->idx < state->dynamic_sym_cunt)
    {
        res = inflate_bit_reserve(state, LDG_INFLATE_DYNAMIC_LEN_BIT_CUNT);
        if (res != LDG_ERR_AOK) { return res; }

        slot = inflate_dynamic_slot_get(state->idx);
        state->dynamic_code[slot] = (uint16_t)(inflate_bit_get(state, LDG_INFLATE_DYNAMIC_LEN_BIT_CUNT) << LDG_INFLATE_LEN_SHIFT);
        state->idx++;
    }

    res = inflate_code_fill(state->dynamic_cunt, state->dynamic_code, LDG_INFLATE_DYNAMIC_SYM_MAX, &rest);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(rest != 0)) { return LDG_ERR_INVALID; }

    state->idx = 0;
    state->code_len = 0;
    state->stage = INFLATE_STAGE_DYNAMIC_SYM;

    return LDG_ERR_AOK;
}

static uint32_t inflate_dynamic_run_rd(inflate_state_t *state, uint32_t sym, uint32_t len)
{
    uint32_t total = state->len_sym_cunt + state->dist_sym_cunt;
    uint32_t extra = LDG_INFLATE_RUN_ZERO_FULL_BIT_CUNT;
    uint32_t run = LDG_INFLATE_RUN_ZERO_FULL_MIN;
    uint32_t val = 0;
    uint32_t res = 0;

    if (sym == LDG_INFLATE_RUN_CPY)
    {
        extra = LDG_INFLATE_RUN_CPY_BIT_CUNT;
        run = LDG_INFLATE_RUN_MIN;
        val = state->code_len;
    }

    if (sym == LDG_INFLATE_RUN_ZERO)
    {
        extra = LDG_INFLATE_RUN_ZERO_BIT_CUNT;
        run = LDG_INFLATE_RUN_MIN;
    }

    if (LDG_UNLIKELY(sym == LDG_INFLATE_RUN_CPY && state->idx == 0)) { return LDG_ERR_INVALID; }

    res = inflate_bit_reserve(state, len + extra);
    if (res != LDG_ERR_AOK) { return res; }

    inflate_bit_consume(state, len);
    run += inflate_bit_get(state, extra);
    if (LDG_UNLIKELY(run > total - state->idx)) { return LDG_ERR_INVALID; }

    while (run > 0)
    {
        inflate_code_len_set(state, state->idx, val);
        state->idx++;
        run--;
    }

    return LDG_ERR_AOK;
}

static uint32_t inflate_dynamic_sym_rd(inflate_state_t *state)
{
    uint32_t total = state->len_sym_cunt + state->dist_sym_cunt;
    uint32_t sym = 0;
    uint32_t len = 0;
    uint32_t res = 0;

    while (state->idx < total)
    {
        res = inflate_sym_rd(state, state->dynamic_cunt, state->dynamic_code, &sym, &len);
        if (res != LDG_ERR_AOK) { return res; }

        if (sym >= LDG_INFLATE_RUN_CPY)
        {
            res = inflate_dynamic_run_rd(state, sym, len);
            if (res != LDG_ERR_AOK) { return res; }

            continue;
        }

        inflate_bit_consume(state, len);
        inflate_code_len_set(state, state->idx, sym);
        state->idx++;
    }

    state->stage = INFLATE_STAGE_LITERAL;

    return inflate_dynamic_fill(state);
}

static uint32_t inflate_literal_rd(inflate_state_t *state)
{
    uint32_t sym = 0;
    uint32_t len = 0;
    uint32_t res = 0;

    while (LDG_TRUTH_TRUE)
    {
        res = inflate_sym_rd(state, state->len_cunt, state->len_code, &sym, &len);
        if (res != LDG_ERR_AOK) { return res; }

        if (sym >= LDG_INFLATE_SYM_END) { break; }

        if (state->dst_pos >= state->dst_cap) { return LDG_ERR_FULL; }

        inflate_bit_consume(state, len);
        inflate_out_put(state, (uint8_t)sym);
    }

    inflate_bit_consume(state, len);
    if (sym == LDG_INFLATE_SYM_END)
    {
        state->stage = INFLATE_STAGE_HDR;
        if (state->final != 0) { state->stage = INFLATE_STAGE_COMPLETE; }

        return LDG_ERR_AOK;
    }

    sym -= LDG_INFLATE_SYM_LEN_FIRST;
    if (LDG_UNLIKELY(sym >= LDG_INFLATE_LEN_CODE_CUNT)) { return LDG_ERR_INVALID; }

    state->sym = sym;
    state->stage = INFLATE_STAGE_LEN_EXTRA;

    return LDG_ERR_AOK;
}

static uint32_t inflate_len_extra_rd(inflate_state_t *state)
{
    uint32_t base = 0;
    uint32_t extra = 0;
    uint32_t res = 0;

    inflate_len_get(state->sym, &base, &extra);

    res = inflate_bit_reserve(state, extra);
    if (res != LDG_ERR_AOK) { return res; }

    state->rest = base + inflate_bit_get(state, extra);
    state->stage = INFLATE_STAGE_DIST;

    return LDG_ERR_AOK;
}

static uint32_t inflate_dist_rd(inflate_state_t *state)
{
    uint32_t sym = 0;
    uint32_t len = 0;
    uint32_t res = 0;

    res = inflate_sym_rd(state, state->dist_cunt, state->dist_code, &sym, &len);
    if (res != LDG_ERR_AOK) { return res; }

    inflate_bit_consume(state, len);
    if (LDG_UNLIKELY(sym >= LDG_INFLATE_DIST_SYM_MAX)) { return LDG_ERR_INVALID; }

    state->sym = sym;
    state->stage = INFLATE_STAGE_DIST_EXTRA;

    return LDG_ERR_AOK;
}

static uint32_t inflate_dist_extra_rd(inflate_state_t *state)
{
    uint32_t base = 0;
    uint32_t extra = 0;
    uint32_t res = 0;

    inflate_dist_get(state->sym, &base, &extra);

    res = inflate_bit_reserve(state, extra);
    if (res != LDG_ERR_AOK) { return res; }

    state->dist = base + inflate_bit_get(state, extra);
    if (LDG_UNLIKELY(inflate_dist_ok_is(state, state->dist) != LDG_TRUTH_TRUE)) { return LDG_ERR_INVALID; }

    state->stage = INFLATE_STAGE_CPY;

    return LDG_ERR_AOK;
}

static uint32_t inflate_cpy(inflate_state_t *state)
{
    while (state->rest > 0)
    {
        if (state->dst_pos >= state->dst_cap) { return LDG_ERR_FULL; }

        inflate_out_put(state, inflate_win_get(state, state->dist));
        state->rest--;
    }

    state->stage = INFLATE_STAGE_LITERAL;

    return LDG_ERR_AOK;
}

static uint32_t inflate_run(inflate_state_t *state)
{
    uint32_t res = LDG_ERR_AOK;

    while (res == LDG_ERR_AOK && state->stage != INFLATE_STAGE_COMPLETE)
    {
        switch (state->stage)
        {
            case INFLATE_STAGE_HDR:
            {
                res = inflate_hdr_rd(state);
                break;
            }
            case INFLATE_STAGE_RAW_LEN:
            {
                res = inflate_raw_len_rd(state);
                break;
            }
            case INFLATE_STAGE_RAW_CK:
            {
                res = inflate_raw_ck(state);
                break;
            }
            case INFLATE_STAGE_RAW_CPY:
            {
                res = inflate_raw_cpy(state);
                break;
            }
            case INFLATE_STAGE_DYNAMIC_HDR:
            {
                res = inflate_dynamic_hdr_rd(state);
                break;
            }
            case INFLATE_STAGE_DYNAMIC_LEN:
            {
                res = inflate_dynamic_len_rd(state);
                break;
            }
            case INFLATE_STAGE_DYNAMIC_SYM:
            {
                res = inflate_dynamic_sym_rd(state);
                break;
            }
            case INFLATE_STAGE_LITERAL:
            {
                res = inflate_literal_rd(state);
                break;
            }
            case INFLATE_STAGE_LEN_EXTRA:
            {
                res = inflate_len_extra_rd(state);
                break;
            }
            case INFLATE_STAGE_DIST:
            {
                res = inflate_dist_rd(state);
                break;
            }
            case INFLATE_STAGE_DIST_EXTRA:
            {
                res = inflate_dist_extra_rd(state);
                break;
            }
            case INFLATE_STAGE_CPY:
            {
                res = inflate_cpy(state);
                break;
            }
            default:
            {
                res = LDG_ERR_INVALID;
                break;
            }
        }
    }

    return res;
}

uint32_t ldg_compress_inflate_ctx_rst(ldg_compress_inflate_ctx_t *ctx)
{
    uint32_t res = 0;

    if (LDG_UNLIKELY(!ctx)) { return LDG_ERR_FUNC_ARG_NULL; }

    res = ldg_mem_zero(&ctx->state, sizeof(inflate_state_t));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    ctx->state.win = ctx->win;

    return LDG_ERR_AOK;
}

uint32_t ldg_compress_inflate_ctx_create(ldg_mem_pool_t *pool, ldg_compress_inflate_ctx_t **out)
{
    void *mem = 0x0;
    uint32_t res = 0;
    uint8_t var = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;

    if (LDG_UNLIKELY(!pool)) { return LDG_ERR_FUNC_ARG_NULL; }

    var = ldg_mem_pool_var_is(pool);
    if (LDG_UNLIKELY(var == LDG_TRUTH_FALSE)) { return LDG_ERR_MEM_POOL_INVALID; }

    if (LDG_UNLIKELY(var != LDG_TRUTH_TRUE)) { return var; }

    res = ldg_mem_pool_alloc(pool, sizeof(ldg_compress_inflate_ctx_t), &mem);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_compress_inflate_ctx_rst(mem);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    *out = mem;

    return LDG_ERR_AOK;
}

uint32_t ldg_compress_inflate_ctx_uncreate(ldg_compress_inflate_ctx_t **ctx)
{
    if (LDG_UNLIKELY(!ctx || !*ctx)) { return LDG_ERR_FUNC_ARG_NULL; }

    *ctx = 0x0;

    return LDG_ERR_AOK;
}

uint64_t ldg_compress_inflate_ctx_pool_size_get(void)
{
    return sizeof(ldg_compress_inflate_ctx_t);
}

uint32_t ldg_compress_inflate_feed(ldg_compress_inflate_ctx_t *ctx, const uint8_t *src, uint64_t src_len, uint8_t *dst, uint64_t dst_cap, uint64_t *src_len_out, uint64_t *dst_len_out)
{
    inflate_state_t *state = 0x0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!src_len_out || !dst_len_out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *src_len_out = 0;
    *dst_len_out = 0;

    if (LDG_UNLIKELY(!ctx || (!src && src_len > 0) || (!dst && dst_cap > 0))) { return LDG_ERR_FUNC_ARG_NULL; }

    state = &ctx->state;
    if (LDG_UNLIKELY(state->stage == INFLATE_STAGE_COMPLETE)) { return LDG_ERR_EOF; }

    if (LDG_UNLIKELY(state->stage == INFLATE_STAGE_FAIL)) { return LDG_ERR_INVALID; }

    state->src = src;
    state->src_len = src_len;
    state->src_pos = 0;
    state->dst = dst;
    state->dst_cap = dst_cap;
    state->dst_pos = 0;

    res = inflate_run(state);
    if (LDG_UNLIKELY(res == LDG_ERR_INVALID)) { state->stage = INFLATE_STAGE_FAIL; }

    *src_len_out = state->src_pos;
    *dst_len_out = state->dst_pos;

    return res;
}

uint32_t ldg_compress_inflate(const uint8_t *src, uint64_t src_len, uint8_t *dst, uint64_t dst_cap, uint64_t *out)
{
    inflate_state_t state = LDG_STRUCT_ZERO_INIT;
    uint64_t idx = 0;
    uint32_t kind = 0;
    uint32_t flag = 0;
    uint32_t cksum = 0;
    uint32_t expect = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;

    if (LDG_UNLIKELY(!src || !dst)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(src_len < LDG_INFLATE_HDR_LEN + LDG_INFLATE_CKSUM_LEN)) { return LDG_ERR_INVALID; }

    kind = src[0];
    flag = src[1];
    if (LDG_UNLIKELY((kind & LDG_NIBBLE_MASK) != LDG_INFLATE_HDR_KIND_DEFLATE || (kind >> LDG_NIBBLE_BITS) > LDG_INFLATE_HDR_WIN_MAX)) { return LDG_ERR_INVALID; }

    if (LDG_UNLIKELY(((kind << LDG_BYTE_BITS) | flag) % LDG_INFLATE_HDR_CK_MOD != 0 || (flag & LDG_INFLATE_HDR_FLAG_MASK) != 0)) { return LDG_ERR_INVALID; }

    state.src = src + LDG_INFLATE_HDR_LEN;
    state.src_len = src_len - LDG_INFLATE_HDR_LEN - LDG_INFLATE_CKSUM_LEN;
    state.dst = dst;
    state.dst_cap = dst_cap;

    res = inflate_run(&state);
    if (LDG_UNLIKELY(res == LDG_ERR_FULL)) { return LDG_ERR_BOUNDS; }

    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return LDG_ERR_INVALID; }

    res = ldg_hash_adler32_compute(dst, state.dst_pos, &cksum);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    for (idx = src_len - LDG_INFLATE_CKSUM_LEN; idx < src_len; idx++) { expect = (expect << LDG_BYTE_BITS) | (uint32_t)src[idx]; }

    if (LDG_UNLIKELY(cksum != expect)) { return LDG_ERR_INVALID; }

    *out = state.dst_pos;

    return LDG_ERR_AOK;
}
