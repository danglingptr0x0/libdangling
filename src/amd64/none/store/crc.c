#include <stdint.h>

#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/arch/amd64/cpuid.h>
#include "../../../none/none/store/disk.h"

uint8_t ldg_store_disk_crc_hw_is(void)
{
    ldg_cpuid_feat_t feat = LDG_STRUCT_ZERO_INIT;
    uint32_t res = 0;

    res = ldg_cpuid_feat_get(&feat);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return (uint8_t)res; }

    if (feat.sse42) { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}

uint32_t ldg_store_disk_crc_get(uint8_t hw, uint32_t crc, const void *data, uint64_t len, uint32_t *out)
{
    if (LDG_UNLIKELY(!out || (!data && len))) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(hw != LDG_TRUTH_TRUE && hw != LDG_TRUTH_FALSE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (hw == LDG_TRUTH_TRUE)
    {
        *out = ldg_store_disk_crc_hw(crc, (const uint8_t *)data, len);

        return LDG_ERR_AOK;
    }

    return ldg_store_disk_crc_nibble_get(crc, data, len, out);
}
