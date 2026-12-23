#ifndef LDG_ARCH_I386_CPUID_H
#define LDG_ARCH_I386_CPUID_H

#include <stdint.h>
#include <dangling/core/macros.h>
#include <dangling/core/bits.h>

#define LDG_CPUID_EFLAGS_AC LDG_BIT(18)
#define LDG_CPUID_EFLAGS_ID LDG_BIT(21)

typedef struct ldg_cpuid_regs
{
    uint32_t eax;
    uint32_t ebx;
    uint32_t ecx;
    uint32_t edx;
} ldg_cpuid_regs_t;

LDG_EXPORT uint32_t ldg_cpuid(uint32_t leaf, uint32_t subleaf, ldg_cpuid_regs_t *regs);
LDG_EXPORT uint32_t ldg_cpuid_eflags_probe(uint32_t *out);

#endif
