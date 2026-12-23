#include <dangling/core/bits.h>
#include <dangling/core/err.h>
#include <dangling/io/dir.h>
#include "disk.h"

#define LDG_STORE_DIR_OWNER_ACCESS 0700

uint32_t ldg_store_disk_rd(ldg_io_file_t *file, void *dst, uint64_t len)
{
    uint8_t *pos = dst;
    uint64_t part = 0;
    uint64_t done = 0;
    uint32_t res = 0;

    while (len)
    {
        part = len;
        if (part > INT32_MAX) { part = INT32_MAX; }

        res = ldg_io_file_rd(file, pos, part, &done);
        if (res == LDG_ERR_INTERRUPTED) { continue; }

        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        if (LDG_UNLIKELY(!done)) { return LDG_ERR_IO_FMT; }

        pos += done;
        len -= done;
    }
    return LDG_ERR_AOK;
}

uint32_t ldg_store_disk_wr(ldg_io_file_t *file, const void *src, uint64_t len)
{
    const uint8_t *pos = src;
    uint64_t part = 0;
    uint64_t done = 0;
    uint32_t res = 0;

    while (len)
    {
        part = len;
        if (part > INT32_MAX) { part = INT32_MAX; }

        res = ldg_io_file_wr(file, pos, part, &done);
        if (res == LDG_ERR_INTERRUPTED) { continue; }

        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        if (LDG_UNLIKELY(!done)) { return LDG_ERR_IO_WR; }

        pos += done;
        len -= done;
    }
    return LDG_ERR_AOK;
}

uint32_t ldg_store_disk_lock(const char *path, const char *dir, ldg_io_file_t *out)
{
    uint32_t res = 0;
    uint32_t ret = 0;

    res = ldg_store_disk_lock_open(path, out);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    ret = ldg_store_disk_dir_sync(dir);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        res = ldg_store_disk_close(out);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    return ret;
}

uint32_t ldg_store_disk_dir_create(const char *dir, char *buff)
{
    ldg_io_info_t info = LDG_STRUCT_ZERO_INIT;
    uint32_t res = 0;

    res = ldg_io_dir_create(dir, LDG_STORE_DIR_OWNER_ACCESS);
    if (res == LDG_ERR_EXISTS)
    {
        res = ldg_io_path_info_get(dir, &info);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        if (LDG_UNLIKELY(!info.is_dir)) { return LDG_ERR_IO_NOT_DIR; }
    }
    else if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_io_path_parent_get(dir, buff, LDG_IO_PATH_MAX);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ldg_store_disk_dir_sync(buff);
}

uint32_t ldg_store_disk_publish(const char *temp, const char *path, const char *dir, uint8_t *uncertain)
{
    uint32_t res = 0;

    *uncertain = LDG_TRUTH_FALSE;
    res = ldg_store_disk_replace(temp, path);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK))
    {
        if (res == LDG_ERR_IO_WR || res == LDG_ERR_IO_FLUSH) { *uncertain = LDG_TRUTH_TRUE; }

        return res;
    }

    res = ldg_store_disk_dir_sync(dir);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { *uncertain = LDG_TRUTH_TRUE; }

    return res;
}

uint32_t ldg_store_disk_crc_nibble_get(uint32_t crc, const void *data, uint64_t len, uint32_t *out)
{
    static const uint32_t nibble[] = {
        0x00000000U, 0x105ec76fU, 0x20bd8edeU, 0x30e349b1U, 0x417b1dbcU, 0x5125dad3U, 0x61c69362U, 0x7198540dU, 0x82f63b78U, 0x92a8fc17U, 0xa24bb5a6U, 0xb21572c9U, 0xc38d26c4U, 0xd3d3e1abU, 0xe330a81aU, 0xf36e6f75U
    };
    const uint8_t *pos = data;

    if (LDG_UNLIKELY(!out || (!data && len))) { return LDG_ERR_FUNC_ARG_NULL; }

    crc = ~crc;
    while (len)
    {
        crc ^= *pos++;
        crc = nibble[crc & LDG_NIBBLE_MASK] ^ (crc >> LDG_NIBBLE_BITS);
        crc = nibble[crc & LDG_NIBBLE_MASK] ^ (crc >> LDG_NIBBLE_BITS);
        len--;
    }

    *out = ~crc;

    return LDG_ERR_AOK;
}
