#ifndef LDG_ARCH_DANGCSA_FENCE_H
#define LDG_ARCH_DANGCSA_FENCE_H

#include <dangling/core/macros.h>

LDG_EXPORT void ldg_fence_ret(void);
LDG_EXPORT void ldg_fence_full(void);
LDG_EXPORT void ldg_fence_st(void);
LDG_EXPORT void ldg_fence_ld(void);

#endif
