#ifndef LDG_MATH_VEC_H
#define LDG_MATH_VEC_H

#include <stdint.h>

#include <dangling/core/macros.h>
#include <dangling/math/math.h>

static inline uint32_t ldg_math_vec_zero(double *vec, uint64_t len)
{
    uint64_t idx = 0;

    if (LDG_UNLIKELY(!vec)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(len == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    for (idx = 0; idx < len; idx++) { vec[idx] = 0.0; }

    return LDG_ERR_AOK;
}

static inline uint32_t ldg_math_vec_set(double *vec, double val, uint64_t len)
{
    uint64_t idx = 0;

    if (LDG_UNLIKELY(!vec)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(len == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    for (idx = 0; idx < len; idx++) { vec[idx] = val; }

    return LDG_ERR_AOK;
}

static inline uint32_t ldg_math_vec_cpy(double *dst, const double *src, uint64_t len)
{
    uint64_t idx = 0;

    if (LDG_UNLIKELY(!dst || !src)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(len == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    for (idx = 0; idx < len; idx++) { dst[idx] = src[idx]; }

    return LDG_ERR_AOK;
}

static inline uint32_t ldg_math_vec_scale(double *vec, double scalar, uint64_t len)
{
    uint64_t idx = 0;

    if (LDG_UNLIKELY(!vec)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(len == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    for (idx = 0; idx < len; idx++) { vec[idx] *= scalar; }

    return LDG_ERR_AOK;
}

static inline uint32_t ldg_math_vec_axpy(double *dst, const double *src, double alpha, uint64_t len)
{
    uint64_t idx = 0;

    if (LDG_UNLIKELY(!dst || !src)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(len == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    for (idx = 0; idx < len; idx++) { dst[idx] += alpha * src[idx]; }

    return LDG_ERR_AOK;
}

static inline uint32_t ldg_math_vec_sub(double *out, const double *lhs, const double *rhs, uint64_t len)
{
    uint64_t idx = 0;

    if (LDG_UNLIKELY(!out || !lhs || !rhs)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(len == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    for (idx = 0; idx < len; idx++) { out[idx] = lhs[idx] - rhs[idx]; }

    return LDG_ERR_AOK;
}

static inline uint32_t ldg_math_vec_mul_elem(double *out, const double *lhs, const double *rhs, uint64_t len)
{
    uint64_t idx = 0;

    if (LDG_UNLIKELY(!out || !lhs || !rhs)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(len == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    for (idx = 0; idx < len; idx++) { out[idx] = lhs[idx] * rhs[idx]; }

    return LDG_ERR_AOK;
}

static inline uint32_t ldg_math_vec_dot_get(const double *lhs, const double *rhs, uint64_t len, double *out)
{
    uint64_t idx = 0;
    double acc = 0.0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0.0;
    if (LDG_UNLIKELY(!lhs || !rhs)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(len == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    for (idx = 0; idx < len; idx++) { acc += lhs[idx] * rhs[idx]; }

    *out = acc;

    return LDG_ERR_AOK;
}

static inline uint32_t ldg_math_vec_norm1_get(const double *vec, uint64_t len, double *out)
{
    uint64_t idx = 0;
    double acc = 0.0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0.0;
    if (LDG_UNLIKELY(!vec)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(len == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    for (idx = 0; idx < len; idx++) { acc += ldg_math_absolute_get(vec[idx]); }

    *out = acc;

    return LDG_ERR_AOK;
}

static inline uint32_t ldg_math_vec_norm2_get(const double *vec, uint64_t len, double *out)
{
    uint64_t idx = 0;
    double scale = 0.0;
    double sum_square = 0.0;
    double absolute_val = 0.0;
    double ratio = 0.0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0.0;
    if (LDG_UNLIKELY(!vec)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(len == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    sum_square = 1.0;

    for (idx = 0; idx < len; idx++)
    {
        absolute_val = ldg_math_absolute_get(vec[idx]);
        if (absolute_val > 0.0)
        {
            if (scale < absolute_val)
            {
                ratio = scale / absolute_val;
                sum_square = 1.0 + sum_square * ratio * ratio;
                scale = absolute_val;
            }
            else
            {
                ratio = absolute_val / scale;
                sum_square = sum_square + ratio * ratio;
            }
        }
    }

    *out = scale * ldg_math_sqrt_get(sum_square);

    return LDG_ERR_AOK;
}

static inline uint32_t ldg_math_vec_norm_inf_get(const double *vec, uint64_t len, double *out)
{
    uint64_t idx = 0;
    double max_absolute = 0.0;
    double absolute_val = 0.0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0.0;
    if (LDG_UNLIKELY(!vec)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(len == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    for (idx = 0; idx < len; idx++)
    {
        absolute_val = ldg_math_absolute_get(vec[idx]);
        if (absolute_val > max_absolute) { max_absolute = absolute_val; }
    }

    *out = max_absolute;

    return LDG_ERR_AOK;
}

#endif
