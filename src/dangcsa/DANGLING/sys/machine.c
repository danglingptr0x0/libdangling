#include <stdint.h>

#define LDG_SYS_MACHINE_ORDER_PROBE 0x0102U
#define LDG_SYS_MACHINE_ORDER_LOW_BYTE 0x02U

#include <dangling/sys/machine.h>
#include <dangling/sys/handover.h>
#include <dangling/time/time.h>
#include <dangling/mem/secure.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/core/bits.h>

static ldg_sys_machine_byte_order_t sys_machine_byte_order_get(void)
{
    uint16_t probe = LDG_SYS_MACHINE_ORDER_PROBE;
    const uint8_t *first = (const uint8_t *)(const void *)&probe;

    if (*first == LDG_SYS_MACHINE_ORDER_LOW_BYTE) { return LDG_SYS_MACHINE_BYTE_ORDER_LITTLE; }

    return LDG_SYS_MACHINE_BYTE_ORDER_BIG;
}

uint32_t ldg_sys_machine_cpu_get(ldg_sys_machine_cpu_t *out)
{
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_mem_secure_zero(out, (uint64_t)sizeof(ldg_sys_machine_cpu_t));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    out->arch = LDG_SYS_MACHINE_ARCH_DANGCSA;
    out->tsc_freq = UINT64_MAX;
    out->cache_l1_width = UINT64_MAX;
    out->cache_l2_width = UINT64_MAX;
    out->cache_l3_width = UINT64_MAX;
    out->cache_ln_width = UINT64_MAX;
    out->logical_cunt = UINT32_MAX;
    out->core_cunt = UINT32_MAX;
    out->lineage = UINT32_MAX;
    out->model = UINT32_MAX;
    out->stepping = UINT32_MAX;
    out->tsc_invariant = LDG_TRUTH_INDETERMINATE;
    out->hypervisor = LDG_TRUTH_INDETERMINATE;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_machine_get(ldg_sys_machine_t *out)
{
    void *kernel = 0x0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_mem_secure_zero(out, (uint64_t)sizeof(ldg_sys_machine_t));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_sys_machine_cpu_get(&out->cpu);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    out->mem.total = UINT64_MAX;
    out->mem.avail = UINT64_MAX;
    out->mem.page_size = UINT64_MAX;
    out->mem.page_huge_size = UINT64_MAX;
    out->layer.kind = (ldg_sys_kernel_get(&kernel) == LDG_ERR_AOK && kernel) ? LDG_SYS_MACHINE_LAYER_KERNEL : LDG_SYS_MACHINE_LAYER_BARE;
    out->layer.container = LDG_TRUTH_FALSE;
    out->io.serial_cunt = UINT32_MAX;
    out->io.hid_cunt = UINT32_MAX;
    out->io.midi_in_cunt = UINT32_MAX;
    out->io.midi_out_cunt = UINT32_MAX;
    out->io.kb_cunt = UINT32_MAX;
    out->io.net_interface_cunt = UINT32_MAX;
    out->time.epoch = ldg_time_epoch_ns_get();
    out->time.uptime = UINT64_MAX;
    out->time.boot_epoch = UINT64_MAX;
    out->time.utc_offset = UINT64_MAX;

    if (ldg_time_monotonic_ns_get(&out->time.monotonic) != LDG_ERR_AOK) { out->time.monotonic = UINT64_MAX; }

    out->board.firmware_date = UINT32_MAX;
    out->board.pform_class = UINT8_MAX;
    ret = ldg_sys_machine_video_rst(&out->video);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    out->firmware = LDG_SYS_MACHINE_FIRMWARE_INDETERMINATE;
    out->pwr_src = LDG_SYS_MACHINE_PWR_SRC_INDETERMINATE;
    out->battery_lvl = UINT8_MAX;
    out->elevated = LDG_TRUTH_INDETERMINATE;
    out->rev = LDG_SYS_MACHINE_REV;
    out->ptr_width = (uint32_t)(sizeof(void *) * LDG_BYTE_BITS);
    out->byte_order = (uint32_t)sys_machine_byte_order_get();

    return LDG_ERR_AOK;
}
