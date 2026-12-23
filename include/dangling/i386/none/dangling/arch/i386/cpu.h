#ifndef LDG_ARCH_I386_CPU_H
#define LDG_ARCH_I386_CPU_H

#include <stdint.h>
#include <dangling/core/macros.h>
#include <dangling/core/bits.h>

#define LDG_CPU_CR0_PG LDG_BIT(31)
#define LDG_CPU_CR4_PSE LDG_BIT(4)
#define LDG_CPU_CR4_PAE LDG_BIT(5)

LDG_EXPORT uint32_t ldg_cpu_cr0_get(uint32_t *out);
LDG_EXPORT uint32_t ldg_cpu_cr3_get(uint32_t *out);
LDG_EXPORT uint32_t ldg_cpu_cr4_get(uint32_t *out);

#endif
