#ifndef LDG_ARCH_DANGCSA_ATOMIC_H
#define LDG_ARCH_DANGCSA_ATOMIC_H

#include <stdint.h>
#include <dangling/core/macros.h>

LDG_EXPORT uint8_t ldg_atomic_uint8_ld_get(const volatile uint8_t *obj);
LDG_EXPORT void ldg_atomic_uint8_st_set(volatile uint8_t *obj, uint8_t val);
LDG_EXPORT uint8_t ldg_atomic_uint8_cas_is(volatile uint8_t *obj, uint8_t *expected, uint8_t desired);
LDG_EXPORT uint8_t ldg_atomic_uint8_add_get(volatile uint8_t *obj, uint8_t val);
LDG_EXPORT uint8_t ldg_atomic_uint8_sub_get(volatile uint8_t *obj, uint8_t val);

LDG_EXPORT uint32_t ldg_atomic_uint32_ld_get(const volatile uint32_t *obj);
LDG_EXPORT void ldg_atomic_uint32_st_set(volatile uint32_t *obj, uint32_t val);
LDG_EXPORT uint8_t ldg_atomic_uint32_cas_is(volatile uint32_t *obj, uint32_t *expected, uint32_t desired);
LDG_EXPORT uint32_t ldg_atomic_uint32_add_get(volatile uint32_t *obj, uint32_t val);
LDG_EXPORT uint32_t ldg_atomic_uint32_sub_get(volatile uint32_t *obj, uint32_t val);

LDG_EXPORT uint64_t ldg_atomic_uint64_ld_get(const volatile uint64_t *obj);
LDG_EXPORT void ldg_atomic_uint64_st_set(volatile uint64_t *obj, uint64_t val);
LDG_EXPORT uint8_t ldg_atomic_uint64_cas_is(volatile uint64_t *obj, uint64_t *expected, uint64_t desired);
LDG_EXPORT uint64_t ldg_atomic_uint64_add_get(volatile uint64_t *obj, uint64_t val);
LDG_EXPORT uint64_t ldg_atomic_uint64_sub_get(volatile uint64_t *obj, uint64_t val);

LDG_EXPORT uintptr_t ldg_atomic_uintptr_ld_get(const volatile uintptr_t *obj);
LDG_EXPORT void ldg_atomic_uintptr_st_set(volatile uintptr_t *obj, uintptr_t val);
LDG_EXPORT uint8_t ldg_atomic_uintptr_cas_is(volatile uintptr_t *obj, uintptr_t *expected, uintptr_t desired);

#endif
