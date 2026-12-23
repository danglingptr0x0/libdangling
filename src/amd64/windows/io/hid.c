#include <windows.h>
#include <setupapi.h>
#include <hidsdi.h>
#include <hidpi.h>

#define LDG_IO_HID_DETAIL_CAP 2048
#define LDG_IO_HID_WPATH_MAX 512
#define LDG_IO_HID_NAME_WCAP 128
#define LDG_IO_HID_NO_FLAG 0
#define LDG_IO_HID_STEP 1
#define LDG_IO_HID_WSTR_TERM L'\0'
#define LDG_IO_HID_UTF8_TERMINATED (-1)
#define LDG_IO_HID_WR_TIMEOUT 1000
#define LDG_IO_HID_BT_CLASSIC_TAG "{00001124-"
#define LDG_IO_HID_BT_LE_TAG "{00001812-"
#define LDG_IO_HID_USB_TAG "#vid_"
#define LDG_IO_HID_CASE_GAP ('a' - 'A')

#include <dangling/io/hid.h>
#include <dangling/mem/secure.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/str/str.h>

static uint32_t io_hid_win_err_map(DWORD code, uint32_t fallback)
{
    if (code == ERROR_ACCESS_DENIED) { return LDG_ERR_IO_PERM; }

    if (code == ERROR_FILE_NOT_FOUND || code == ERROR_PATH_NOT_FOUND) { return LDG_ERR_IO_NOT_FOUND; }

    if (code == ERROR_SHARING_VIOLATION) { return LDG_ERR_BUSY; }

    if (code == ERROR_DEVICE_NOT_CONNECTED || code == ERROR_INVALID_HANDLE || code == ERROR_BAD_COMMAND) { return LDG_ERR_CLOSED; }

    if (code == ERROR_OPERATION_ABORTED) { return LDG_ERR_CANCELED; }

    return fallback;
}

static uint32_t io_hid_utf8_cpy(const WCHAR *src, char *out, uint32_t cap)
{
    int32_t wrote = 0;

    out[0] = LDG_STR_TERM;

    wrote = WideCharToMultiByte(CP_UTF8, LDG_IO_HID_NO_FLAG, src, LDG_IO_HID_UTF8_TERMINATED, out, (int32_t)cap, 0x0, 0x0);
    if (LDG_UNLIKELY(wrote <= 0))
    {
        out[0] = LDG_STR_TERM;
        return LDG_ERR_MEM_STR_TRUNC;
    }

    out[cap - LDG_STR_TERM_SIZE] = LDG_STR_TERM;

    return LDG_ERR_AOK;
}

static uint32_t io_hid_wide_cpy(const char *src, WCHAR *out, uint32_t cap)
{
    int32_t wrote = 0;

    out[0] = LDG_IO_HID_WSTR_TERM;

    wrote = MultiByteToWideChar(CP_UTF8, LDG_IO_HID_NO_FLAG, src, LDG_IO_HID_UTF8_TERMINATED, out, (int32_t)cap);
    if (LDG_UNLIKELY(wrote <= 0))
    {
        out[0] = LDG_IO_HID_WSTR_TERM;
        return LDG_ERR_FUNC_ARG_INVALID;
    }

    out[cap - LDG_IO_HID_STEP] = LDG_IO_HID_WSTR_TERM;

    return LDG_ERR_AOK;
}

static uint8_t io_hid_bus_get(const char *path)
{
    char path_lower[LDG_IO_HID_PATH_MAX] = LDG_ARR_ZERO_INIT;
    uint64_t idx = 0;
    uint64_t at = 0;

    while (idx + LDG_STR_TERM_SIZE < LDG_IO_HID_PATH_MAX && path[idx] != LDG_STR_TERM)
    {
        path_lower[idx] = path[idx];
        if (ldg_char_upper_is((uint8_t)path[idx]) == LDG_TRUTH_TRUE) { path_lower[idx] = (char)(path[idx] + LDG_IO_HID_CASE_GAP); }

        idx++;
    }

    path_lower[idx] = LDG_STR_TERM;

    if (ldg_str_substring_find(path_lower, LDG_IO_HID_BT_CLASSIC_TAG, LDG_IO_HID_PATH_MAX, &at) == LDG_ERR_AOK) { return LDG_IO_HID_BUS_BT; }

    if (ldg_str_substring_find(path_lower, LDG_IO_HID_BT_LE_TAG, LDG_IO_HID_PATH_MAX, &at) == LDG_ERR_AOK) { return LDG_IO_HID_BUS_BT; }

    if (ldg_str_substring_find(path_lower, LDG_IO_HID_USB_TAG, LDG_IO_HID_PATH_MAX, &at) == LDG_ERR_AOK) { return LDG_IO_HID_BUS_USB; }

    return LDG_IO_HID_BUS_UNKNOWN;
}

static uint32_t io_hid_caps_rd(HANDLE dev, ldg_io_hid_info_t *out)
{
    PHIDP_PREPARSED_DATA preparsed = 0x0;
    HIDP_CAPS caps = LDG_STRUCT_ZERO_INIT;
    NTSTATUS status = 0;

    if (!HidD_GetPreparsedData(dev, &preparsed)) { return io_hid_win_err_map(GetLastError(), LDG_ERR_IO_RD); }

    status = HidP_GetCaps(preparsed, &caps);

    if (LDG_UNLIKELY(!HidD_FreePreparsedData(preparsed))) { return LDG_ERR_IO_CLOSE; }

    if (status != HIDP_STATUS_SUCCESS) { return LDG_ERR_IO_RD; }

    out->usage_page = (uint16_t)caps.UsagePage;
    out->usage = (uint16_t)caps.Usage;
    out->in_len = (uint16_t)caps.InputReportByteLength;
    out->out_len = (uint16_t)caps.OutputReportByteLength;
    out->feature_len = (uint16_t)caps.FeatureReportByteLength;

    return LDG_ERR_AOK;
}

static uint32_t io_hid_dev_rd(const WCHAR *wpath, ldg_io_hid_info_t *out)
{
    HIDD_ATTRIBUTES attr = LDG_STRUCT_ZERO_INIT;
    WCHAR name[LDG_IO_HID_NAME_WCAP] = LDG_ARR_ZERO_INIT;
    HANDLE dev = INVALID_HANDLE_VALUE;
    uint32_t ret = LDG_ERR_AOK;

    dev = CreateFileW(wpath, LDG_IO_HID_NO_FLAG, FILE_SHARE_READ | FILE_SHARE_WRITE, 0x0, OPEN_EXISTING, LDG_IO_HID_NO_FLAG, 0x0);
    if (dev == INVALID_HANDLE_VALUE) { return io_hid_win_err_map(GetLastError(), LDG_ERR_IO_OPEN); }

    attr.Size = (ULONG)sizeof(HIDD_ATTRIBUTES);

    if (HidD_GetAttributes(dev, &attr))
    {
        out->vid = (uint16_t)attr.VendorID;
        out->pid = (uint16_t)attr.ProductID;
        ret = io_hid_caps_rd(dev, out);
    }
    else { ret = io_hid_win_err_map(GetLastError(), LDG_ERR_IO_RD); }

    if (ret == LDG_ERR_AOK && HidD_GetProductString(dev, name, (ULONG)sizeof(name)))
    {
        name[LDG_IO_HID_NAME_WCAP - LDG_IO_HID_STEP] = LDG_IO_HID_WSTR_TERM;
        if (io_hid_utf8_cpy(name, out->name, LDG_IO_HID_NAME_MAX) != LDG_ERR_AOK) { out->name[0] = LDG_STR_TERM; }
    }

    if (LDG_UNLIKELY(!CloseHandle(dev))) { return LDG_ERR_IO_CLOSE; }

    return ret;
}

uint32_t ldg_io_hid_list(ldg_io_hid_info_t *out, uint32_t cap, uint32_t *out_cunt)
{
    GUID hid_class = LDG_STRUCT_ZERO_INIT;
    SP_DEVICE_INTERFACE_DATA iface = LDG_STRUCT_ZERO_INIT;
    DWORD detail_raw[LDG_IO_HID_DETAIL_CAP / sizeof(DWORD)] = LDG_ARR_ZERO_INIT;
    SP_DEVICE_INTERFACE_DETAIL_DATA_W *detail = (SP_DEVICE_INTERFACE_DETAIL_DATA_W *)detail_raw;
    ldg_io_hid_info_t entry = LDG_STRUCT_ZERO_INIT;
    HDEVINFO set = INVALID_HANDLE_VALUE;
    DWORD needed = 0;
    uint32_t idx = 0;
    uint32_t total = 0;
    uint32_t ret = LDG_ERR_AOK;

    if (LDG_UNLIKELY(!out_cunt)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_cunt = 0;

    if (LDG_UNLIKELY(!out && cap != 0)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(out && cap == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    HidD_GetHidGuid(&hid_class);

    set = SetupDiGetClassDevsW(&hid_class, 0x0, 0x0, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (LDG_UNLIKELY(set == INVALID_HANDLE_VALUE)) { return LDG_ERR_UNSUPPORTED; }

    iface.cbSize = (DWORD)sizeof(SP_DEVICE_INTERFACE_DATA);

    for (idx = 0; SetupDiEnumDeviceInterfaces(set, 0x0, &hid_class, idx, &iface); idx++)
    {
        detail->cbSize = (DWORD)sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);

        if (!SetupDiGetDeviceInterfaceDetailW(set, &iface, detail, (DWORD)sizeof(detail_raw), &needed, 0x0)) { continue; }

        ret = ldg_mem_secure_zero(&entry, (uint64_t)sizeof(ldg_io_hid_info_t));
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { break; }

        if (io_hid_utf8_cpy(detail->DevicePath, entry.path, LDG_IO_HID_PATH_MAX) != LDG_ERR_AOK) { continue; }

        ret = io_hid_dev_rd(detail->DevicePath, &entry);
        if (LDG_UNLIKELY(ret == LDG_ERR_IO_CLOSE)) { break; }

        ret = LDG_ERR_AOK;
        entry.bus = io_hid_bus_get(entry.path);

        if (entry.vid == 0 && entry.pid == 0) { continue; }

        if (total < cap) { out[total] = entry; }

        total++;
    }

    if (LDG_UNLIKELY(!SetupDiDestroyDeviceInfoList(set))) { return LDG_ERR_IO_CLOSE; }

    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (!out)
    {
        *out_cunt = total;
        return LDG_ERR_AOK;
    }

    *out_cunt = (total > cap) ? cap : total;

    if (total > cap) { return LDG_ERR_FULL; }

    return LDG_ERR_AOK;
}

uint32_t ldg_io_hid_close(ldg_io_hid_t *hid)
{
    uint8_t released = LDG_TRUTH_TRUE;

    if (LDG_UNLIKELY(!hid)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (hid->handle != LDG_IO_HID_HANDLE_NONE && !CloseHandle((HANDLE)(uintptr_t)hid->handle)) { released = LDG_TRUTH_FALSE; }

    if (hid->rd_evt != LDG_IO_HID_HANDLE_NONE && !CloseHandle((HANDLE)(uintptr_t)hid->rd_evt)) { released = LDG_TRUTH_FALSE; }

    if (hid->wr_evt != LDG_IO_HID_HANDLE_NONE && !CloseHandle((HANDLE)(uintptr_t)hid->wr_evt)) { released = LDG_TRUTH_FALSE; }

    hid->handle = LDG_IO_HID_HANDLE_NONE;
    hid->rd_evt = LDG_IO_HID_HANDLE_NONE;
    hid->wr_evt = LDG_IO_HID_HANDLE_NONE;
    hid->open = LDG_TRUTH_FALSE;

    if (LDG_UNLIKELY(released != LDG_TRUTH_TRUE)) { return LDG_ERR_IO_CLOSE; }

    return LDG_ERR_AOK;
}

uint32_t ldg_io_hid_open(const char *path, ldg_io_hid_t *out)
{
    ldg_io_hid_info_t info = LDG_STRUCT_ZERO_INIT;
    WCHAR wpath[LDG_IO_HID_WPATH_MAX] = LDG_ARR_ZERO_INIT;
    HANDLE dev = INVALID_HANDLE_VALUE;
    HANDLE evt = 0x0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!path || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_mem_secure_zero(out, (uint64_t)sizeof(ldg_io_hid_t));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    out->handle = LDG_IO_HID_HANDLE_NONE;
    out->rd_evt = LDG_IO_HID_HANDLE_NONE;
    out->wr_evt = LDG_IO_HID_HANDLE_NONE;

    ret = io_hid_wide_cpy(path, wpath, LDG_IO_HID_WPATH_MAX);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    dev = CreateFileW(wpath, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, 0x0, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, 0x0);
    if (LDG_UNLIKELY(dev == INVALID_HANDLE_VALUE)) { return io_hid_win_err_map(GetLastError(), LDG_ERR_IO_OPEN); }

    out->handle = (uint64_t)(uintptr_t)dev;

    ret = io_hid_caps_rd(dev, &info);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        if (ldg_io_hid_close(out) != LDG_ERR_AOK) { return LDG_ERR_IO_CLOSE; }

        return ret;
    }

    evt = CreateEventW(0x0, TRUE, FALSE, 0x0);
    if (LDG_UNLIKELY(!evt))
    {
        if (ldg_io_hid_close(out) != LDG_ERR_AOK) { return LDG_ERR_IO_CLOSE; }

        return LDG_ERR_IO_OPEN;
    }

    out->rd_evt = (uint64_t)(uintptr_t)evt;

    evt = CreateEventW(0x0, TRUE, FALSE, 0x0);
    if (LDG_UNLIKELY(!evt))
    {
        if (ldg_io_hid_close(out) != LDG_ERR_AOK) { return LDG_ERR_IO_CLOSE; }

        return LDG_ERR_IO_OPEN;
    }

    out->wr_evt = (uint64_t)(uintptr_t)evt;
    out->in_len = info.in_len;
    out->out_len = info.out_len;
    out->feature_len = info.feature_len;
    out->open = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

static uint32_t io_hid_overlapped_finish(HANDLE dev, OVERLAPPED *ov, DWORD wait, uint32_t fallback, DWORD *out_done)
{
    DWORD waited = 0;
    DWORD code = 0;

    *out_done = 0;

    waited = WaitForSingleObject(ov->hEvent, wait);
    if (waited == WAIT_OBJECT_0)
    {
        if (!GetOverlappedResult(dev, ov, out_done, FALSE)) { return io_hid_win_err_map(GetLastError(), fallback); }

        return LDG_ERR_AOK;
    }

    if (!CancelIoEx(dev, ov))
    {
        code = GetLastError();
        if (LDG_UNLIKELY(code != ERROR_NOT_FOUND)) { return io_hid_win_err_map(code, fallback); }
    }

    if (GetOverlappedResult(dev, ov, out_done, TRUE)) { return LDG_ERR_AOK; }

    code = GetLastError();
    if (code == ERROR_OPERATION_ABORTED && waited == WAIT_TIMEOUT) { return LDG_ERR_TIMEOUT; }

    return io_hid_win_err_map(code, fallback);
}

uint32_t ldg_io_hid_rd(ldg_io_hid_t *hid, ldg_byte_t *buff, uint64_t cap, uint64_t timeout, uint64_t *out_got)
{
    OVERLAPPED ov = LDG_STRUCT_ZERO_INIT;
    HANDLE dev = INVALID_HANDLE_VALUE;
    DWORD got = 0;
    DWORD wait = INFINITE;
    DWORD code = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!hid || !buff || !out_got)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_got = 0;

    if (LDG_UNLIKELY(hid->handle == LDG_IO_HID_HANDLE_NONE)) { return LDG_ERR_CLOSED; }

    if (LDG_UNLIKELY(cap == 0 || cap < hid->in_len)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (timeout < INFINITE) { wait = (DWORD)timeout; }

    dev = (HANDLE)(uintptr_t)hid->handle;
    ov.hEvent = (HANDLE)(uintptr_t)hid->rd_evt;

    if (LDG_UNLIKELY(!ResetEvent(ov.hEvent))) { return LDG_ERR_IO_RD; }

    if (!ReadFile(dev, buff, (DWORD)hid->in_len, &got, &ov))
    {
        code = GetLastError();
        if (LDG_UNLIKELY(code != ERROR_IO_PENDING)) { return io_hid_win_err_map(code, LDG_ERR_IO_RD); }

        ret = io_hid_overlapped_finish(dev, &ov, wait, LDG_ERR_IO_RD, &got);
        if (ret != LDG_ERR_AOK) { return ret; }
    }

    *out_got = (uint64_t)got;

    return LDG_ERR_AOK;
}

uint32_t ldg_io_hid_wr(ldg_io_hid_t *hid, const ldg_byte_t *buff, uint64_t len, uint64_t *out_sent)
{
    OVERLAPPED ov = LDG_STRUCT_ZERO_INIT;
    HANDLE dev = INVALID_HANDLE_VALUE;
    DWORD sent = 0;
    DWORD code = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!hid || !buff || !out_sent)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_sent = 0;

    if (LDG_UNLIKELY(len == 0 || len > LDG_IO_HID_REPORT_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(hid->handle == LDG_IO_HID_HANDLE_NONE)) { return LDG_ERR_CLOSED; }

    dev = (HANDLE)(uintptr_t)hid->handle;
    ov.hEvent = (HANDLE)(uintptr_t)hid->wr_evt;

    if (LDG_UNLIKELY(!ResetEvent(ov.hEvent))) { return LDG_ERR_IO_WR; }

    if (!WriteFile(dev, buff, (DWORD)len, &sent, &ov))
    {
        code = GetLastError();
        if (LDG_UNLIKELY(code != ERROR_IO_PENDING)) { return io_hid_win_err_map(code, LDG_ERR_IO_WR); }

        ret = io_hid_overlapped_finish(dev, &ov, LDG_IO_HID_WR_TIMEOUT, LDG_ERR_IO_WR, &sent);
        if (ret != LDG_ERR_AOK) { return ret; }
    }

    *out_sent = (uint64_t)sent;

    return LDG_ERR_AOK;
}

uint32_t ldg_io_hid_feature_get(ldg_io_hid_t *hid, ldg_byte_t *buff, uint64_t cap, uint64_t *out_got)
{
    if (LDG_UNLIKELY(!hid || !buff || !out_got)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_got = 0;

    if (LDG_UNLIKELY(hid->handle == LDG_IO_HID_HANDLE_NONE)) { return LDG_ERR_CLOSED; }

    if (LDG_UNLIKELY(cap == 0 || cap < hid->feature_len)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(!HidD_GetFeature((HANDLE)(uintptr_t)hid->handle, buff, (ULONG)hid->feature_len))) { return io_hid_win_err_map(GetLastError(), LDG_ERR_IO_RD); }

    *out_got = (uint64_t)hid->feature_len;

    return LDG_ERR_AOK;
}

uint32_t ldg_io_hid_feature_set(ldg_io_hid_t *hid, const ldg_byte_t *buff, uint64_t len)
{
    if (LDG_UNLIKELY(!hid || !buff)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(len == 0 || len > LDG_IO_HID_REPORT_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(hid->handle == LDG_IO_HID_HANDLE_NONE)) { return LDG_ERR_CLOSED; }

    if (LDG_UNLIKELY(!HidD_SetFeature((HANDLE)(uintptr_t)hid->handle, (PVOID)(uintptr_t)buff, (ULONG)len))) { return io_hid_win_err_map(GetLastError(), LDG_ERR_IO_WR); }

    return LDG_ERR_AOK;
}
