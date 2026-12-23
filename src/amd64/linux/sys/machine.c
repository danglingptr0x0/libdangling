#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/utsname.h>

#define LDG_SYS_MACHINE_RD_MODE "r"
#define LDG_SYS_MACHINE_LN_MAX 256
#define LDG_SYS_MACHINE_PATH_MAX 512
#define LDG_SYS_MACHINE_LIST_CUNT_ONLY_CAP 0
#define LDG_SYS_MACHINE_MEMINFO_PATH "/proc/meminfo"
#define LDG_SYS_MACHINE_HUGE_KEY "Hugepagesize:"
#define LDG_SYS_MACHINE_ID_PATH "/etc/machine-id"
#define LDG_SYS_MACHINE_EFI_PATH "/sys/firmware/efi"
#define LDG_SYS_MACHINE_DOCKER_PATH "/.dockerenv"
#define LDG_SYS_MACHINE_PODMAN_PATH "/run/.containerenv"
#define LDG_SYS_MACHINE_NET_PATH "/sys/class/net"
#define LDG_SYS_MACHINE_DRM_PATH "/sys/class/drm"
#define LDG_SYS_MACHINE_PWR_PATH "/sys/class/power_supply"
#define LDG_SYS_MACHINE_NODE_FMT "%s/%s/%s"
#define LDG_SYS_MACHINE_DRM_STATUS "status"
#define LDG_SYS_MACHINE_DRM_MODES "modes"
#define LDG_SYS_MACHINE_DRM_CONNECTED "connected"
#define LDG_SYS_MACHINE_DRM_CONNECTOR_SEP '-'
#define LDG_SYS_MACHINE_DRM_MODE_SEP 'x'
#define LDG_SYS_MACHINE_DRM_CARD_PREFIX "card"
#define LDG_SYS_MACHINE_DRM_BOOT_VGA "device/boot_vga"
#define LDG_SYS_MACHINE_DRM_BOOT_VGA_ON "1"
#define LDG_SYS_MACHINE_DRM_MAKER "device/vendor"
#define LDG_SYS_MACHINE_DRM_DEV "device/device"
#define LDG_SYS_MACHINE_DRM_MODEL "device/product_name"
#define LDG_SYS_MACHINE_DRM_FIRMWARE_REV "device/vbios_version"
#define LDG_SYS_MACHINE_DRM_DRIVER "device/driver"
#define LDG_SYS_MACHINE_DRM_MEM_SIZE "device/mem_info_vram_total"
#define LDG_SYS_MACHINE_HEX_MARK 'x'
#define LDG_SYS_MACHINE_HEX_MARK_POS 1
#define LDG_SYS_MACHINE_HEX_PREFIX_LEN 2
#define LDG_SYS_MACHINE_FBO_PATH "/sys/class/graphics"
#define LDG_SYS_MACHINE_FBO_PRIMARY "fb0"
#define LDG_SYS_MACHINE_FBO_SIZE "virtual_size"
#define LDG_SYS_MACHINE_FBO_SIZE_SEP ','
#define LDG_SYS_MACHINE_FBO_DEPTH "bits_per_pixel"
#define LDG_SYS_MACHINE_FBO_PITCH "stride"
#define LDG_SYS_MACHINE_PWR_TYPE "type"
#define LDG_SYS_MACHINE_PWR_ONLINE "online"
#define LDG_SYS_MACHINE_PWR_CAP_NODE "capacity"
#define LDG_SYS_MACHINE_PWR_MAINS "Mains"
#define LDG_SYS_MACHINE_PWR_BATTERY "Battery"
#define LDG_SYS_MACHINE_PWR_ONLINE_ON "1"
#define LDG_SYS_MACHINE_BATTERY_LVL_MAX 100
#define LDG_SYS_MACHINE_DOT '.'
#define LDG_SYS_MACHINE_STEP 1
#define LDG_SYS_MACHINE_ROOT_UID 0
#define LDG_SYS_MACHINE_ISDST_UNKNOWN (-1)
#define LDG_SYS_MACHINE_TIME_FAIL ((time_t)-1)
#define LDG_SYS_MACHINE_DMI_MAKER_PATH "/sys/class/dmi/id/sys_vendor"
#define LDG_SYS_MACHINE_DMI_MODEL_PATH "/sys/class/dmi/id/product_name"
#define LDG_SYS_MACHINE_DMI_FIRMWARE_REV_PATH "/sys/class/dmi/id/bios_version"
#define LDG_SYS_MACHINE_DMI_FIRMWARE_DATE_PATH "/sys/class/dmi/id/bios_date"
#define LDG_SYS_MACHINE_ORDER_PROBE 0x0102U
#define LDG_SYS_MACHINE_ORDER_LOW_BYTE 0x02U

#include <dangling/sys/machine.h>
#include <dangling/sys/info.h>
#include <dangling/io/serial.h>
#include <dangling/io/hid.h>
#include <dangling/io/midi.h>
#include <dangling/io/path.h>
#include <dangling/time/time.h>
#include <dangling/mem/cpy.h>
#include <dangling/mem/secure.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/core/bits.h>
#include <dangling/str/str.h>
#include <dangling/str/fmt.h>

static uint32_t sys_machine_ln_rd(const char *path, char *out, uint64_t cap)
{
    FILE *node = 0x0;
    uint64_t idx = 0;
    uint8_t got = LDG_TRUTH_FALSE;

    out[0] = LDG_STR_TERM;

    node = fopen(path, LDG_SYS_MACHINE_RD_MODE);
    if (!node) { return LDG_ERR_IO_NOT_FOUND; }

    got = fgets(out, (int32_t)cap, node) ? LDG_TRUTH_TRUE : LDG_TRUTH_FALSE;

    if (LDG_UNLIKELY(fclose(node) != 0)) { return LDG_ERR_IO_CLOSE; }

    if (got != LDG_TRUTH_TRUE) { return LDG_ERR_IO_RD; }

    for (idx = 0; idx < cap && out[idx] != LDG_STR_TERM; idx++) { if (out[idx] == LDG_ASCII_LF)
        {
            out[idx] = LDG_STR_TERM;
            break;
        }
    }

    return LDG_ERR_AOK;
}

static uint8_t sys_machine_txt_eq_is(const char *lhs, const char *rhs)
{
    uint64_t idx = 0;

    while (lhs[idx] != LDG_STR_TERM && lhs[idx] == rhs[idx]) { idx++; }

    if (lhs[idx] == rhs[idx]) { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}

static uint64_t sys_machine_digits_take(const char *txt, uint64_t *cursor)
{
    uint64_t val = 0;

    while (ldg_char_digit_is((uint8_t)txt[*cursor]) == LDG_TRUTH_TRUE)
    {
        val = (val * LDG_BASE_DEC) + (uint64_t)(txt[*cursor] - LDG_ASCII_DIGIT_ZERO);
        *cursor = *cursor + LDG_SYS_MACHINE_STEP;
    }

    return val;
}

static uint64_t sys_machine_page_huge_size_get(void)
{
    char ln[LDG_SYS_MACHINE_LN_MAX] = LDG_ARR_ZERO_INIT;
    FILE *meminfo = 0x0;
    uint64_t key_len = 0;
    uint64_t cursor = 0;
    uint64_t huge = 0;

    if (ldg_str_len_get(LDG_SYS_MACHINE_HUGE_KEY, LDG_SYS_MACHINE_LN_MAX, &key_len) != LDG_ERR_AOK) { return UINT64_MAX; }

    meminfo = fopen(LDG_SYS_MACHINE_MEMINFO_PATH, LDG_SYS_MACHINE_RD_MODE);
    if (!meminfo) { return UINT64_MAX; }

    while (fgets(ln, (int32_t)LDG_SYS_MACHINE_LN_MAX, meminfo))
    {
        ln[key_len] = LDG_STR_TERM;
        if (sys_machine_txt_eq_is(ln, LDG_SYS_MACHINE_HUGE_KEY) != LDG_TRUTH_TRUE) { continue; }

        cursor = key_len + LDG_SYS_MACHINE_STEP;
        while (ln[cursor] == LDG_ASCII_SPACE) { cursor++; }

        huge = sys_machine_digits_take(ln, &cursor);
        break;
    }

    if (LDG_UNLIKELY(fclose(meminfo) != 0)) { return UINT64_MAX; }

    if (huge == 0) { return UINT64_MAX; }

    return huge * LDG_KIB;
}

static uint32_t sys_machine_dir_entry_cunt_get(const char *path)
{
    DIR *dir = 0x0;
    struct dirent *entry = 0x0;
    uint32_t cunt = 0;

    dir = opendir(path);
    if (!dir) { return UINT32_MAX; }

    for (entry = readdir(dir); entry; entry = readdir(dir)) { if (entry->d_name[0] != LDG_SYS_MACHINE_DOT) { cunt++; } }

    if (LDG_UNLIKELY(closedir(dir) != 0)) { return UINT32_MAX; }

    return cunt;
}

static void sys_machine_io_rd(ldg_sys_machine_io_t *out)
{
    uint64_t wide = 0;
    uint32_t narrow = 0;

    out->serial_cunt = (ldg_io_serial_port_list(0x0, LDG_SYS_MACHINE_LIST_CUNT_ONLY_CAP, &wide) == LDG_ERR_AOK) ? (uint32_t)wide : UINT32_MAX;
    out->hid_cunt = (ldg_io_hid_list(0x0, LDG_SYS_MACHINE_LIST_CUNT_ONLY_CAP, &narrow) == LDG_ERR_AOK) ? narrow : UINT32_MAX;
    out->midi_in_cunt = (ldg_io_midi_in_port_list(0x0, LDG_SYS_MACHINE_LIST_CUNT_ONLY_CAP, &wide) == LDG_ERR_AOK) ? (uint32_t)wide : UINT32_MAX;
    out->midi_out_cunt = (ldg_io_midi_out_port_list(0x0, LDG_SYS_MACHINE_LIST_CUNT_ONLY_CAP, &wide) == LDG_ERR_AOK) ? (uint32_t)wide : UINT32_MAX;
    out->kb_cunt = (ldg_sys_kb_list(0x0, LDG_SYS_MACHINE_LIST_CUNT_ONLY_CAP, &narrow) == LDG_ERR_AOK) ? narrow : UINT32_MAX;
    out->net_interface_cunt = sys_machine_dir_entry_cunt_get(LDG_SYS_MACHINE_NET_PATH);
}

static uint32_t sys_machine_utc_offset_get(uint64_t *out)
{
    struct tm utc = LDG_STRUCT_ZERO_INIT;
    time_t now = 0;
    time_t local = 0;
    int64_t offset = 0;

    *out = UINT64_MAX;

    now = time(0x0);
    if (now == LDG_SYS_MACHINE_TIME_FAIL) { return LDG_ERR_UNSUPPORTED; }

    if (!gmtime_r(&now, &utc)) { return LDG_ERR_UNSUPPORTED; }

    utc.tm_isdst = LDG_SYS_MACHINE_ISDST_UNKNOWN;

    local = mktime(&utc);
    if (local == LDG_SYS_MACHINE_TIME_FAIL) { return LDG_ERR_UNSUPPORTED; }

    offset = (int64_t)now - (int64_t)local;

    if (offset >= 0) { *out = (uint64_t)offset * LDG_NS_PER_SEC; }
    else { *out = LDG_SYS_MACHINE_UTC_OFFSET_WRAP - ((uint64_t)(-offset) * LDG_NS_PER_SEC); }

    return LDG_ERR_AOK;
}

static void sys_machine_time_rd(ldg_sys_machine_time_t *out)
{
    struct timespec boot = LDG_STRUCT_ZERO_INIT;

    out->epoch = ldg_time_epoch_ns_get();

    if (ldg_time_monotonic_ns_get(&out->monotonic) != LDG_ERR_AOK) { out->monotonic = UINT64_MAX; }

    out->uptime = UINT64_MAX;
    out->boot_epoch = UINT64_MAX;

    if (clock_gettime(CLOCK_BOOTTIME, &boot) == 0)
    {
        out->uptime = ((uint64_t)boot.tv_sec * LDG_NS_PER_SEC) + (uint64_t)boot.tv_nsec;

        if (out->epoch != UINT64_MAX && out->epoch >= out->uptime) { out->boot_epoch = out->epoch - out->uptime; }
    }

    if (sys_machine_utc_offset_get(&out->utc_offset) != LDG_ERR_AOK) { out->utc_offset = UINT64_MAX; }
}

static uint32_t sys_machine_node_rd(const char *base, const char *entry, const char *leaf, char *out)
{
    char path[LDG_SYS_MACHINE_PATH_MAX] = LDG_ARR_ZERO_INIT;
    uint64_t len = 0;
    uint32_t ret = 0;

    ret = ldg_str_fmt(path, LDG_SYS_MACHINE_PATH_MAX, &len, LDG_SYS_MACHINE_NODE_FMT, base, entry, leaf);
    if (ret != LDG_ERR_AOK) { return ret; }

    return sys_machine_ln_rd(path, out, LDG_SYS_MACHINE_LN_MAX);
}

static uint8_t sys_machine_drm_card_is(const char *name)
{
    uint64_t pos = 0;

    if (ldg_str_char_find(name, LDG_SYS_MACHINE_DRM_CONNECTOR_SEP, LDG_SYS_MACHINE_LN_MAX, &pos) == LDG_ERR_AOK) { return LDG_TRUTH_FALSE; }

    if (ldg_str_substring_find(name, LDG_SYS_MACHINE_DRM_CARD_PREFIX, LDG_SYS_MACHINE_LN_MAX, &pos) != LDG_ERR_AOK) { return LDG_TRUTH_FALSE; }

    return (pos == 0) ? LDG_TRUTH_TRUE : LDG_TRUTH_FALSE;
}

static uint32_t sys_machine_drm_card_get(char *out)
{
    char txt[LDG_SYS_MACHINE_LN_MAX] = LDG_ARR_ZERO_INIT;
    DIR *dir = 0x0;
    struct dirent *entry = 0x0;

    out[0] = LDG_STR_TERM;

    dir = opendir(LDG_SYS_MACHINE_DRM_PATH);
    if (!dir) { return LDG_ERR_UNSUPPORTED; }

    for (entry = readdir(dir); entry; entry = readdir(dir))
    {
        if (sys_machine_drm_card_is(entry->d_name) != LDG_TRUTH_TRUE) { continue; }

        if (out[0] == LDG_STR_TERM && ldg_str_rbrcpy(out, entry->d_name, LDG_SYS_MACHINE_LN_MAX) != LDG_ERR_AOK) { out[0] = LDG_STR_TERM; }

        if (sys_machine_node_rd(LDG_SYS_MACHINE_DRM_PATH, entry->d_name, LDG_SYS_MACHINE_DRM_BOOT_VGA, txt) != LDG_ERR_AOK) { continue; }

        if (sys_machine_txt_eq_is(txt, LDG_SYS_MACHINE_DRM_BOOT_VGA_ON) != LDG_TRUTH_TRUE) { continue; }

        if (ldg_str_rbrcpy(out, entry->d_name, LDG_SYS_MACHINE_LN_MAX) != LDG_ERR_AOK) { out[0] = LDG_STR_TERM; }

        break;
    }

    if (LDG_UNLIKELY(closedir(dir) != 0)) { return LDG_ERR_IO_CLOSE; }

    if (out[0] == LDG_STR_TERM) { return LDG_ERR_NOT_FOUND; }

    return LDG_ERR_AOK;
}

static uint32_t sys_machine_pci_id_rd(const char *card, const char *leaf, uint32_t *out)
{
    char txt[LDG_SYS_MACHINE_LN_MAX] = LDG_ARR_ZERO_INIT;
    uint64_t val = 0;
    uint32_t ret = 0;

    *out = UINT32_MAX;

    ret = sys_machine_node_rd(LDG_SYS_MACHINE_DRM_PATH, card, leaf, txt);
    if (ret != LDG_ERR_AOK) { return ret; }

    if (txt[LDG_SYS_MACHINE_HEX_MARK_POS] != LDG_SYS_MACHINE_HEX_MARK) { return LDG_ERR_INVALID; }

    ret = ldg_str_uint_parse(&txt[LDG_SYS_MACHINE_HEX_PREFIX_LEN], LDG_BASE_HEX, LDG_SYS_MACHINE_LN_MAX - LDG_SYS_MACHINE_HEX_PREFIX_LEN, &val);
    if (ret != LDG_ERR_AOK) { return ret; }

    if (val > UINT32_MAX) { return LDG_ERR_RANGE; }

    *out = (uint32_t)val;

    return LDG_ERR_AOK;
}

static uint32_t sys_machine_video_driver_rd(const char *card, char *out)
{
    char path[LDG_SYS_MACHINE_PATH_MAX] = LDG_ARR_ZERO_INIT;
    char tgt[LDG_SYS_MACHINE_PATH_MAX] = LDG_ARR_ZERO_INIT;
    uint64_t len = 0;
    uint32_t ret = 0;

    out[0] = LDG_STR_TERM;

    ret = ldg_str_fmt(path, LDG_SYS_MACHINE_PATH_MAX, &len, LDG_SYS_MACHINE_NODE_FMT, LDG_SYS_MACHINE_DRM_PATH, card, LDG_SYS_MACHINE_DRM_DRIVER);
    if (ret != LDG_ERR_AOK) { return ret; }

    ret = ldg_io_link_rd(path, tgt, LDG_SYS_MACHINE_PATH_MAX, &len);
    if (ret != LDG_ERR_AOK) { return ret; }

    return ldg_io_path_leaf_get(tgt, out, LDG_SYS_MACHINE_TXT_MAX);
}

static uint32_t sys_machine_video_adapter_rd(ldg_sys_machine_video_t *out)
{
    char card[LDG_SYS_MACHINE_LN_MAX] = LDG_ARR_ZERO_INIT;
    char txt[LDG_SYS_MACHINE_LN_MAX] = LDG_ARR_ZERO_INIT;
    uint64_t val = 0;
    uint32_t ret = 0;

    ret = sys_machine_drm_card_get(card);
    if (ret != LDG_ERR_AOK) { return ret; }

    if (sys_machine_pci_id_rd(card, LDG_SYS_MACHINE_DRM_MAKER, &out->maker_id) == LDG_ERR_AOK && ldg_sys_machine_video_maker_get(out->maker_id, out->maker, LDG_SYS_MACHINE_TXT_MAX) != LDG_ERR_AOK) { out->maker[0] = LDG_STR_TERM; }

    if (sys_machine_pci_id_rd(card, LDG_SYS_MACHINE_DRM_DEV, &out->dev_id) != LDG_ERR_AOK) { out->dev_id = UINT32_MAX; }

    if (sys_machine_node_rd(LDG_SYS_MACHINE_DRM_PATH, card, LDG_SYS_MACHINE_DRM_MODEL, out->model) != LDG_ERR_AOK) { out->model[0] = LDG_STR_TERM; }

    if (sys_machine_node_rd(LDG_SYS_MACHINE_DRM_PATH, card, LDG_SYS_MACHINE_DRM_FIRMWARE_REV, out->firmware_rev) != LDG_ERR_AOK) { out->firmware_rev[0] = LDG_STR_TERM; }

    if (sys_machine_video_driver_rd(card, out->driver) != LDG_ERR_AOK) { out->driver[0] = LDG_STR_TERM; }

    if (sys_machine_node_rd(LDG_SYS_MACHINE_DRM_PATH, card, LDG_SYS_MACHINE_DRM_MEM_SIZE, txt) == LDG_ERR_AOK && ldg_str_uint_parse(txt, LDG_BASE_DEC, LDG_SYS_MACHINE_LN_MAX, &val) == LDG_ERR_AOK) { out->mem_size = val; }

    return LDG_ERR_AOK;
}

static uint32_t sys_machine_video_mode_rd(ldg_sys_machine_video_t *out)
{
    char txt[LDG_SYS_MACHINE_LN_MAX] = LDG_ARR_ZERO_INIT;
    uint64_t cursor = 0;
    uint64_t width = 0;
    uint64_t height = 0;
    uint64_t val = 0;
    uint32_t ret = 0;

    ret = sys_machine_node_rd(LDG_SYS_MACHINE_FBO_PATH, LDG_SYS_MACHINE_FBO_PRIMARY, LDG_SYS_MACHINE_FBO_SIZE, txt);
    if (ret != LDG_ERR_AOK) { return ret; }

    width = sys_machine_digits_take(txt, &cursor);
    if (cursor == 0 || txt[cursor] != LDG_SYS_MACHINE_FBO_SIZE_SEP) { return LDG_ERR_INVALID; }

    cursor++;
    height = sys_machine_digits_take(txt, &cursor);
    if (width > UINT32_MAX || height > UINT32_MAX) { return LDG_ERR_RANGE; }

    out->mode = LDG_SYS_MACHINE_VIDEO_MODE_PXL;
    out->mode_width = (uint32_t)width;
    out->mode_height = (uint32_t)height;

    if (sys_machine_node_rd(LDG_SYS_MACHINE_FBO_PATH, LDG_SYS_MACHINE_FBO_PRIMARY, LDG_SYS_MACHINE_FBO_DEPTH, txt) == LDG_ERR_AOK)
    {
        cursor = 0;
        val = sys_machine_digits_take(txt, &cursor);
        if (cursor != 0 && val <= UINT32_MAX) { out->mode_depth = (uint32_t)val; }
    }

    if (sys_machine_node_rd(LDG_SYS_MACHINE_FBO_PATH, LDG_SYS_MACHINE_FBO_PRIMARY, LDG_SYS_MACHINE_FBO_PITCH, txt) == LDG_ERR_AOK)
    {
        cursor = 0;
        val = sys_machine_digits_take(txt, &cursor);
        if (cursor != 0 && val <= UINT32_MAX) { out->mode_pitch = (uint32_t)val; }
    }

    return LDG_ERR_AOK;
}

static uint32_t sys_machine_display_rd(ldg_sys_machine_video_t *out)
{
    char txt[LDG_SYS_MACHINE_LN_MAX] = LDG_ARR_ZERO_INIT;
    DIR *dir = 0x0;
    struct dirent *entry = 0x0;
    uint64_t sep = 0;
    uint64_t cursor = 0;
    uint32_t connected = 0;

    out->display_cunt = UINT32_MAX;
    out->display_width = UINT32_MAX;
    out->display_height = UINT32_MAX;

    dir = opendir(LDG_SYS_MACHINE_DRM_PATH);
    if (!dir) { return LDG_ERR_UNSUPPORTED; }

    for (entry = readdir(dir); entry; entry = readdir(dir))
    {
        if (ldg_str_char_find(entry->d_name, LDG_SYS_MACHINE_DRM_CONNECTOR_SEP, LDG_SYS_MACHINE_LN_MAX, &sep) != LDG_ERR_AOK) { continue; }

        if (sys_machine_node_rd(LDG_SYS_MACHINE_DRM_PATH, entry->d_name, LDG_SYS_MACHINE_DRM_STATUS, txt) != LDG_ERR_AOK) { continue; }

        if (sys_machine_txt_eq_is(txt, LDG_SYS_MACHINE_DRM_CONNECTED) != LDG_TRUTH_TRUE) { continue; }

        connected++;

        if (out->display_width != UINT32_MAX) { continue; }

        if (sys_machine_node_rd(LDG_SYS_MACHINE_DRM_PATH, entry->d_name, LDG_SYS_MACHINE_DRM_MODES, txt) != LDG_ERR_AOK) { continue; }

        cursor = 0;
        out->display_width = (uint32_t)sys_machine_digits_take(txt, &cursor);

        if (txt[cursor] != LDG_SYS_MACHINE_DRM_MODE_SEP)
        {
            out->display_width = UINT32_MAX;
            continue;
        }

        cursor++;
        out->display_height = (uint32_t)sys_machine_digits_take(txt, &cursor);
    }

    if (LDG_UNLIKELY(closedir(dir) != 0)) { return LDG_ERR_IO_CLOSE; }

    out->display_cunt = connected;

    return LDG_ERR_AOK;
}

static uint32_t sys_machine_pwr_rd(ldg_sys_machine_t *out)
{
    char txt[LDG_SYS_MACHINE_LN_MAX] = LDG_ARR_ZERO_INIT;
    DIR *dir = 0x0;
    struct dirent *entry = 0x0;
    uint64_t cursor = 0;
    uint64_t lvl = 0;
    uint8_t mains_online = LDG_TRUTH_FALSE;
    uint8_t battery_present = LDG_TRUTH_FALSE;

    out->pwr_src = LDG_SYS_MACHINE_PWR_SRC_INDETERMINATE;
    out->battery_lvl = UINT8_MAX;

    dir = opendir(LDG_SYS_MACHINE_PWR_PATH);
    if (!dir) { return LDG_ERR_UNSUPPORTED; }

    for (entry = readdir(dir); entry; entry = readdir(dir))
    {
        if (entry->d_name[0] == LDG_SYS_MACHINE_DOT) { continue; }

        if (sys_machine_node_rd(LDG_SYS_MACHINE_PWR_PATH, entry->d_name, LDG_SYS_MACHINE_PWR_TYPE, txt) != LDG_ERR_AOK) { continue; }

        if (sys_machine_txt_eq_is(txt, LDG_SYS_MACHINE_PWR_MAINS) == LDG_TRUTH_TRUE)
        {
            if (sys_machine_node_rd(LDG_SYS_MACHINE_PWR_PATH, entry->d_name, LDG_SYS_MACHINE_PWR_ONLINE, txt) != LDG_ERR_AOK) { continue; }

            if (sys_machine_txt_eq_is(txt, LDG_SYS_MACHINE_PWR_ONLINE_ON) == LDG_TRUTH_TRUE) { mains_online = LDG_TRUTH_TRUE; }

            continue;
        }

        if (sys_machine_txt_eq_is(txt, LDG_SYS_MACHINE_PWR_BATTERY) != LDG_TRUTH_TRUE) { continue; }

        battery_present = LDG_TRUTH_TRUE;

        if (out->battery_lvl != UINT8_MAX) { continue; }

        if (sys_machine_node_rd(LDG_SYS_MACHINE_PWR_PATH, entry->d_name, LDG_SYS_MACHINE_PWR_CAP_NODE, txt) != LDG_ERR_AOK) { continue; }

        cursor = 0;
        lvl = sys_machine_digits_take(txt, &cursor);
        if (cursor != 0 && lvl <= LDG_SYS_MACHINE_BATTERY_LVL_MAX) { out->battery_lvl = (uint8_t)lvl; }
    }

    if (LDG_UNLIKELY(closedir(dir) != 0)) { return LDG_ERR_IO_CLOSE; }

    if (mains_online == LDG_TRUTH_TRUE) { out->pwr_src = LDG_SYS_MACHINE_PWR_SRC_AC; }
    else if (battery_present == LDG_TRUTH_TRUE) { out->pwr_src = LDG_SYS_MACHINE_PWR_SRC_BATTERY; }

    return LDG_ERR_AOK;
}

static uint32_t sys_machine_layer_rd(ldg_sys_machine_layer_info_t *out)
{
    struct utsname name = LDG_STRUCT_ZERO_INIT;
    uint32_t ret = 0;

    out->kind = LDG_SYS_MACHINE_LAYER_OS;
    out->container = LDG_TRUTH_FALSE;

    if (access(LDG_SYS_MACHINE_DOCKER_PATH, F_OK) == 0 || access(LDG_SYS_MACHINE_PODMAN_PATH, F_OK) == 0) { out->container = LDG_TRUTH_TRUE; }

    if (uname(&name) != 0) { return LDG_ERR_UNSUPPORTED; }

    ret = ldg_str_rbrcpy(out->os_name, name.sysname, LDG_SYS_MACHINE_TXT_MAX);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    return ldg_str_rbrcpy(out->kernel_release, name.release, LDG_SYS_MACHINE_TXT_MAX);
}

static void sys_machine_board_rd(ldg_sys_machine_board_t *out)
{
    char date[LDG_SYS_MACHINE_LN_MAX] = LDG_ARR_ZERO_INIT;
    uint64_t len = 0;

    out->firmware_date = UINT32_MAX;
    out->pform_class = UINT8_MAX;

    if (sys_machine_ln_rd(LDG_SYS_MACHINE_DMI_MAKER_PATH, out->maker, LDG_SYS_MACHINE_TXT_MAX) != LDG_ERR_AOK) { out->maker[0] = LDG_STR_TERM; }

    if (sys_machine_ln_rd(LDG_SYS_MACHINE_DMI_MODEL_PATH, out->model, LDG_SYS_MACHINE_TXT_MAX) != LDG_ERR_AOK) { out->model[0] = LDG_STR_TERM; }

    if (sys_machine_ln_rd(LDG_SYS_MACHINE_DMI_FIRMWARE_REV_PATH, out->firmware_rev, LDG_SYS_MACHINE_TXT_MAX) != LDG_ERR_AOK) { out->firmware_rev[0] = LDG_STR_TERM; }

    if (sys_machine_ln_rd(LDG_SYS_MACHINE_DMI_FIRMWARE_DATE_PATH, date, LDG_SYS_MACHINE_LN_MAX) != LDG_ERR_AOK) { return; }

    if (ldg_str_len_get(date, LDG_SYS_MACHINE_LN_MAX, &len) != LDG_ERR_AOK) { return; }

    if (ldg_sys_machine_firmware_date_parse(date, len, &out->firmware_date) != LDG_ERR_AOK) { out->firmware_date = UINT32_MAX; }
}

static ldg_sys_machine_byte_order_t sys_machine_byte_order_get(void)
{
    uint16_t probe = LDG_SYS_MACHINE_ORDER_PROBE;
    uint8_t first = 0;

    if (ldg_mem_cpy(&first, &probe, sizeof(first)) != LDG_ERR_AOK) { return LDG_SYS_MACHINE_BYTE_ORDER_LITTLE; }

    if (first == LDG_SYS_MACHINE_ORDER_LOW_BYTE) { return LDG_SYS_MACHINE_BYTE_ORDER_LITTLE; }

    return LDG_SYS_MACHINE_BYTE_ORDER_BIG;
}

uint32_t ldg_sys_machine_get(ldg_sys_machine_t *out)
{
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_mem_secure_zero(out, (uint64_t)sizeof(ldg_sys_machine_t));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_sys_machine_cpu_get(&out->cpu);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (ldg_sys_mem_total_get(&out->mem.total) != LDG_ERR_AOK) { out->mem.total = UINT64_MAX; }

    if (ldg_sys_mem_avail_get(&out->mem.avail) != LDG_ERR_AOK) { out->mem.avail = UINT64_MAX; }

    if (ldg_sys_page_size_get(&out->mem.page_size) != LDG_ERR_AOK) { out->mem.page_size = UINT64_MAX; }

    out->mem.page_huge_size = sys_machine_page_huge_size_get();

    if (sys_machine_layer_rd(&out->layer) != LDG_ERR_AOK)
    {
        out->layer.os_name[0] = LDG_STR_TERM;
        out->layer.kernel_release[0] = LDG_STR_TERM;
    }

    sys_machine_io_rd(&out->io);
    sys_machine_time_rd(&out->time);
    sys_machine_board_rd(&out->board);

    if (ldg_sys_hostname_get(out->hostname, LDG_SYS_MACHINE_TXT_MAX) != LDG_ERR_AOK) { out->hostname[0] = LDG_STR_TERM; }

    if (sys_machine_ln_rd(LDG_SYS_MACHINE_ID_PATH, out->machine_id, LDG_SYS_MACHINE_TXT_MAX) != LDG_ERR_AOK) { out->machine_id[0] = LDG_STR_TERM; }

    out->firmware = (access(LDG_SYS_MACHINE_EFI_PATH, F_OK) == 0) ? (uint32_t)LDG_SYS_MACHINE_FIRMWARE_UEFI : (uint32_t)LDG_SYS_MACHINE_FIRMWARE_BIOS;

    if (sys_machine_pwr_rd(out) != LDG_ERR_AOK)
    {
        out->pwr_src = LDG_SYS_MACHINE_PWR_SRC_INDETERMINATE;
        out->battery_lvl = UINT8_MAX;
    }

    out->elevated = (geteuid() == LDG_SYS_MACHINE_ROOT_UID) ? LDG_TRUTH_TRUE : LDG_TRUTH_FALSE;

    ret = ldg_sys_machine_video_rst(&out->video);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (sys_machine_video_adapter_rd(&out->video) != LDG_ERR_AOK) { out->video.maker_id = UINT32_MAX; }

    if (sys_machine_video_mode_rd(&out->video) != LDG_ERR_AOK)
    {
        out->video.mode = LDG_SYS_MACHINE_VIDEO_MODE_INDETERMINATE;
        out->video.mode_width = UINT32_MAX;
        out->video.mode_height = UINT32_MAX;
    }

    if (sys_machine_display_rd(&out->video) != LDG_ERR_AOK)
    {
        out->video.display_cunt = UINT32_MAX;
        out->video.display_width = UINT32_MAX;
        out->video.display_height = UINT32_MAX;
    }

    out->rev = LDG_SYS_MACHINE_REV;
    out->ptr_width = (uint32_t)(sizeof(void *) * LDG_BYTE_BITS);
    out->byte_order = (uint32_t)sys_machine_byte_order_get();

    return LDG_ERR_AOK;
}
