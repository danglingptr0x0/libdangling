#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/falloc.h>
#include <stdio.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>

#include <dangling/core/err.h>
#include "../../../none/none/store/disk.h"

#define LDG_STORE_FILE_OWNER_ACCESS 0600

static uint32_t disk_errno_get(uint32_t fallback)
{
    switch (errno)
    {
        case ENOENT:
            return LDG_ERR_IO_NOT_FOUND;
        case EEXIST:
            return LDG_ERR_EXISTS;
        case ENOTDIR:
            return LDG_ERR_IO_NOT_DIR;
        case EISDIR:
            return LDG_ERR_IO_IS_DIR;
        case EACCES:
        case EPERM:
        case EROFS:
            return LDG_ERR_IO_PERM;
        case ELOOP:
            return LDG_ERR_INVALID;
        case ENOSPC:
        case EDQUOT:
            return LDG_ERR_FULL;
        case ENAMETOOLONG:
            return LDG_ERR_MEM_STR_TRUNC;
        default:
            return fallback;
    }
}

uint32_t ldg_store_disk_close(ldg_io_file_t *file)
{
    int32_t fd = file->handle;

    file->handle = LDG_IO_FILE_HANDLE_NONE;
    if (fd < 0) { return LDG_ERR_AOK; }

    if (LDG_UNLIKELY(close(fd) < 0)) { return LDG_ERR_IO_CLOSE; }

    return LDG_ERR_AOK;
}

uint32_t ldg_store_disk_open(const char *path, uint32_t flags, ldg_io_file_t *out)
{
    struct stat info = LDG_STRUCT_ZERO_INIT;
    int32_t mode = O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK;
    uint32_t access = flags & LDG_IO_RD_WR;
    uint32_t ret = LDG_ERR_AOK;
    uint32_t res = 0;

    out->handle = LDG_IO_FILE_HANDLE_NONE;
    if (access == LDG_IO_RD_WR) { mode |= O_RDWR; }
    else if (access == LDG_IO_WR_ONLY) { mode |= O_WRONLY; }
    else if (LDG_UNLIKELY(access != LDG_IO_RD_ONLY)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (flags & LDG_IO_CREATE) { mode |= O_CREAT; }

    if (flags & LDG_IO_EXCLUSIVE) { mode |= O_EXCL; }

    do { out->handle = open(path, mode, LDG_STORE_FILE_OWNER_ACCESS); } while (out->handle < 0 && errno == EINTR);
    if (LDG_UNLIKELY(out->handle < 0)) { return disk_errno_get(LDG_ERR_IO_OPEN); }

    if (LDG_UNLIKELY(fstat(out->handle, &info) < 0)) { ret = disk_errno_get(LDG_ERR_IO_OPEN); }
    else if (LDG_UNLIKELY(!S_ISREG(info.st_mode))) { ret = LDG_ERR_IO_FMT; }
    else if (LDG_UNLIKELY(access != LDG_IO_RD_ONLY && info.st_nlink != 1)) { ret = LDG_ERR_INVALID; }
    else if (flags & LDG_IO_TRUNCATE) { ret = ldg_io_file_truncate(out, 0); }

    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        res = ldg_store_disk_close(out);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    return ret;
}

uint32_t ldg_store_disk_lock_open(const char *path, ldg_io_file_t *out)
{
    uint32_t res = 0;
    uint32_t ret = 0;
    int32_t state = 0;

    res = ldg_store_disk_open(path, LDG_IO_RD_WR | LDG_IO_CREATE, out);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    do { state = flock(out->handle, LOCK_EX | LOCK_NB); } while (state < 0 && errno == EINTR);
    if (state == 0) { return LDG_ERR_AOK; }

    if (errno == EWOULDBLOCK) { ret = LDG_ERR_BUSY; }
    else { ret = disk_errno_get(LDG_ERR_IO_OPEN); }

    res = ldg_store_disk_close(out);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ret;
}

uint32_t ldg_store_disk_path_get(const char *path, char *out)
{
    uint64_t len = strlen(path);
    uint64_t pos = 0;

    if (LDG_UNLIKELY(!len)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(len >= LDG_IO_PATH_MAX)) { return LDG_ERR_MEM_STR_TRUNC; }

    if (path[0] != '/')
    {
        if (LDG_UNLIKELY(!getcwd(out, LDG_IO_PATH_MAX))) { return disk_errno_get(LDG_ERR_IO_OPEN); }

        pos = strlen(out);
        if (out[pos - 1] != '/')
        {
            if (LDG_UNLIKELY(pos + len + 1 >= LDG_IO_PATH_MAX)) { return LDG_ERR_MEM_STR_TRUNC; }

            out[pos++] = '/';
        }
    }

    if (LDG_UNLIKELY(pos + len >= LDG_IO_PATH_MAX)) { return LDG_ERR_MEM_STR_TRUNC; }

    memcpy(out + pos, path, len + LDG_STR_TERM_SIZE);
    return LDG_ERR_AOK;
}

uint32_t ldg_store_disk_dir_sync(const char *dir)
{
    int32_t fd = LDG_IO_FILE_HANDLE_NONE;
    int32_t state = 0;
    uint32_t ret = LDG_ERR_AOK;

    do { fd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC); } while (fd < 0 && errno == EINTR);
    if (LDG_UNLIKELY(fd < 0)) { return disk_errno_get(LDG_ERR_IO_OPEN); }

    do { state = fsync(fd); } while (state < 0 && errno == EINTR);
    if (LDG_UNLIKELY(state < 0)) { if (errno == EINVAL || errno == EOPNOTSUPP) { ret = LDG_ERR_UNSUPPORTED; }
        else { ret = disk_errno_get(LDG_ERR_IO_FLUSH); } }

    if (LDG_UNLIKELY(close(fd) < 0)) { return LDG_ERR_IO_CLOSE; }

    return ret;
}

uint32_t ldg_store_disk_dir_each(const char *dir, void *buff, uint32_t cap, uint32_t (*cb)(void *user, const char *name), void *user)
{
    const struct dirent64 *entry = 0x0;
    uint8_t *start = buff;
    int32_t fd = LDG_IO_FILE_HANDLE_NONE;
    int64_t len = 0;
    uint32_t pos = 0;
    uint32_t ret = LDG_ERR_AOK;

    if (LDG_UNLIKELY(((uintptr_t)buff % __alignof__(struct dirent64)) != 0)) { return LDG_ERR_MEM_ALIGNMENT; }

    do { fd = open(dir, O_RDONLY | O_DIRECTORY | O_CLOEXEC); } while (fd < 0 && errno == EINTR);
    if (LDG_UNLIKELY(fd < 0)) { return disk_errno_get(LDG_ERR_IO_OPEN); }

    do
    {
        do { len = getdents64(fd, buff, cap); } while (len < 0 && errno == EINTR);
        if (LDG_UNLIKELY(len < 0)) { ret = disk_errno_get(LDG_ERR_IO_RD); }

        for (pos = 0; ret == LDG_ERR_AOK && pos < len; pos += entry->d_reclen)
        {
            entry = (const struct dirent64 *)(const void *)(start + pos);
            ret = cb(user, entry->d_name);
        }
    } while (len > 0 && ret == LDG_ERR_AOK);
    if (LDG_UNLIKELY(close(fd) < 0)) { return LDG_ERR_IO_CLOSE; }

    return ret;
}

uint32_t ldg_store_disk_block_ck(const char *dir, uint32_t stride, char *scratch)
{
    struct statvfs info = LDG_STRUCT_ZERO_INIT;

    if (LDG_UNLIKELY(!dir || !scratch)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(statvfs(dir, &info) < 0)) { return disk_errno_get(LDG_ERR_IO_OPEN); }

    if (LDG_UNLIKELY(!info.f_frsize || stride % info.f_frsize)) { return LDG_ERR_UNSUPPORTED; }

    return LDG_ERR_AOK;
}

uint32_t ldg_store_disk_prefix_reclaim(ldg_io_file_t *file, uint64_t end)
{
    int32_t state = 0;

    if (!end) { return LDG_ERR_AOK; }

    if (LDG_UNLIKELY(end > INT64_MAX)) { return LDG_ERR_OVERFLOW; }

    do { state = fallocate(file->handle, FALLOC_FL_PUNCH_HOLE | FALLOC_FL_KEEP_SIZE, 0, (off_t)end); } while (state < 0 && errno == EINTR);
    if (state == 0) { return LDG_ERR_AOK; }

    if (errno == EOPNOTSUPP || errno == ENOSYS) { return LDG_ERR_AOK; }

    return disk_errno_get(LDG_ERR_IO_WR);
}

uint32_t ldg_store_disk_replace(const char *temp, const char *path)
{
    if (LDG_UNLIKELY(rename(temp, path) < 0)) { return disk_errno_get(LDG_ERR_IO_WR); }

    return LDG_ERR_AOK;
}
