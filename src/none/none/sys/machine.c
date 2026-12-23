#include <stdint.h>

#define LDG_SYS_MACHINE_LAYOUT_MATCH 1
#define LDG_SYS_MACHINE_LAYOUT_DRIFT (-1)
#define LDG_SYS_MACHINE_DATE_SEP '/'
#define LDG_SYS_MACHINE_DATE_SHORT_LEN 8U
#define LDG_SYS_MACHINE_DATE_LONG_LEN 10U
#define LDG_SYS_MACHINE_DATE_MONTH_POS 0U
#define LDG_SYS_MACHINE_DATE_SEP_FIRST_POS 2U
#define LDG_SYS_MACHINE_DATE_DAY_POS 3U
#define LDG_SYS_MACHINE_DATE_SEP_SECOND_POS 5U
#define LDG_SYS_MACHINE_DATE_YEAR_POS 6U
#define LDG_SYS_MACHINE_DATE_YEAR_SCALE 10000U
#define LDG_SYS_MACHINE_DATE_MONTH_SCALE 100U
#define LDG_SYS_MACHINE_DATE_CENTURY_PIVOT 80U
#define LDG_SYS_MACHINE_DATE_CENTURY_OLD 1900U
#define LDG_SYS_MACHINE_DATE_CENTURY_NEW 2000U
#define LDG_SYS_MACHINE_DATE_DAY_FIRST 1U
#define LDG_SYS_MACHINE_MAKER_NAME_MAX 16U
#define LDG_SYS_MACHINE_MAKER_CUNT 16U
#define LDG_SYS_MACHINE_MAKER_AMD_ID 0x1002U
#define LDG_SYS_MACHINE_MAKER_AMD_NAME "AMD"
#define LDG_SYS_MACHINE_MAKER_NVIDIA_ID 0x10DEU
#define LDG_SYS_MACHINE_MAKER_NVIDIA_NAME "NVIDIA"
#define LDG_SYS_MACHINE_MAKER_INTEL_ID 0x8086U
#define LDG_SYS_MACHINE_MAKER_INTEL_NAME "Intel"
#define LDG_SYS_MACHINE_MAKER_MATROX_ID 0x102BU
#define LDG_SYS_MACHINE_MAKER_MATROX_NAME "Matrox"
#define LDG_SYS_MACHINE_MAKER_S3_ID 0x5333U
#define LDG_SYS_MACHINE_MAKER_S3_NAME "S3"
#define LDG_SYS_MACHINE_MAKER_CIRRUS_ID 0x1013U
#define LDG_SYS_MACHINE_MAKER_CIRRUS_NAME "Cirrus Logic"
#define LDG_SYS_MACHINE_MAKER_TSENG_ID 0x100CU
#define LDG_SYS_MACHINE_MAKER_TSENG_NAME "Tseng Labs"
#define LDG_SYS_MACHINE_MAKER_TRIDENT_ID 0x1023U
#define LDG_SYS_MACHINE_MAKER_TRIDENT_NAME "Trident"
#define LDG_SYS_MACHINE_MAKER_3DFX_ID 0x121AU
#define LDG_SYS_MACHINE_MAKER_3DFX_NAME "3dfx"
#define LDG_SYS_MACHINE_MAKER_SIS_ID 0x1039U
#define LDG_SYS_MACHINE_MAKER_SIS_NAME "SiS"
#define LDG_SYS_MACHINE_MAKER_ASPEED_ID 0x1A03U
#define LDG_SYS_MACHINE_MAKER_ASPEED_NAME "ASPEED"
#define LDG_SYS_MACHINE_MAKER_VMWARE_ID 0x15ADU
#define LDG_SYS_MACHINE_MAKER_VMWARE_NAME "VMware"
#define LDG_SYS_MACHINE_MAKER_QEMU_ID 0x1234U
#define LDG_SYS_MACHINE_MAKER_QEMU_NAME "QEMU"
#define LDG_SYS_MACHINE_MAKER_REDHAT_ID 0x1AF4U
#define LDG_SYS_MACHINE_MAKER_REDHAT_NAME "Red Hat"
#define LDG_SYS_MACHINE_MAKER_VIRTUALBOX_ID 0x80EEU
#define LDG_SYS_MACHINE_MAKER_VIRTUALBOX_NAME "VirtualBox"
#define LDG_SYS_MACHINE_MAKER_MICROSOFT_ID 0x1414U
#define LDG_SYS_MACHINE_MAKER_MICROSOFT_NAME "Microsoft"

#include <dangling/sys/machine.h>
#include <dangling/time/cal.h>
#include <dangling/mem/secure.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/str/str.h>

typedef struct ldg_sys_machine_maker
{
    uint32_t id;
    char name[LDG_SYS_MACHINE_MAKER_NAME_MAX];
} ldg_sys_machine_maker_t;

typedef uint8_t ldg_sys_machine_layout_ck_t[(sizeof(ldg_sys_machine_t) == LDG_SYS_MACHINE_SIZE) ? LDG_SYS_MACHINE_LAYOUT_MATCH : LDG_SYS_MACHINE_LAYOUT_DRIFT];

static uint32_t sys_machine_date_digits_get(const char *src, uint64_t pos, uint64_t end, uint32_t *out)
{
    uint64_t idx = 0;

    *out = 0;

    for (idx = pos; idx < end; idx++)
    {
        if (ldg_char_digit_is((uint8_t)src[idx]) != LDG_TRUTH_TRUE) { return LDG_ERR_INVALID; }

        *out = (*out * LDG_BASE_DEC) + (uint32_t)((uint8_t)src[idx] - (uint8_t)LDG_ASCII_DIGIT_ZERO);
    }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_machine_firmware_date_parse(const char *src, uint64_t len, uint32_t *out)
{
    uint32_t month = 0;
    uint32_t day = 0;
    uint32_t year = 0;
    uint8_t day_cunt = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = UINT32_MAX;

    if (LDG_UNLIKELY(!src)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (len != LDG_SYS_MACHINE_DATE_SHORT_LEN && len != LDG_SYS_MACHINE_DATE_LONG_LEN) { return LDG_ERR_INVALID; }

    if (src[LDG_SYS_MACHINE_DATE_SEP_FIRST_POS] != LDG_SYS_MACHINE_DATE_SEP || src[LDG_SYS_MACHINE_DATE_SEP_SECOND_POS] != LDG_SYS_MACHINE_DATE_SEP) { return LDG_ERR_INVALID; }

    ret = sys_machine_date_digits_get(src, LDG_SYS_MACHINE_DATE_MONTH_POS, LDG_SYS_MACHINE_DATE_SEP_FIRST_POS, &month);
    if (ret != LDG_ERR_AOK) { return ret; }

    ret = sys_machine_date_digits_get(src, LDG_SYS_MACHINE_DATE_DAY_POS, LDG_SYS_MACHINE_DATE_SEP_SECOND_POS, &day);
    if (ret != LDG_ERR_AOK) { return ret; }

    ret = sys_machine_date_digits_get(src, LDG_SYS_MACHINE_DATE_YEAR_POS, len, &year);
    if (ret != LDG_ERR_AOK) { return ret; }

    if (len == LDG_SYS_MACHINE_DATE_SHORT_LEN) { year += (year >= LDG_SYS_MACHINE_DATE_CENTURY_PIVOT) ? LDG_SYS_MACHINE_DATE_CENTURY_OLD : LDG_SYS_MACHINE_DATE_CENTURY_NEW; }

    if (month < LDG_TIME_MONTH_JANUARY || month > LDG_TIME_MONTH_DECEMBER) { return LDG_ERR_RANGE; }

    ret = ldg_time_month_day_cunt_get(year, (uint8_t)month, &day_cunt);
    if (ret != LDG_ERR_AOK) { return ret; }

    if (day < LDG_SYS_MACHINE_DATE_DAY_FIRST || day > (uint32_t)day_cunt) { return LDG_ERR_RANGE; }

    *out = (year * LDG_SYS_MACHINE_DATE_YEAR_SCALE) + (month * LDG_SYS_MACHINE_DATE_MONTH_SCALE) + day;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_machine_video_maker_get(uint32_t maker_id, char *out, uint64_t cap)
{
    ldg_sys_machine_maker_t maker[LDG_SYS_MACHINE_MAKER_CUNT] = {
        { LDG_SYS_MACHINE_MAKER_AMD_ID, LDG_SYS_MACHINE_MAKER_AMD_NAME },
        { LDG_SYS_MACHINE_MAKER_NVIDIA_ID, LDG_SYS_MACHINE_MAKER_NVIDIA_NAME },
        { LDG_SYS_MACHINE_MAKER_INTEL_ID, LDG_SYS_MACHINE_MAKER_INTEL_NAME },
        { LDG_SYS_MACHINE_MAKER_MATROX_ID, LDG_SYS_MACHINE_MAKER_MATROX_NAME },
        { LDG_SYS_MACHINE_MAKER_S3_ID, LDG_SYS_MACHINE_MAKER_S3_NAME },
        { LDG_SYS_MACHINE_MAKER_CIRRUS_ID, LDG_SYS_MACHINE_MAKER_CIRRUS_NAME },
        { LDG_SYS_MACHINE_MAKER_TSENG_ID, LDG_SYS_MACHINE_MAKER_TSENG_NAME },
        { LDG_SYS_MACHINE_MAKER_TRIDENT_ID, LDG_SYS_MACHINE_MAKER_TRIDENT_NAME },
        { LDG_SYS_MACHINE_MAKER_3DFX_ID, LDG_SYS_MACHINE_MAKER_3DFX_NAME },
        { LDG_SYS_MACHINE_MAKER_SIS_ID, LDG_SYS_MACHINE_MAKER_SIS_NAME },
        { LDG_SYS_MACHINE_MAKER_ASPEED_ID, LDG_SYS_MACHINE_MAKER_ASPEED_NAME },
        { LDG_SYS_MACHINE_MAKER_VMWARE_ID, LDG_SYS_MACHINE_MAKER_VMWARE_NAME },
        { LDG_SYS_MACHINE_MAKER_QEMU_ID, LDG_SYS_MACHINE_MAKER_QEMU_NAME },
        { LDG_SYS_MACHINE_MAKER_REDHAT_ID, LDG_SYS_MACHINE_MAKER_REDHAT_NAME },
        { LDG_SYS_MACHINE_MAKER_VIRTUALBOX_ID, LDG_SYS_MACHINE_MAKER_VIRTUALBOX_NAME },
        { LDG_SYS_MACHINE_MAKER_MICROSOFT_ID, LDG_SYS_MACHINE_MAKER_MICROSOFT_NAME }
    };
    uint32_t idx = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(cap == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    out[0] = LDG_STR_TERM;

    for (idx = 0; idx < LDG_SYS_MACHINE_MAKER_CUNT; idx++) { if (maker[idx].id == maker_id) { return ldg_str_rbrcpy(out, maker[idx].name, cap); } }

    return LDG_ERR_NOT_FOUND;
}

uint32_t ldg_sys_machine_video_rst(ldg_sys_machine_video_t *out)
{
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_mem_secure_zero(out, (uint64_t)sizeof(ldg_sys_machine_video_t));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    out->mem_size = UINT64_MAX;
    out->fbo_addr = UINT64_MAX;
    out->maker_id = UINT32_MAX;
    out->dev_id = UINT32_MAX;
    out->display_cunt = UINT32_MAX;
    out->display_width = UINT32_MAX;
    out->display_height = UINT32_MAX;
    out->mode = LDG_SYS_MACHINE_VIDEO_MODE_INDETERMINATE;
    out->mode_width = UINT32_MAX;
    out->mode_height = UINT32_MAX;
    out->mode_depth = UINT32_MAX;
    out->mode_pitch = UINT32_MAX;

    return LDG_ERR_AOK;
}
