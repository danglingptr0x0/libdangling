#include <stdint.h>

#define LDG_SYS_MACHINE_LEAF_FEATURE 1
#define LDG_SYS_MACHINE_LEAF_EXT_FEATURE 7
#define LDG_SYS_MACHINE_LEAF_HYPERVISOR 0x40000000U
#define LDG_SYS_MACHINE_SUBLEAF_NONE 0
#define LDG_SYS_MACHINE_HYPERVISOR_BIT 31
#define LDG_SYS_MACHINE_HASH_BIT 29
#define LDG_SYS_MACHINE_CACHE_LN_SHIFT 8
#define LDG_SYS_MACHINE_CACHE_LN_MASK 0xFFU
#define LDG_SYS_MACHINE_CACHE_LN_SCALE 8
#define LDG_SYS_MACHINE_REG_WIDTH 4
#define LDG_SYS_MACHINE_HYPERVISOR_VENDOR_LEN 12
#define LDG_SYS_MACHINE_CPU_FIRST 0
#define LDG_SYS_MACHINE_SIG_FIELD_MASK 0xFU
#define LDG_SYS_MACHINE_SIG_MODEL_SHIFT 4
#define LDG_SYS_MACHINE_SIG_LINEAGE_SHIFT 8
#define LDG_SYS_MACHINE_SIG_EXT_MODEL_SHIFT 16
#define LDG_SYS_MACHINE_SIG_EXT_LINEAGE_SHIFT 20
#define LDG_SYS_MACHINE_SIG_EXT_LINEAGE_MASK 0xFFU
#define LDG_SYS_MACHINE_LINEAGE_EXT 0xFU
#define LDG_SYS_MACHINE_LINEAGE_P6 6U

#include <dangling/sys/machine.h>
#include <dangling/sys/info.h>
#include <dangling/arch/amd64/cpuid.h>
#include <dangling/mem/cpy.h>
#include <dangling/mem/secure.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/core/bits.h>
#include <dangling/str/str.h>

static uint64_t sys_machine_feature_get(void)
{
    ldg_cpuid_feat_t feat = LDG_STRUCT_ZERO_INIT;
    ldg_cpuid_regs_t regs = LDG_STRUCT_ZERO_INIT;
    uint64_t feature = 0;

    if (ldg_cpuid_feat_get(&feat) != LDG_ERR_AOK) { return feature; }

    if (feat.sse2) { feature |= LDG_SYS_MACHINE_CPU_FEATURE_VEC128; }

    if (feat.avx) { feature |= LDG_SYS_MACHINE_CPU_FEATURE_VEC256; }

    if (feat.avx512f) { feature |= LDG_SYS_MACHINE_CPU_FEATURE_VEC512; }

    if (feat.fma) { feature |= LDG_SYS_MACHINE_CPU_FEATURE_MUL_ADD; }

    if (feat.aes) { feature |= LDG_SYS_MACHINE_CPU_FEATURE_ENC_BLK; }

    if (feat.pclmul) { feature |= LDG_SYS_MACHINE_CPU_FEATURE_CARRYLESS_MUL; }

    if (feat.sse42) { feature |= LDG_SYS_MACHINE_CPU_FEATURE_CRC; }

    if (feat.rdrand) { feature |= LDG_SYS_MACHINE_CPU_FEATURE_RAND; }

    if (feat.pop_cunt) { feature |= LDG_SYS_MACHINE_CPU_FEATURE_POP_CUNT; }

    if (ldg_cpuid_max_leaf_get() >= LDG_SYS_MACHINE_LEAF_EXT_FEATURE && ldg_cpuid(LDG_SYS_MACHINE_LEAF_EXT_FEATURE, LDG_SYS_MACHINE_SUBLEAF_NONE, &regs) == LDG_ERR_AOK) { if ((regs.ebx & LDG_BIT(LDG_SYS_MACHINE_HASH_BIT)) != 0) { feature |= LDG_SYS_MACHINE_CPU_FEATURE_HASH; } }

    return feature;
}

static uint64_t sys_machine_cache_ln_width_get(void)
{
    ldg_cpuid_regs_t regs = LDG_STRUCT_ZERO_INIT;
    uint64_t width = 0;

    if (ldg_cpuid(LDG_SYS_MACHINE_LEAF_FEATURE, LDG_SYS_MACHINE_SUBLEAF_NONE, &regs) != LDG_ERR_AOK) { return UINT64_MAX; }

    width = (uint64_t)((regs.ebx >> LDG_SYS_MACHINE_CACHE_LN_SHIFT) & LDG_SYS_MACHINE_CACHE_LN_MASK) * LDG_SYS_MACHINE_CACHE_LN_SCALE;
    if (width == 0) { return UINT64_MAX; }

    return width;
}

static uint32_t sys_machine_hypervisor_rd(ldg_sys_machine_cpu_t *out)
{
    ldg_cpuid_regs_t regs = LDG_STRUCT_ZERO_INIT;
    uint32_t ret = 0;

    out->hypervisor = LDG_TRUTH_INDETERMINATE;

    ret = ldg_cpuid(LDG_SYS_MACHINE_LEAF_FEATURE, LDG_SYS_MACHINE_SUBLEAF_NONE, &regs);
    if (ret != LDG_ERR_AOK) { return ret; }

    if ((regs.ecx & LDG_BIT(LDG_SYS_MACHINE_HYPERVISOR_BIT)) == 0)
    {
        out->hypervisor = LDG_TRUTH_FALSE;
        return LDG_ERR_AOK;
    }

    out->hypervisor = LDG_TRUTH_TRUE;

    ret = ldg_cpuid(LDG_SYS_MACHINE_LEAF_HYPERVISOR, LDG_SYS_MACHINE_SUBLEAF_NONE, &regs);
    if (ret != LDG_ERR_AOK) { return ret; }

    ret = ldg_mem_cpy(&out->hypervisor_vendor[0], &regs.ebx, LDG_SYS_MACHINE_REG_WIDTH);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_mem_cpy(&out->hypervisor_vendor[LDG_SYS_MACHINE_REG_WIDTH], &regs.ecx, LDG_SYS_MACHINE_REG_WIDTH);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_mem_cpy(&out->hypervisor_vendor[LDG_SYS_MACHINE_REG_WIDTH + LDG_SYS_MACHINE_REG_WIDTH], &regs.edx, LDG_SYS_MACHINE_REG_WIDTH);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    out->hypervisor_vendor[LDG_SYS_MACHINE_HYPERVISOR_VENDOR_LEN] = LDG_STR_TERM;

    return LDG_ERR_AOK;
}

static uint32_t sys_machine_core_cunt_get(uint32_t logical_cunt)
{
    ldg_cpuid_topology_t topology = LDG_STRUCT_ZERO_INIT;
    uint32_t idx = 0;

    if (logical_cunt == UINT32_MAX) { return UINT32_MAX; }

    if (ldg_cpuid_topology_get(&topology) != LDG_ERR_AOK) { return UINT32_MAX; }

    for (idx = 0; idx < topology.lvl_cunt && idx < LDG_CPUID_TOPOLOGY_LVL_MAX; idx++) { if (topology.lvl[idx].kind == LDG_CPUID_TOPOLOGY_KIND_SMT && topology.lvl[idx].logical_cunt != 0) { return logical_cunt / topology.lvl[idx].logical_cunt; } }

    return logical_cunt;
}

static void sys_machine_sig_rd(ldg_sys_machine_cpu_t *out)
{
    ldg_cpuid_regs_t regs = LDG_STRUCT_ZERO_INIT;
    uint32_t lineage = 0;
    uint32_t model = 0;

    out->lineage = UINT32_MAX;
    out->model = UINT32_MAX;
    out->stepping = UINT32_MAX;

    if (ldg_cpuid(LDG_SYS_MACHINE_LEAF_FEATURE, LDG_SYS_MACHINE_SUBLEAF_NONE, &regs) != LDG_ERR_AOK) { return; }

    lineage = (regs.eax >> LDG_SYS_MACHINE_SIG_LINEAGE_SHIFT) & LDG_SYS_MACHINE_SIG_FIELD_MASK;
    model = (regs.eax >> LDG_SYS_MACHINE_SIG_MODEL_SHIFT) & LDG_SYS_MACHINE_SIG_FIELD_MASK;

    if (lineage == LDG_SYS_MACHINE_LINEAGE_EXT || lineage == LDG_SYS_MACHINE_LINEAGE_P6) { model |= ((regs.eax >> LDG_SYS_MACHINE_SIG_EXT_MODEL_SHIFT) & LDG_SYS_MACHINE_SIG_FIELD_MASK) << LDG_SYS_MACHINE_SIG_MODEL_SHIFT; }

    if (lineage == LDG_SYS_MACHINE_LINEAGE_EXT) { lineage += (regs.eax >> LDG_SYS_MACHINE_SIG_EXT_LINEAGE_SHIFT) & LDG_SYS_MACHINE_SIG_EXT_LINEAGE_MASK; }

    out->lineage = lineage;
    out->model = model;
    out->stepping = regs.eax & LDG_SYS_MACHINE_SIG_FIELD_MASK;
}

static uint64_t sys_machine_cache_width_get(uint32_t lvl)
{
    uint64_t width = 0;

    if (ldg_sys_cpu_cache_width_get(LDG_SYS_MACHINE_CPU_FIRST, lvl, &width) != LDG_ERR_AOK) { return UINT64_MAX; }

    return width;
}

uint32_t ldg_sys_machine_cpu_get(ldg_sys_machine_cpu_t *out)
{
    ldg_cpuid_freq_t freq = LDG_STRUCT_ZERO_INIT;
    ldg_cpuid_feat_t feat = LDG_STRUCT_ZERO_INIT;
    char vendor[LDG_CPUID_VENDOR_LEN + LDG_STR_TERM_SIZE] = LDG_ARR_ZERO_INIT;
    char brand[LDG_CPUID_BRAND_LEN + LDG_STR_TERM_SIZE] = LDG_ARR_ZERO_INIT;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_mem_secure_zero(out, (uint64_t)sizeof(ldg_sys_machine_cpu_t));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    out->arch = LDG_SYS_MACHINE_ARCH_AMD64;
    out->tsc_freq = UINT64_MAX;
    out->tsc_invariant = LDG_TRUTH_INDETERMINATE;

    if (ldg_cpuid_vendor_get(vendor) == LDG_ERR_AOK)
    {
        ret = ldg_str_rbrcpy(out->vendor, vendor, LDG_SYS_MACHINE_TXT_MAX);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
    }

    if (ldg_cpuid_brand_get(brand) == LDG_ERR_AOK)
    {
        ret = ldg_str_rbrcpy(out->brand, brand, LDG_SYS_MACHINE_TXT_MAX);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
    }

    if (ldg_sys_cpu_cunt_get(&out->logical_cunt) != LDG_ERR_AOK) { out->logical_cunt = UINT32_MAX; }

    out->core_cunt = sys_machine_core_cunt_get(out->logical_cunt);
    sys_machine_sig_rd(out);
    out->feature = sys_machine_feature_get();
    out->cache_l1_width = sys_machine_cache_width_get(LDG_SYS_CPU_CACHE_L1);
    out->cache_l2_width = sys_machine_cache_width_get(LDG_SYS_CPU_CACHE_L2);
    out->cache_l3_width = sys_machine_cache_width_get(LDG_SYS_CPU_CACHE_L3);
    out->cache_ln_width = sys_machine_cache_ln_width_get();

    if (ldg_cpuid_feat_get(&feat) == LDG_ERR_AOK) { out->tsc_invariant = feat.invariant_tsc ? LDG_TRUTH_TRUE : LDG_TRUTH_FALSE; }

    if (ldg_cpuid_freq_get(&freq) == LDG_ERR_AOK && freq.tsc_hz != 0) { out->tsc_freq = freq.tsc_hz; }

    if (sys_machine_hypervisor_rd(out) != LDG_ERR_AOK) { out->hypervisor_vendor[0] = LDG_STR_TERM; }

    return LDG_ERR_AOK;
}
