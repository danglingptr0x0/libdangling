#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/input.h>
#include <linux/hidraw.h>

#define LDG_IO_HID_NODE_MAX 64
#define LDG_IO_HID_SYSFS_MAX 128
#define LDG_IO_HID_LN_MAX 512
#define LDG_IO_HID_STEP 1
#define LDG_IO_HID_RD_MODE "r"
#define LDG_IO_HID_RD_BIN_MODE "rb"
#define LDG_IO_HID_ID_TAG "HID_ID="
#define LDG_IO_HID_NAME_TAG "HID_NAME="
#define LDG_IO_HID_ID_SEP ':'
#define LDG_IO_HID_PATH_SEP '/'
#define LDG_IO_HID_ID_DIGIT_MAX 8
#define LDG_IO_HID_POLL_FD_CUNT 1
#define LDG_IO_HID_WAIT_FOREVER (-1)
#define LDG_IO_HID_ITEM_LONG 0xFE
#define LDG_IO_HID_ITEM_SIZE_MASK 0x03
#define LDG_IO_HID_ITEM_SIZE_WIDE_CODE 3
#define LDG_IO_HID_ITEM_SIZE_WIDE 4
#define LDG_IO_HID_ITEM_TYPE_SHIFT 2
#define LDG_IO_HID_ITEM_TYPE_MASK 0x03
#define LDG_IO_HID_ITEM_TAG_SHIFT 4
#define LDG_IO_HID_ITEM_TYPE_MAIN 0
#define LDG_IO_HID_ITEM_TYPE_GLOB 1
#define LDG_IO_HID_ITEM_TYPE_LOCAL 2
#define LDG_IO_HID_MAIN_INPUT 0x8
#define LDG_IO_HID_MAIN_OUTPUT 0x9
#define LDG_IO_HID_MAIN_COLLECTION 0xA
#define LDG_IO_HID_MAIN_FEATURE 0xB
#define LDG_IO_HID_MAIN_COLLECTION_END 0xC
#define LDG_IO_HID_GLOB_USAGE_PAGE 0x0
#define LDG_IO_HID_GLOB_REPORT_SIZE 0x7
#define LDG_IO_HID_GLOB_REPORT_ID 0x8
#define LDG_IO_HID_GLOB_REPORT_CUNT 0x9
#define LDG_IO_HID_LOCAL_USAGE 0x0
#define LDG_IO_HID_COLLECTION_APPLICATION 1
#define LDG_IO_HID_KIND_IN 0
#define LDG_IO_HID_KIND_OUT 1
#define LDG_IO_HID_KIND_FEATURE 2
#define LDG_IO_HID_KIND_CUNT 3
#define LDG_IO_HID_REPORT_ID_CUNT 256
#define LDG_IO_HID_REPORT_ID_MASK 0xFF
#define LDG_IO_HID_REPORT_ID_LEN 1
#define LDG_IO_HID_USAGE_PAGE_SHIFT 16
#define LDG_IO_HID_USAGE_MASK 0xFFFF
#define LDG_IO_HID_BITS_MAX UINT16_MAX

#include <dangling/io/hid.h>
#include <dangling/mem/secure.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/core/bits.h>
#include <dangling/str/str.h>
#include <dangling/str/fmt.h>

typedef struct io_hid_desc_state
{
    uint16_t bits[LDG_IO_HID_KIND_CUNT][LDG_IO_HID_REPORT_ID_CUNT];
    uint32_t report_size;
    uint32_t report_cunt;
    uint32_t report_id;
    uint32_t usage_page;
    uint32_t usage;
    uint32_t depth;
    uint8_t usage_wide;
    uint8_t has_id;
    uint8_t app_seen;
    uint8_t pudding[1];
} io_hid_desc_state_t;

static uint32_t io_hid_errno_map(uint32_t fallback)
{
    if (errno == EACCES || errno == EPERM) { return LDG_ERR_IO_PERM; }

    if (errno == ENOENT) { return LDG_ERR_IO_NOT_FOUND; }

    if (errno == EBUSY) { return LDG_ERR_BUSY; }

    if (errno == EAGAIN || errno == EWOULDBLOCK) { return LDG_ERR_WOULD_BLOCK; }

    if (errno == EINTR) { return LDG_ERR_INTERRUPTED; }

    if (errno == ENODEV || errno == EIO || errno == ENXIO) { return LDG_ERR_CLOSED; }

    return fallback;
}

static uint8_t io_hid_prefix_is(const char *ln, const char *tag, uint64_t *out_off)
{
    uint64_t idx = 0;

    *out_off = 0;

    while (tag[idx] != LDG_STR_TERM)
    {
        if (ln[idx] != tag[idx]) { return LDG_TRUTH_FALSE; }

        idx++;
    }

    *out_off = idx;

    return LDG_TRUTH_TRUE;
}

static void io_hid_txt_cpy(char *dst, uint64_t cap, const char *src)
{
    uint64_t idx = 0;

    while (idx + LDG_STR_TERM_SIZE < cap && src[idx] != LDG_STR_TERM && src[idx] != LDG_ASCII_LF)
    {
        dst[idx] = src[idx];
        idx++;
    }

    dst[idx] = LDG_STR_TERM;
}

static uint32_t io_hid_id_parse(const char *txt, ldg_io_hid_info_t *out)
{
    uint64_t bus = 0;
    uint64_t vid = 0;
    uint64_t pid = 0;
    uint64_t sep = 0;
    uint64_t pos = 0;
    uint32_t ret = 0;

    ret = ldg_str_uint_parse(txt, LDG_BASE_HEX, LDG_IO_HID_ID_DIGIT_MAX, &bus);
    if (ret != LDG_ERR_AOK) { return ret; }

    ret = ldg_str_char_find(txt, LDG_IO_HID_ID_SEP, LDG_IO_HID_LN_MAX, &sep);
    if (ret != LDG_ERR_AOK) { return ret; }

    pos = sep + LDG_IO_HID_STEP;
    ret = ldg_str_uint_parse(&txt[pos], LDG_BASE_HEX, LDG_IO_HID_ID_DIGIT_MAX, &vid);
    if (ret != LDG_ERR_AOK) { return ret; }

    ret = ldg_str_char_find(&txt[pos], LDG_IO_HID_ID_SEP, LDG_IO_HID_LN_MAX, &sep);
    if (ret != LDG_ERR_AOK) { return ret; }

    pos += sep + LDG_IO_HID_STEP;
    ret = ldg_str_uint_parse(&txt[pos], LDG_BASE_HEX, LDG_IO_HID_ID_DIGIT_MAX, &pid);
    if (ret != LDG_ERR_AOK) { return ret; }

    out->vid = (uint16_t)(vid & UINT16_MAX);
    out->pid = (uint16_t)(pid & UINT16_MAX);
    out->bus = LDG_IO_HID_BUS_UNKNOWN;

    if (bus == BUS_USB) { out->bus = LDG_IO_HID_BUS_USB; }
    else if (bus == BUS_BLUETOOTH) { out->bus = LDG_IO_HID_BUS_BT; }

    return LDG_ERR_AOK;
}

static uint32_t io_hid_uevent_rd(const char *node, ldg_io_hid_info_t *out)
{
    char path[LDG_IO_HID_SYSFS_MAX] = LDG_ARR_ZERO_INIT;
    char ln[LDG_IO_HID_LN_MAX] = LDG_ARR_ZERO_INIT;
    FILE *uevent = 0x0;
    uint64_t len = 0;
    uint64_t off = 0;
    uint32_t ret = LDG_ERR_NOT_FOUND;

    if (ldg_str_fmt(path, LDG_IO_HID_SYSFS_MAX, &len, "/sys/class/hidraw/%.32s/device/uevent", node) != LDG_ERR_AOK) { return LDG_ERR_NOT_FOUND; }

    uevent = fopen(path, LDG_IO_HID_RD_MODE);
    if (!uevent) { return LDG_ERR_IO_NOT_FOUND; }

    while (fgets(ln, LDG_IO_HID_LN_MAX, uevent)) { if (io_hid_prefix_is(ln, LDG_IO_HID_ID_TAG, &off) == LDG_TRUTH_TRUE) { ret = io_hid_id_parse(&ln[off], out); }
        else if (io_hid_prefix_is(ln, LDG_IO_HID_NAME_TAG, &off) == LDG_TRUTH_TRUE) { io_hid_txt_cpy(out->name, LDG_IO_HID_NAME_MAX, &ln[off]); } }

    if (LDG_UNLIKELY(fclose(uevent) != 0)) { return LDG_ERR_IO_CLOSE; }

    return ret;
}

static void io_hid_main_take(io_hid_desc_state_t *state, uint32_t tag, uint32_t val, ldg_io_hid_info_t *out)
{
    uint32_t kind = LDG_IO_HID_KIND_CUNT;
    uint32_t sum = 0;

    if (tag == LDG_IO_HID_MAIN_INPUT) { kind = LDG_IO_HID_KIND_IN; }
    else if (tag == LDG_IO_HID_MAIN_OUTPUT) { kind = LDG_IO_HID_KIND_OUT; }
    else if (tag == LDG_IO_HID_MAIN_FEATURE) { kind = LDG_IO_HID_KIND_FEATURE; }

    if (kind != LDG_IO_HID_KIND_CUNT)
    {
        sum = (uint32_t)state->bits[kind][state->report_id] + state->report_size * state->report_cunt;
        state->bits[kind][state->report_id] = (uint16_t)((sum > LDG_IO_HID_BITS_MAX) ? LDG_IO_HID_BITS_MAX : sum);
    }
    else if (tag == LDG_IO_HID_MAIN_COLLECTION)
    {
        if (state->depth == 0 && state->app_seen == LDG_TRUTH_FALSE && val == LDG_IO_HID_COLLECTION_APPLICATION)
        {
            out->usage_page = (uint16_t)((state->usage_wide == LDG_TRUTH_TRUE) ? (state->usage >> LDG_IO_HID_USAGE_PAGE_SHIFT) : state->usage_page);
            out->usage = (uint16_t)(state->usage & LDG_IO_HID_USAGE_MASK);
            state->app_seen = LDG_TRUTH_TRUE;
        }

        state->depth++;
    }
    else if (tag == LDG_IO_HID_MAIN_COLLECTION_END) { if (state->depth > 0) { state->depth--; } }

    state->usage = 0;
    state->usage_wide = LDG_TRUTH_FALSE;
}

static void io_hid_item_take(io_hid_desc_state_t *state, uint32_t prefix, uint32_t size, uint32_t val, ldg_io_hid_info_t *out)
{
    uint32_t type = (prefix >> LDG_IO_HID_ITEM_TYPE_SHIFT) & LDG_IO_HID_ITEM_TYPE_MASK;
    uint32_t tag = prefix >> LDG_IO_HID_ITEM_TAG_SHIFT;

    if (type == LDG_IO_HID_ITEM_TYPE_MAIN) { io_hid_main_take(state, tag, val, out); }
    else if (type == LDG_IO_HID_ITEM_TYPE_GLOB) { if (tag == LDG_IO_HID_GLOB_USAGE_PAGE) { state->usage_page = val; }
        else if (tag == LDG_IO_HID_GLOB_REPORT_SIZE) { state->report_size = val; }
        else if (tag == LDG_IO_HID_GLOB_REPORT_CUNT) { state->report_cunt = val; }
        else if (tag == LDG_IO_HID_GLOB_REPORT_ID)
        {
            state->report_id = val & LDG_IO_HID_REPORT_ID_MASK;
            state->has_id = LDG_TRUTH_TRUE;
        }
    }
    else if (type == LDG_IO_HID_ITEM_TYPE_LOCAL && tag == LDG_IO_HID_LOCAL_USAGE)
    {
        state->usage = val;
        state->usage_wide = (size == LDG_IO_HID_ITEM_SIZE_WIDE) ? LDG_TRUTH_TRUE : LDG_TRUTH_FALSE;
    }
}

static uint16_t io_hid_len_get(const io_hid_desc_state_t *state, uint32_t kind)
{
    uint32_t best = 0;
    uint32_t len = 0;
    uint32_t id = 0;

    for (id = 0; id < LDG_IO_HID_REPORT_ID_CUNT; id++)
    {
        len = ((uint32_t)state->bits[kind][id] + LDG_BYTE_BITS - LDG_IO_HID_STEP) / LDG_BYTE_BITS;
        if (len > best) { best = len; }
    }

    if (best > 0 && state->has_id == LDG_TRUTH_TRUE) { best += LDG_IO_HID_REPORT_ID_LEN; }

    return (uint16_t)best;
}

static uint8_t io_hid_skip(FILE *desc, uint32_t size)
{
    uint32_t idx = 0;

    for (idx = 0; idx < size; idx++) { if (fgetc(desc) == EOF) { return LDG_TRUTH_FALSE; } }

    return LDG_TRUTH_TRUE;
}

static uint32_t io_hid_desc_rd(const char *node, ldg_io_hid_info_t *out)
{
    char path[LDG_IO_HID_SYSFS_MAX] = LDG_ARR_ZERO_INIT;
    io_hid_desc_state_t state = LDG_STRUCT_ZERO_INIT;
    FILE *desc = 0x0;
    uint64_t len = 0;
    uint32_t size = 0;
    uint32_t val = 0;
    uint32_t idx = 0;
    int32_t prefix = 0;
    int32_t byte = 0;

    if (ldg_str_fmt(path, LDG_IO_HID_SYSFS_MAX, &len, "/sys/class/hidraw/%.32s/device/report_descriptor", node) != LDG_ERR_AOK) { return LDG_ERR_NOT_FOUND; }

    desc = fopen(path, LDG_IO_HID_RD_BIN_MODE);
    if (!desc) { return LDG_ERR_IO_NOT_FOUND; }

    while ((prefix = fgetc(desc)) != EOF)
    {
        if (prefix == LDG_IO_HID_ITEM_LONG)
        {
            byte = fgetc(desc);
            if (byte == EOF) { break; }

            if (io_hid_skip(desc, (uint32_t)byte + LDG_IO_HID_STEP) != LDG_TRUTH_TRUE) { break; }

            continue;
        }

        size = (uint32_t)prefix & LDG_IO_HID_ITEM_SIZE_MASK;
        if (size == LDG_IO_HID_ITEM_SIZE_WIDE_CODE) { size = LDG_IO_HID_ITEM_SIZE_WIDE; }

        val = 0;
        for (idx = 0; idx < size; idx++)
        {
            byte = fgetc(desc);
            if (byte == EOF) { break; }

            val |= ((uint32_t)byte & LDG_BYTE_MASK) << (LDG_BYTE_BITS * idx);
        }

        if (idx != size) { break; }

        io_hid_item_take(&state, (uint32_t)prefix, size, val, out);
    }

    if (LDG_UNLIKELY(fclose(desc) != 0)) { return LDG_ERR_IO_CLOSE; }

    out->in_len = io_hid_len_get(&state, LDG_IO_HID_KIND_IN);
    out->out_len = io_hid_len_get(&state, LDG_IO_HID_KIND_OUT);
    out->feature_len = io_hid_len_get(&state, LDG_IO_HID_KIND_FEATURE);

    return LDG_ERR_AOK;
}

uint32_t ldg_io_hid_list(ldg_io_hid_info_t *out, uint32_t cap, uint32_t *out_cunt)
{
    ldg_io_hid_info_t entry = LDG_STRUCT_ZERO_INIT;
    char node[LDG_IO_HID_SYSFS_MAX] = LDG_ARR_ZERO_INIT;
    uint64_t len = 0;
    uint32_t idx = 0;
    uint32_t total = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out_cunt)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_cunt = 0;

    if (LDG_UNLIKELY(!out && cap != 0)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(out && cap == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    for (idx = 0; idx < LDG_IO_HID_NODE_MAX; idx++)
    {
        if (ldg_str_fmt(node, LDG_IO_HID_SYSFS_MAX, &len, "hidraw%u32", idx) != LDG_ERR_AOK) { continue; }

        ret = ldg_mem_secure_zero(&entry, (uint64_t)sizeof(ldg_io_hid_info_t));
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

        ret = io_hid_uevent_rd(node, &entry);
        if (LDG_UNLIKELY(ret == LDG_ERR_IO_CLOSE)) { return ret; }

        if (ret != LDG_ERR_AOK) { continue; }

        if (!out)
        {
            total += LDG_IO_HID_STEP;
            continue;
        }

        ret = io_hid_desc_rd(node, &entry);
        if (LDG_UNLIKELY(ret == LDG_ERR_IO_CLOSE)) { return ret; }

        if (ldg_str_fmt(entry.path, LDG_IO_HID_PATH_MAX, &len, "/dev/%.32s", node) != LDG_ERR_AOK) { continue; }

        if (total < cap) { out[total] = entry; }

        total++;
    }

    if (!out)
    {
        *out_cunt = total;
        return LDG_ERR_AOK;
    }

    *out_cunt = (total > cap) ? cap : total;

    if (total > cap) { return LDG_ERR_FULL; }

    return LDG_ERR_AOK;
}

uint32_t ldg_io_hid_open(const char *path, ldg_io_hid_t *out)
{
    ldg_io_hid_info_t info = LDG_STRUCT_ZERO_INIT;
    uint64_t sep = 0;
    int32_t fd = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!path || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_mem_secure_zero(out, (uint64_t)sizeof(ldg_io_hid_t));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    out->handle = LDG_IO_HID_HANDLE_NONE;
    out->rd_evt = LDG_IO_HID_HANDLE_NONE;
    out->wr_evt = LDG_IO_HID_HANDLE_NONE;

    if (LDG_UNLIKELY(ldg_str_char_last_find(path, LDG_IO_HID_PATH_SEP, LDG_IO_HID_PATH_MAX, &sep) != LDG_ERR_AOK)) { return LDG_ERR_FUNC_ARG_INVALID; }

    ret = io_hid_desc_rd(&path[sep + LDG_IO_HID_STEP], &info);
    if (LDG_UNLIKELY(ret == LDG_ERR_IO_CLOSE)) { return ret; }

    fd = (int32_t)open(path, O_RDWR | O_NONBLOCK | O_CLOEXEC);
    if (LDG_UNLIKELY(fd < 0)) { return io_hid_errno_map(LDG_ERR_IO_OPEN); }

    out->handle = (uint64_t)(uint32_t)fd;
    out->in_len = info.in_len;
    out->out_len = info.out_len;
    out->feature_len = info.feature_len;
    out->open = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

uint32_t ldg_io_hid_close(ldg_io_hid_t *hid)
{
    int32_t fd = 0;

    if (LDG_UNLIKELY(!hid)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (hid->handle == LDG_IO_HID_HANDLE_NONE) { return LDG_ERR_AOK; }

    fd = (int32_t)hid->handle;
    hid->handle = LDG_IO_HID_HANDLE_NONE;
    hid->open = LDG_TRUTH_FALSE;

    if (LDG_UNLIKELY(close(fd) != 0)) { return LDG_ERR_IO_CLOSE; }

    return LDG_ERR_AOK;
}

uint32_t ldg_io_hid_rd(ldg_io_hid_t *hid, ldg_byte_t *buff, uint64_t cap, uint64_t timeout, uint64_t *out_got)
{
    struct pollfd pfd = LDG_STRUCT_ZERO_INIT;
    int64_t got = 0;
    int32_t wait = LDG_IO_HID_WAIT_FOREVER;
    int32_t ready = 0;

    if (LDG_UNLIKELY(!hid || !buff || !out_got)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_got = 0;

    if (LDG_UNLIKELY(cap == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(hid->handle == LDG_IO_HID_HANDLE_NONE)) { return LDG_ERR_CLOSED; }

    if (timeout <= INT32_MAX) { wait = (int32_t)timeout; }

    pfd.fd = (int32_t)hid->handle;
    pfd.events = POLLIN;

    ready = (int32_t)poll(&pfd, LDG_IO_HID_POLL_FD_CUNT, wait);
    if (ready == 0) { return LDG_ERR_TIMEOUT; }

    if (LDG_UNLIKELY(ready < 0)) { return io_hid_errno_map(LDG_ERR_IO_RD); }

    if (LDG_UNLIKELY((pfd.revents & (POLLERR | POLLHUP | POLLNVAL)) != 0 && (pfd.revents & POLLIN) == 0)) { return LDG_ERR_CLOSED; }

    got = (int64_t)read((int32_t)hid->handle, buff, cap);
    if (LDG_UNLIKELY(got < 0)) { return io_hid_errno_map(LDG_ERR_IO_RD); }

    if (LDG_UNLIKELY(got == 0)) { return LDG_ERR_CLOSED; }

    *out_got = (uint64_t)got;

    return LDG_ERR_AOK;
}

uint32_t ldg_io_hid_wr(ldg_io_hid_t *hid, const ldg_byte_t *buff, uint64_t len, uint64_t *out_sent)
{
    int64_t sent = 0;

    if (LDG_UNLIKELY(!hid || !buff || !out_sent)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_sent = 0;

    if (LDG_UNLIKELY(len == 0 || len > LDG_IO_HID_REPORT_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(hid->handle == LDG_IO_HID_HANDLE_NONE)) { return LDG_ERR_CLOSED; }

    sent = (int64_t)write((int32_t)hid->handle, buff, len);
    if (LDG_UNLIKELY(sent < 0)) { return io_hid_errno_map(LDG_ERR_IO_WR); }

    *out_sent = (uint64_t)sent;

    return LDG_ERR_AOK;
}

uint32_t ldg_io_hid_feature_get(ldg_io_hid_t *hid, ldg_byte_t *buff, uint64_t cap, uint64_t *out_got)
{
    int32_t got = 0;

    if (LDG_UNLIKELY(!hid || !buff || !out_got)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_got = 0;

    if (LDG_UNLIKELY(cap == 0 || cap > LDG_IO_HID_REPORT_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(hid->handle == LDG_IO_HID_HANDLE_NONE)) { return LDG_ERR_CLOSED; }

    got = (int32_t)ioctl((int32_t)hid->handle, HIDIOCGFEATURE(cap), buff);
    if (LDG_UNLIKELY(got < 0)) { return io_hid_errno_map(LDG_ERR_IO_RD); }

    *out_got = (uint64_t)(uint32_t)got;

    return LDG_ERR_AOK;
}

uint32_t ldg_io_hid_feature_set(ldg_io_hid_t *hid, const ldg_byte_t *buff, uint64_t len)
{
    if (LDG_UNLIKELY(!hid || !buff)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(len == 0 || len > LDG_IO_HID_REPORT_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(hid->handle == LDG_IO_HID_HANDLE_NONE)) { return LDG_ERR_CLOSED; }

    if (LDG_UNLIKELY(ioctl((int32_t)hid->handle, HIDIOCSFEATURE(len), buff) < 0)) { return io_hid_errno_map(LDG_ERR_IO_WR); }

    return LDG_ERR_AOK;
}
