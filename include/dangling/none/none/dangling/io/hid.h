#ifndef LDG_IO_HID_H
#define LDG_IO_HID_H

#include <stdint.h>

#include <dangling/core/macros.h>
#include <dangling/core/types.h>

#define LDG_IO_HID_PATH_MAX 256
#define LDG_IO_HID_NAME_MAX 128
#define LDG_IO_HID_REPORT_MAX 4096
#define LDG_IO_HID_HANDLE_NONE UINT64_MAX

typedef enum ldg_io_hid_bus
{
    LDG_IO_HID_BUS_UNKNOWN = 0,
    LDG_IO_HID_BUS_USB,
    LDG_IO_HID_BUS_BT
} ldg_io_hid_bus_t;

typedef struct ldg_io_hid_info
{
    char path[LDG_IO_HID_PATH_MAX];
    char name[LDG_IO_HID_NAME_MAX];
    uint16_t vid;
    uint16_t pid;
    uint16_t usage_page;
    uint16_t usage;
    uint16_t in_len;
    uint16_t out_len;
    uint16_t feature_len;
    uint8_t bus;
    uint8_t pudding[1];
} ldg_io_hid_info_t;

typedef struct ldg_io_hid
{
    uint64_t handle;
    uint64_t rd_evt;
    uint64_t wr_evt;
    uint16_t in_len;
    uint16_t out_len;
    uint16_t feature_len;
    uint8_t open;
    uint8_t pudding[1];
} ldg_io_hid_t;

LDG_EXPORT uint32_t ldg_io_hid_list(ldg_io_hid_info_t *out, uint32_t cap, uint32_t *out_cunt);
LDG_EXPORT uint32_t ldg_io_hid_open(const char *path, ldg_io_hid_t *out);
LDG_EXPORT uint32_t ldg_io_hid_close(ldg_io_hid_t *hid);
LDG_EXPORT uint32_t ldg_io_hid_rd(ldg_io_hid_t *hid, ldg_byte_t *buff, uint64_t cap, uint64_t timeout, uint64_t *out_got);
LDG_EXPORT uint32_t ldg_io_hid_wr(ldg_io_hid_t *hid, const ldg_byte_t *buff, uint64_t len, uint64_t *out_sent);
LDG_EXPORT uint32_t ldg_io_hid_feature_get(ldg_io_hid_t *hid, ldg_byte_t *buff, uint64_t cap, uint64_t *out_got);
LDG_EXPORT uint32_t ldg_io_hid_feature_set(ldg_io_hid_t *hid, const ldg_byte_t *buff, uint64_t len);

#endif
