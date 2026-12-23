#ifndef LDG_MATH_EXT_H
#define LDG_MATH_EXT_H

#include <stdint.h>
#include <dangling/core/macros.h>
#include <dangling/math/field.h>

#define LDG_MATH_EXT_DEGREE 2
#define LDG_MATH_EXT_NON_RESIDUE 0x0000000000000007ULL

typedef struct ldg_math_ext
{
    ldg_math_field_elem_t low;
    ldg_math_field_elem_t high;
} ldg_math_ext_t;

static inline ldg_math_ext_t ldg_math_ext_base_embed(ldg_math_field_elem_t src)
{
    ldg_math_ext_t out;

    out.low = ldg_math_field_reduce(src);
    out.high = LDG_MATH_FIELD_ADD_IDENT;

    return out;
}

static inline ldg_math_ext_t ldg_math_ext_add(ldg_math_ext_t lhs, ldg_math_ext_t rhs)
{
    ldg_math_ext_t out;

    out.low = ldg_math_field_add(lhs.low, rhs.low);
    out.high = ldg_math_field_add(lhs.high, rhs.high);

    return out;
}

static inline ldg_math_ext_t ldg_math_ext_sub(ldg_math_ext_t lhs, ldg_math_ext_t rhs)
{
    ldg_math_ext_t out;

    out.low = ldg_math_field_sub(lhs.low, rhs.low);
    out.high = ldg_math_field_sub(lhs.high, rhs.high);

    return out;
}

static inline ldg_math_ext_t ldg_math_ext_neg(ldg_math_ext_t src)
{
    ldg_math_ext_t out;

    out.low = ldg_math_field_neg(src.low);
    out.high = ldg_math_field_neg(src.high);

    return out;
}

static inline ldg_math_ext_t ldg_math_ext_mul(ldg_math_ext_t lhs, ldg_math_ext_t rhs)
{
    ldg_math_ext_t out;
    ldg_math_field_elem_t cross_low = 0;
    ldg_math_field_elem_t cross_high = 0;

    cross_low = ldg_math_field_mul(lhs.high, rhs.high);
    cross_high = ldg_math_field_add(ldg_math_field_mul(lhs.low, rhs.high), ldg_math_field_mul(lhs.high, rhs.low));

    out.low = ldg_math_field_add(ldg_math_field_mul(lhs.low, rhs.low), ldg_math_field_mul(LDG_MATH_EXT_NON_RESIDUE, cross_low));
    out.high = cross_high;

    return out;
}

static inline ldg_math_ext_t ldg_math_ext_scale(ldg_math_ext_t src, ldg_math_field_elem_t factor)
{
    ldg_math_ext_t out;
    ldg_math_field_elem_t canonical = 0;

    canonical = ldg_math_field_reduce(factor);
    out.low = ldg_math_field_mul(src.low, canonical);
    out.high = ldg_math_field_mul(src.high, canonical);

    return out;
}

static inline ldg_math_ext_t ldg_math_ext_square(ldg_math_ext_t src)
{
    return ldg_math_ext_mul(src, src);
}

static inline uint8_t ldg_math_ext_zero_is(ldg_math_ext_t src)
{
    if (src.low == LDG_MATH_FIELD_ADD_IDENT && src.high == LDG_MATH_FIELD_ADD_IDENT) { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}

static inline uint8_t ldg_math_ext_eq_is(ldg_math_ext_t lhs, ldg_math_ext_t rhs)
{
    if (lhs.low == rhs.low && lhs.high == rhs.high) { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}

LDG_EXPORT uint32_t ldg_math_ext_norm_get(ldg_math_ext_t src, ldg_math_field_elem_t *out);
LDG_EXPORT uint32_t ldg_math_ext_invert_get(ldg_math_ext_t src, ldg_math_ext_t *out);
LDG_EXPORT uint32_t ldg_math_ext_pwr_get(ldg_math_ext_t base, uint64_t exp, ldg_math_ext_t *out);
LDG_EXPORT uint32_t ldg_math_ext_non_residue_ck(void);
LDG_EXPORT uint32_t ldg_math_ext_batch_invert(const ldg_math_ext_t *src, uint64_t cunt, ldg_math_ext_t *buff, ldg_math_ext_t *out);

#endif
