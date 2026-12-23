#ifndef LDG_ARCH_AMD64_PREFETCH_H
#define LDG_ARCH_AMD64_PREFETCH_H

#include <dangling/core/macros.h>

LDG_EXPORT void ldg_prefetch_cache(const void *addr);
LDG_EXPORT void ldg_prefetch_stream(const void *addr);

#endif
