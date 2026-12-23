#ifndef LDG_SYS_MACHINE_H
#define LDG_SYS_MACHINE_H

#include <stdint.h>

#include <dangling/core/macros.h>
#include <dangling/core/bits.h>

#define LDG_SYS_MACHINE_REV 1U
#define LDG_SYS_MACHINE_SIZE 3856U
#define LDG_SYS_MACHINE_TXT_MAX 256
#define LDG_SYS_MACHINE_UTC_OFFSET_SPAN 27ULL
#define LDG_SYS_MACHINE_UTC_OFFSET_WRAP (LDG_SYS_MACHINE_UTC_OFFSET_SPAN * LDG_SECS_PER_HOUR * LDG_NS_PER_SEC)

#define LDG_SYS_MACHINE_CPU_FEATURE_VEC128 LDG_BIT(0)
#define LDG_SYS_MACHINE_CPU_FEATURE_VEC256 LDG_BIT(1)
#define LDG_SYS_MACHINE_CPU_FEATURE_VEC512 LDG_BIT(2)
#define LDG_SYS_MACHINE_CPU_FEATURE_MUL_ADD LDG_BIT(3)
#define LDG_SYS_MACHINE_CPU_FEATURE_ENC_BLK LDG_BIT(4)
#define LDG_SYS_MACHINE_CPU_FEATURE_HASH LDG_BIT(5)
#define LDG_SYS_MACHINE_CPU_FEATURE_CARRYLESS_MUL LDG_BIT(6)
#define LDG_SYS_MACHINE_CPU_FEATURE_CRC LDG_BIT(7)
#define LDG_SYS_MACHINE_CPU_FEATURE_RAND LDG_BIT(8)
#define LDG_SYS_MACHINE_CPU_FEATURE_POP_CUNT LDG_BIT(9)

typedef enum ldg_sys_machine_arch
{
    LDG_SYS_MACHINE_ARCH_AMD64 = 0,
    LDG_SYS_MACHINE_ARCH_I386,
    LDG_SYS_MACHINE_ARCH_DANGCSA
} ldg_sys_machine_arch_t;

typedef enum ldg_sys_machine_layer
{
    LDG_SYS_MACHINE_LAYER_BARE = 0,
    LDG_SYS_MACHINE_LAYER_KERNEL,
    LDG_SYS_MACHINE_LAYER_OS
} ldg_sys_machine_layer_t;

typedef enum ldg_sys_machine_firmware
{
    LDG_SYS_MACHINE_FIRMWARE_BIOS = 0,
    LDG_SYS_MACHINE_FIRMWARE_UEFI,
    LDG_SYS_MACHINE_FIRMWARE_INDETERMINATE = LDG_TRUTH_INDETERMINATE
} ldg_sys_machine_firmware_t;

typedef enum ldg_sys_machine_pwr_src
{
    LDG_SYS_MACHINE_PWR_SRC_AC = 0,
    LDG_SYS_MACHINE_PWR_SRC_BATTERY,
    LDG_SYS_MACHINE_PWR_SRC_INDETERMINATE = LDG_TRUTH_INDETERMINATE
} ldg_sys_machine_pwr_src_t;

typedef enum ldg_sys_machine_byte_order
{
    LDG_SYS_MACHINE_BYTE_ORDER_LITTLE = 0,
    LDG_SYS_MACHINE_BYTE_ORDER_BIG
} ldg_sys_machine_byte_order_t;

typedef enum ldg_sys_machine_video_mode
{
    LDG_SYS_MACHINE_VIDEO_MODE_TXT = 0,
    LDG_SYS_MACHINE_VIDEO_MODE_PXL,
    LDG_SYS_MACHINE_VIDEO_MODE_INDETERMINATE = LDG_TRUTH_INDETERMINATE
} ldg_sys_machine_video_mode_t;

typedef struct ldg_sys_machine_cpu
{
    uint64_t feature;
    uint64_t tsc_freq;
    uint64_t cache_l1_width;
    uint64_t cache_l2_width;
    uint64_t cache_l3_width;
    uint64_t cache_ln_width;
    uint32_t logical_cunt;
    uint32_t core_cunt;
    uint32_t lineage;
    uint32_t model;
    uint32_t stepping;
    uint32_t arch;
    uint8_t tsc_invariant;
    uint8_t hypervisor;
    uint8_t pudding[6];
    char vendor[LDG_SYS_MACHINE_TXT_MAX];
    char brand[LDG_SYS_MACHINE_TXT_MAX];
    char hypervisor_vendor[LDG_SYS_MACHINE_TXT_MAX];
} ldg_sys_machine_cpu_t;

typedef struct ldg_sys_machine_mem
{
    uint64_t total;
    uint64_t avail;
    uint64_t page_size;
    uint64_t page_huge_size;
} ldg_sys_machine_mem_t;

typedef struct ldg_sys_machine_layer_info
{
    uint32_t kind;
    uint8_t container;
    uint8_t pudding[3];
    char os_name[LDG_SYS_MACHINE_TXT_MAX];
    char kernel_release[LDG_SYS_MACHINE_TXT_MAX];
} ldg_sys_machine_layer_info_t;

typedef struct ldg_sys_machine_io
{
    uint32_t serial_cunt;
    uint32_t hid_cunt;
    uint32_t midi_in_cunt;
    uint32_t midi_out_cunt;
    uint32_t kb_cunt;
    uint32_t net_interface_cunt;
} ldg_sys_machine_io_t;

typedef struct ldg_sys_machine_time
{
    uint64_t epoch;
    uint64_t monotonic;
    uint64_t uptime;
    uint64_t boot_epoch;
    uint64_t utc_offset;
} ldg_sys_machine_time_t;

typedef struct ldg_sys_machine_board
{
    uint32_t firmware_date;
    uint8_t pform_class;
    uint8_t pudding[3];
    char maker[LDG_SYS_MACHINE_TXT_MAX];
    char model[LDG_SYS_MACHINE_TXT_MAX];
    char firmware_rev[LDG_SYS_MACHINE_TXT_MAX];
} ldg_sys_machine_board_t;

typedef struct ldg_sys_machine_video
{
    uint64_t mem_size;
    uint64_t fbo_addr;
    uint32_t maker_id;
    uint32_t dev_id;
    uint32_t display_cunt;
    uint32_t display_width;
    uint32_t display_height;
    uint32_t mode;
    uint32_t mode_width;
    uint32_t mode_height;
    uint32_t mode_depth;
    uint32_t mode_pitch;
    char maker[LDG_SYS_MACHINE_TXT_MAX];
    char model[LDG_SYS_MACHINE_TXT_MAX];
    char driver[LDG_SYS_MACHINE_TXT_MAX];
    char firmware_rev[LDG_SYS_MACHINE_TXT_MAX];
} ldg_sys_machine_video_t;

typedef struct ldg_sys_machine
{
    uint32_t rev;
    uint32_t ptr_width;
    ldg_sys_machine_cpu_t cpu;
    ldg_sys_machine_mem_t mem;
    ldg_sys_machine_layer_info_t layer;
    ldg_sys_machine_io_t io;
    ldg_sys_machine_time_t time;
    ldg_sys_machine_board_t board;
    ldg_sys_machine_video_t video;
    uint32_t firmware;
    uint32_t pwr_src;
    uint32_t byte_order;
    uint8_t battery_lvl;
    uint8_t elevated;
    uint8_t pudding[2];
    char hostname[LDG_SYS_MACHINE_TXT_MAX];
    char machine_id[LDG_SYS_MACHINE_TXT_MAX];
} ldg_sys_machine_t;

LDG_EXPORT uint32_t ldg_sys_machine_get(ldg_sys_machine_t *out);
LDG_EXPORT uint32_t ldg_sys_machine_cpu_get(ldg_sys_machine_cpu_t *out);
LDG_EXPORT uint32_t ldg_sys_machine_firmware_date_parse(const char *src, uint64_t len, uint32_t *out);
LDG_EXPORT uint32_t ldg_sys_machine_video_maker_get(uint32_t maker_id, char *out, uint64_t cap);
LDG_EXPORT uint32_t ldg_sys_machine_video_rst(ldg_sys_machine_video_t *out);

#endif
