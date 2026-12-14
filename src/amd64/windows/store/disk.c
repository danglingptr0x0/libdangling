#include <fcntl.h>
#include <io.h>
#include <windows.h>
#include <winioctl.h>

#include <dangling/core/err.h>
#include "../../../none/none/store/disk.h"

#define LDG_STORE_DISK_SHARE (FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE)

static uint32_t disk_err_get(DWORD state, uint32_t fallback)
{
    switch (state)
    {
        case ERROR_FILE_NOT_FOUND:
        case ERROR_PATH_NOT_FOUND:
            return LDG_ERR_IO_NOT_FOUND;
        case ERROR_ALREADY_EXISTS:
        case ERROR_FILE_EXISTS:
            return LDG_ERR_EXISTS;
        case ERROR_DIRECTORY:
            return LDG_ERR_IO_NOT_DIR;
        case ERROR_ACCESS_DENIED:
            return LDG_ERR_IO_PERM;
        case ERROR_SHARING_VIOLATION:
        case ERROR_LOCK_VIOLATION:
            return LDG_ERR_BUSY;
        case ERROR_DISK_FULL:
        case ERROR_HANDLE_DISK_FULL:
            return LDG_ERR_FULL;
        case ERROR_INVALID_FUNCTION:
        case ERROR_NOT_SUPPORTED:
            return LDG_ERR_UNSUPPORTED;
        default:
            return fallback;
    }
}

uint32_t ldg_store_disk_close(ldg_io_file_t *file)
{
    int32_t fd = file->handle;

    file->handle = LDG_IO_FILE_HANDLE_NONE;
    if (fd < 0) { return LDG_ERR_AOK; }

    if (LDG_UNLIKELY(_close(fd) < 0)) { return LDG_ERR_IO_CLOSE; }

    return LDG_ERR_AOK;
}

uint32_t ldg_store_disk_open(const char *path, uint32_t flags, ldg_io_file_t *out)
{
    BY_HANDLE_FILE_INFORMATION info = LDG_STRUCT_ZERO_INIT;
    HANDLE handle = INVALID_HANDLE_VALUE;
    DWORD create = OPEN_EXISTING;
    DWORD access = GENERIC_READ;
    DWORD done = 0;
    DWORD state = 0;
    int32_t mode = _O_RDONLY;
    uint32_t ret = LDG_ERR_AOK;

    out->handle = LDG_IO_FILE_HANDLE_NONE;
    switch (flags & LDG_IO_RD_WR)
    {
        case LDG_IO_RD_ONLY:
            break;
        case LDG_IO_WR_ONLY:
            access = GENERIC_WRITE | FILE_READ_ATTRIBUTES;
            mode = _O_WRONLY;
            break;
        case LDG_IO_RD_WR:
            access = GENERIC_READ | GENERIC_WRITE;
            mode = _O_RDWR;
            break;
        default:
            return LDG_ERR_FUNC_ARG_INVALID;
    }
    if (flags & LDG_IO_CREATE) { create = OPEN_ALWAYS; }

    if (flags & LDG_IO_EXCLUSIVE) { create = CREATE_NEW; }

    handle = CreateFileA(path, access, LDG_STORE_DISK_SHARE, 0x0, create, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, 0x0);
    if (LDG_UNLIKELY(handle == INVALID_HANDLE_VALUE)) { return disk_err_get(GetLastError(), LDG_ERR_IO_OPEN); }

    if (LDG_UNLIKELY(!GetFileInformationByHandle(handle, &info))) { ret = disk_err_get(GetLastError(), LDG_ERR_IO_OPEN); }
    else if (LDG_UNLIKELY(GetFileType(handle) != FILE_TYPE_DISK || (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)))) { ret = LDG_ERR_IO_FMT; }
    else if (LDG_UNLIKELY(mode != _O_RDONLY && info.nNumberOfLinks != 1)) { ret = LDG_ERR_INVALID; }
    else if ((flags & LDG_IO_TRUNCATE) && !SetEndOfFile(handle)) { ret = disk_err_get(GetLastError(), LDG_ERR_IO_WR); }

    if (ret == LDG_ERR_AOK && (flags & LDG_STORE_DISK_SPARSE) && !(info.dwFileAttributes & FILE_ATTRIBUTE_SPARSE_FILE)) { if (!DeviceIoControl(handle, FSCTL_SET_SPARSE, 0x0, 0, 0x0, 0, &done, 0x0))
        {
            state = GetLastError();
            if (state != ERROR_INVALID_FUNCTION && state != ERROR_NOT_SUPPORTED && state != ERROR_INVALID_PARAMETER) { ret = disk_err_get(state, LDG_ERR_IO_WR); }
        }
    }

    if (ret == LDG_ERR_AOK)
    {
        out->handle = _open_osfhandle((intptr_t)handle, mode | _O_BINARY | _O_NOINHERIT);
        if (out->handle >= 0) { return LDG_ERR_AOK; }

        ret = LDG_ERR_IO_OPEN;
    }

    if (LDG_UNLIKELY(!CloseHandle(handle))) { return LDG_ERR_IO_CLOSE; }

    return ret;
}

uint32_t ldg_store_disk_lock_open(const char *path, ldg_io_file_t *out)
{
    OVERLAPPED range = LDG_STRUCT_ZERO_INIT;
    uint32_t res = 0;
    uint32_t ret = 0;

    res = ldg_store_disk_open(path, LDG_IO_CREATE | LDG_IO_RD_WR, out);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LockFileEx((HANDLE)_get_osfhandle(out->handle), LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY, 0, MAXDWORD, MAXDWORD, &range)) { return LDG_ERR_AOK; }

    ret = disk_err_get(GetLastError(), LDG_ERR_IO_OPEN);
    res = ldg_store_disk_close(out);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ret;
}

uint32_t ldg_store_disk_path_get(const char *path, char *out)
{
    DWORD len = 0;

    if (LDG_UNLIKELY(!path[0])) { return LDG_ERR_FUNC_ARG_INVALID; }

    len = GetFullPathNameA(path, LDG_IO_PATH_MAX, out, 0x0);
    if (LDG_UNLIKELY(!len)) { return disk_err_get(GetLastError(), LDG_ERR_IO_OPEN); }

    if (LDG_UNLIKELY(len >= LDG_IO_PATH_MAX)) { return LDG_ERR_MEM_STR_TRUNC; }

    return LDG_ERR_AOK;
}

uint32_t ldg_store_disk_dir_sync(const char *dir)
{
    HANDLE handle = INVALID_HANDLE_VALUE;
    uint32_t ret = LDG_ERR_AOK;

    handle = CreateFileA(dir, GENERIC_READ | GENERIC_WRITE, LDG_STORE_DISK_SHARE, 0x0, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, 0x0);
    if (LDG_UNLIKELY(handle == INVALID_HANDLE_VALUE)) { return disk_err_get(GetLastError(), LDG_ERR_IO_OPEN); }

    if (LDG_UNLIKELY(!FlushFileBuffers(handle))) { ret = disk_err_get(GetLastError(), LDG_ERR_IO_FLUSH); }

    if (LDG_UNLIKELY(!CloseHandle(handle))) { return LDG_ERR_IO_CLOSE; }

    return ret;
}

uint32_t ldg_store_disk_dir_each(const char *dir, void *buff, uint32_t cap, uint32_t (*cb)(void *user, const char *name), void *user)
{
    WIN32_FIND_DATAA entry = LDG_STRUCT_ZERO_INIT;
    HANDLE handle = INVALID_HANDLE_VALUE;
    DWORD state = 0;
    uint32_t ret = 0;

    ret = ldg_io_path_join(dir, "*", buff, cap);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    handle = FindFirstFileA(buff, &entry);
    if (LDG_UNLIKELY(handle == INVALID_HANDLE_VALUE))
    {
        state = GetLastError();
        if (state == ERROR_FILE_NOT_FOUND) { return LDG_ERR_AOK; }

        return disk_err_get(state, LDG_ERR_IO_OPEN);
    }

    do
    {
        ret = cb(user, entry.cFileName);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { break; }
    } while (FindNextFileA(handle, &entry));
    if (ret == LDG_ERR_AOK)
    {
        state = GetLastError();
        if (LDG_UNLIKELY(state != ERROR_NO_MORE_FILES)) { ret = disk_err_get(state, LDG_ERR_IO_RD); }
    }

    if (LDG_UNLIKELY(!FindClose(handle))) { return LDG_ERR_IO_CLOSE; }

    return ret;
}

uint32_t ldg_store_disk_block_ck(const char *dir, uint32_t stride, char *scratch)
{
    DWORD sectors = 0;
    DWORD sector_size = 0;
    DWORD avail = 0;
    DWORD total = 0;
    uint64_t unit = 0;

    if (LDG_UNLIKELY(!GetVolumePathNameA(dir, scratch, LDG_IO_PATH_MAX))) { return disk_err_get(GetLastError(), LDG_ERR_IO_OPEN); }

    if (LDG_UNLIKELY(!GetDiskFreeSpaceA(scratch, &sectors, &sector_size, &avail, &total))) { return disk_err_get(GetLastError(), LDG_ERR_IO_OPEN); }

    unit = (uint64_t)sectors * sector_size;
    if (LDG_UNLIKELY(!unit || stride % unit)) { return LDG_ERR_UNSUPPORTED; }

    return LDG_ERR_AOK;
}

uint32_t ldg_store_disk_prefix_reclaim(ldg_io_file_t *file, uint64_t end)
{
    HANDLE handle = (HANDLE)_get_osfhandle(file->handle);
    BY_HANDLE_FILE_INFORMATION info = LDG_STRUCT_ZERO_INIT;
    FILE_ZERO_DATA_INFORMATION range = LDG_STRUCT_ZERO_INIT;
    LARGE_INTEGER size = LDG_STRUCT_ZERO_INIT;
    DWORD done = 0;

    if (!end) { return LDG_ERR_AOK; }

    if (LDG_UNLIKELY(!GetFileInformationByHandle(handle, &info))) { return disk_err_get(GetLastError(), LDG_ERR_IO_RD); }

    if (!(info.dwFileAttributes & FILE_ATTRIBUTE_SPARSE_FILE)) { return LDG_ERR_AOK; }

    if (LDG_UNLIKELY(!GetFileSizeEx(handle, &size))) { return disk_err_get(GetLastError(), LDG_ERR_IO_RD); }

    if (end > (uint64_t)size.QuadPart) { end = (uint64_t)size.QuadPart; }

    range.BeyondFinalZero.QuadPart = (int64_t)end;
    if (LDG_UNLIKELY(!DeviceIoControl(handle, FSCTL_SET_ZERO_DATA, &range, sizeof(range), 0x0, 0, &done, 0x0))) { return disk_err_get(GetLastError(), LDG_ERR_IO_WR); }

    return LDG_ERR_AOK;
}

uint32_t ldg_store_disk_replace(const char *temp, const char *path)
{
    if (LDG_UNLIKELY(!MoveFileExA(temp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))) { return disk_err_get(GetLastError(), LDG_ERR_IO_WR); }

    return LDG_ERR_AOK;
}
