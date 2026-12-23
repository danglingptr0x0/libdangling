#include <stdint.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/math/field.h>

#define LDG_MATH_FIELD_INVERT_EXP 0xFFFFFFFEFFFFFFFFULL
#define LDG_MATH_FIELD_BIT_ADVANCE 1
#define LDG_MATH_FIELD_PREV_OFF 1

static ldg_math_field_elem_t field_wide_reduce(uint64_t high, uint64_t low)
{
    uint64_t high_high = 0;
    uint64_t high_low = 0;
    uint64_t fold_low = 0;
    uint64_t fold_high = 0;

    high_high = high >> LDG_MATH_FIELD_LIMB_SHIFT;
    high_low = high & LDG_MATH_FIELD_LIMB_MASK;

    fold_low = low - high_high;

    if (high_high > low) { fold_low -= LDG_MATH_FIELD_OVERFLOW_FOLD; }

    fold_high = high_low * LDG_MATH_FIELD_OVERFLOW_FOLD;

    return ldg_math_field_add(ldg_math_field_reduce(fold_low), ldg_math_field_reduce(fold_high));
}

ldg_math_field_elem_t ldg_math_field_mul(ldg_math_field_elem_t lhs, ldg_math_field_elem_t rhs)
{
    uint64_t lhs_low = 0;
    uint64_t lhs_high = 0;
    uint64_t rhs_low = 0;
    uint64_t rhs_high = 0;
    uint64_t product_ll = 0;
    uint64_t product_lh = 0;
    uint64_t product_hl = 0;
    uint64_t product_hh = 0;
    uint64_t mid = 0;
    uint64_t wide_low = 0;
    uint64_t wide_high = 0;

    lhs_low = lhs & LDG_MATH_FIELD_LIMB_MASK;
    lhs_high = lhs >> LDG_MATH_FIELD_LIMB_SHIFT;
    rhs_low = rhs & LDG_MATH_FIELD_LIMB_MASK;
    rhs_high = rhs >> LDG_MATH_FIELD_LIMB_SHIFT;

    product_ll = lhs_low * rhs_low;
    product_lh = lhs_low * rhs_high;
    product_hl = lhs_high * rhs_low;
    product_hh = lhs_high * rhs_high;

    mid = (product_ll >> LDG_MATH_FIELD_LIMB_SHIFT) + (product_lh & LDG_MATH_FIELD_LIMB_MASK) + (product_hl & LDG_MATH_FIELD_LIMB_MASK);

    wide_low = (product_ll & LDG_MATH_FIELD_LIMB_MASK) | (mid << LDG_MATH_FIELD_LIMB_SHIFT);
    wide_high = product_hh + (product_lh >> LDG_MATH_FIELD_LIMB_SHIFT) + (product_hl >> LDG_MATH_FIELD_LIMB_SHIFT) + (mid >> LDG_MATH_FIELD_LIMB_SHIFT);

    return field_wide_reduce(wide_high, wide_low);
}

ldg_math_field_elem_t ldg_math_field_pwr_get(ldg_math_field_elem_t base, uint64_t exp)
{
    ldg_math_field_elem_t acc = LDG_MATH_FIELD_MUL_IDENT;
    ldg_math_field_elem_t curr = 0;
    uint64_t bit_walk = 0;

    curr = ldg_math_field_reduce(base);
    bit_walk = exp;

    while (bit_walk != 0)
    {
        if ((bit_walk & LDG_MATH_FIELD_LSB_MASK) != 0) { acc = ldg_math_field_mul(acc, curr); }

        curr = ldg_math_field_mul(curr, curr);
        bit_walk >>= LDG_MATH_FIELD_BIT_ADVANCE;
    }

    return acc;
}

uint32_t ldg_math_field_invert_get(ldg_math_field_elem_t src, ldg_math_field_elem_t *out)
{
    ldg_math_field_elem_t canonical = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;
    canonical = ldg_math_field_reduce(src);

    if (LDG_UNLIKELY(canonical == LDG_MATH_FIELD_ADD_IDENT)) { return LDG_ERR_FUNC_ARG_INVALID; }

    *out = ldg_math_field_pwr_get(canonical, LDG_MATH_FIELD_INVERT_EXP);

    return LDG_ERR_AOK;
}

uint32_t ldg_math_field_batch_invert(const ldg_math_field_elem_t *src, uint64_t cunt, ldg_math_field_elem_t *buff, ldg_math_field_elem_t *out)
{
    uint64_t idx = 0;
    uint32_t ret = LDG_ERR_AOK;
    ldg_math_field_elem_t running = 0;
    ldg_math_field_elem_t inverted = 0;

    if (LDG_UNLIKELY(!src || !buff || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(cunt == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    for (idx = 0; idx < cunt; idx++) { if (LDG_UNLIKELY(ldg_math_field_reduce(src[idx]) == LDG_MATH_FIELD_ADD_IDENT)) { return LDG_ERR_FUNC_ARG_INVALID; } }

    running = ldg_math_field_reduce(src[0]);
    buff[0] = running;

    for (idx = 1; idx < cunt; idx++)
    {
        running = ldg_math_field_mul(running, src[idx]);
        buff[idx] = running;
    }

    ret = ldg_math_field_invert_get(running, &inverted);

    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    idx = cunt - LDG_MATH_FIELD_PREV_OFF;

    while (idx > 0)
    {
        out[idx] = ldg_math_field_mul(inverted, buff[idx - LDG_MATH_FIELD_PREV_OFF]);
        inverted = ldg_math_field_mul(inverted, src[idx]);
        idx--;
    }

    out[0] = inverted;

    return LDG_ERR_AOK;
}

uint32_t ldg_math_field_root_get(uint32_t log_cunt, ldg_math_field_elem_t *out)
{
    uint64_t exp = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;

    if (LDG_UNLIKELY(log_cunt > LDG_MATH_FIELD_TWO_ADICITY)) { return LDG_ERR_FUNC_ARG_INVALID; }

    exp = LDG_MATH_FIELD_ODD_ORDER << (LDG_MATH_FIELD_TWO_ADICITY - log_cunt);
    *out = ldg_math_field_pwr_get(LDG_MATH_FIELD_GENERATOR, exp);

    return LDG_ERR_AOK;
}

uint32_t ldg_math_field_root_order_ck(ldg_math_field_elem_t root, uint32_t log_cunt)
{
    ldg_math_field_elem_t acc = 0;
    ldg_math_field_elem_t prev = 0;
    uint32_t idx = 0;

    if (LDG_UNLIKELY(log_cunt > LDG_MATH_FIELD_TWO_ADICITY)) { return LDG_ERR_FUNC_ARG_INVALID; }

    acc = ldg_math_field_reduce(root);

    if (LDG_UNLIKELY(acc == LDG_MATH_FIELD_ADD_IDENT)) { return LDG_ERR_INVALID; }

    for (idx = 0; idx < log_cunt; idx++)
    {
        prev = acc;
        acc = ldg_math_field_mul(acc, acc);
    }

    if (LDG_UNLIKELY(acc != LDG_MATH_FIELD_MUL_IDENT)) { return LDG_ERR_INVALID; }

    if (log_cunt > 0) { if (LDG_UNLIKELY(prev != ldg_math_field_neg(LDG_MATH_FIELD_MUL_IDENT))) { return LDG_ERR_INVALID; } }

    return LDG_ERR_AOK;
}

uint8_t ldg_math_field_canonical_is(uint64_t val)
{
    if (val < LDG_MATH_FIELD_MODULUS) { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}
