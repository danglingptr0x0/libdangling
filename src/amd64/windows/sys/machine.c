#include <stdint.h>
#include <windows.h>
#include <iphlpapi.h>

#define LDG_SYS_MACHINE_LIST_CUNT_ONLY_CAP 0
#define LDG_SYS_MACHINE_OS_NAME "Windows"
#define LDG_SYS_MACHINE_RELEASE_FMT "%u32.%u32.%u32"
#define LDG_SYS_MACHINE_CORE_LIB "ntdll.dll"
#define LDG_SYS_MACHINE_VER_SYM "RtlGetVersion"
#define LDG_SYS_MACHINE_ID_KEY "SOFTWARE\\Microsoft\\Cryptography"
#define LDG_SYS_MACHINE_ID_VAL "MachineGuid"
#define LDG_SYS_MACHINE_FIRMWARE_PROBE_NAME ""
#define LDG_SYS_MACHINE_FIRMWARE_PROBE_GUID "{00000000-0000-0000-0000-000000000000}"
#define LDG_SYS_MACHINE_FIRMWARE_PROBE_CAP 0
#define LDG_SYS_MACHINE_AC_OFFLINE 0
#define LDG_SYS_MACHINE_AC_ONLINE 1
#define LDG_SYS_MACHINE_BATTERY_ABSENT_FLAG 128
#define LDG_SYS_MACHINE_BATTERY_LVL_MAX 100
#define LDG_SYS_MACHINE_ORDER_PROBE 0x0102U
#define LDG_SYS_MACHINE_ORDER_LOW_BYTE 0x02U
#define LDG_SYS_MACHINE_PCI_MAKER_KEY "VEN_"
#define LDG_SYS_MACHINE_PCI_DEV_KEY "DEV_"
#define LDG_SYS_MACHINE_PCI_ID_LEN 4U
#define LDG_SYS_MACHINE_DISPLAY_ENUM_FLAGS 0

#include <dangling/sys/machine.h>
#include <dangling/sys/info.h>
#include <dangling/io/serial.h>
#include <dangling/io/hid.h>
#include <dangling/io/midi.h>
#include <dangling/time/time.h>
#include <dangling/mem/cpy.h>
#include <dangling/mem/secure.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/core/bits.h>
#include <dangling/str/str.h>
#include <dangling/str/fmt.h>

typedef LONG (WINAPI *ldg_sys_machine_ver_cb_t)(RTL_OSVERSIONINFOW *ver);

static void sys_machine_io_rd(ldg_sys_machine_io_t *out)
{
    uint64_t wide = 0;
    uint32_t narrow = 0;
    DWORD iface = 0;

    out->serial_cunt = (ldg_io_serial_port_list(0x0, LDG_SYS_MACHINE_LIST_CUNT_ONLY_CAP, &wide) == LDG_ERR_AOK) ? (uint32_t)wide : UINT32_MAX;
    out->hid_cunt = (ldg_io_hid_list(0x0, LDG_SYS_MACHINE_LIST_CUNT_ONLY_CAP, &narrow) == LDG_ERR_AOK) ? narrow : UINT32_MAX;
    out->midi_in_cunt = (ldg_io_midi_in_port_list(0x0, LDG_SYS_MACHINE_LIST_CUNT_ONLY_CAP, &wide) == LDG_ERR_AOK) ? (uint32_t)wide : UINT32_MAX;
    out->midi_out_cunt = (ldg_io_midi_out_port_list(0x0, LDG_SYS_MACHINE_LIST_CUNT_ONLY_CAP, &wide) == LDG_ERR_AOK) ? (uint32_t)wide : UINT32_MAX;
    out->kb_cunt = (ldg_sys_kb_list(0x0, LDG_SYS_MACHINE_LIST_CUNT_ONLY_CAP, &narrow) == LDG_ERR_AOK) ? narrow : UINT32_MAX;
    out->net_interface_cunt = (GetNumberOfInterfaces(&iface) == NO_ERROR) ? (uint32_t)iface : UINT32_MAX;
}

static uint32_t sys_machine_utc_offset_get(uint64_t *out)
{
    TIME_ZONE_INFORMATION zone = LDG_STRUCT_ZERO_INIT;
    DWORD mode = 0;
    int64_t bias = 0;

    *out = UINT64_MAX;

    mode = GetTimeZoneInformation(&zone);
    if (mode == TIME_ZONE_ID_INVALID) { return LDG_ERR_UNSUPPORTED; }

    bias = (int64_t)zone.Bias;

    if (mode == TIME_ZONE_ID_DAYLIGHT) { bias += (int64_t)zone.DaylightBias; }
    else if (mode == TIME_ZONE_ID_STANDARD) { bias += (int64_t)zone.StandardBias; }

    if (bias <= 0) { *out = (uint64_t)(-bias) * LDG_SECS_PER_MIN * LDG_NS_PER_SEC; }
    else { *out = LDG_SYS_MACHINE_UTC_OFFSET_WRAP - ((uint64_t)bias * LDG_SECS_PER_MIN * LDG_NS_PER_SEC); }

    return LDG_ERR_AOK;
}

static void sys_machine_time_rd(ldg_sys_machine_time_t *out)
{
    out->epoch = ldg_time_epoch_ns_get();

    if (ldg_time_monotonic_ns_get(&out->monotonic) != LDG_ERR_AOK) { out->monotonic = UINT64_MAX; }

    out->uptime = (uint64_t)GetTickCount64() * LDG_NS_PER_MS;
    out->boot_epoch = UINT64_MAX;

    if (out->epoch != UINT64_MAX && out->epoch >= out->uptime) { out->boot_epoch = out->epoch - out->uptime; }

    if (sys_machine_utc_offset_get(&out->utc_offset) != LDG_ERR_AOK) { out->utc_offset = UINT64_MAX; }
}

static uint32_t sys_machine_layer_rd(ldg_sys_machine_layer_info_t *out)
{
    RTL_OSVERSIONINFOW ver = LDG_STRUCT_ZERO_INIT;
    ldg_sys_machine_ver_cb_t ver_get = 0x0;
    FARPROC raw = 0x0;
    HMODULE core = 0x0;
    uint64_t len = 0;
    uint32_t ret = 0;

    out->kind = LDG_SYS_MACHINE_LAYER_OS;
    out->container = LDG_TRUTH_INDETERMINATE;

    ret = ldg_str_rbrcpy(out->os_name, LDG_SYS_MACHINE_OS_NAME, LDG_SYS_MACHINE_TXT_MAX);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    core = GetModuleHandleA(LDG_SYS_MACHINE_CORE_LIB);
    if (!core) { return LDG_ERR_UNSUPPORTED; }

    raw = GetProcAddress(core, LDG_SYS_MACHINE_VER_SYM);
    if (!raw) { return LDG_ERR_UNSUPPORTED; }

    ret = ldg_mem_cpy(&ver_get, &raw, sizeof(FARPROC));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ver.dwOSVersionInfoSize = sizeof(RTL_OSVERSIONINFOW);
    if (ver_get(&ver) != 0) { return LDG_ERR_UNSUPPORTED; }

    return ldg_str_fmt(out->kernel_release, LDG_SYS_MACHINE_TXT_MAX, &len, LDG_SYS_MACHINE_RELEASE_FMT, (uint32_t)ver.dwMajorVersion, (uint32_t)ver.dwMinorVersion, (uint32_t)ver.dwBuildNumber);
}

static uint32_t sys_machine_id_rd(char *out)
{
    DWORD size = LDG_SYS_MACHINE_TXT_MAX;

    out[0] = LDG_STR_TERM;

    if (RegGetValueA(HKEY_LOCAL_MACHINE, LDG_SYS_MACHINE_ID_KEY, LDG_SYS_MACHINE_ID_VAL, RRF_RT_REG_SZ, 0x0, out, &size) != ERROR_SUCCESS)
    {
        out[0] = LDG_STR_TERM;
        return LDG_ERR_NOT_FOUND;
    }

    out[LDG_SYS_MACHINE_TXT_MAX - LDG_STR_TERM_SIZE] = LDG_STR_TERM;

    return LDG_ERR_AOK;
}

static ldg_sys_machine_firmware_t sys_machine_firmware_get(void)
{
    if (GetFirmwareEnvironmentVariableA(LDG_SYS_MACHINE_FIRMWARE_PROBE_NAME, LDG_SYS_MACHINE_FIRMWARE_PROBE_GUID, 0x0, LDG_SYS_MACHINE_FIRMWARE_PROBE_CAP) != 0) { return LDG_SYS_MACHINE_FIRMWARE_UEFI; }

    if (GetLastError() == ERROR_INVALID_FUNCTION) { return LDG_SYS_MACHINE_FIRMWARE_BIOS; }

    return LDG_SYS_MACHINE_FIRMWARE_UEFI;
}

static void sys_machine_pwr_rd(ldg_sys_machine_t *out)
{
    SYSTEM_POWER_STATUS status = LDG_STRUCT_ZERO_INIT;

    out->pwr_src = LDG_SYS_MACHINE_PWR_SRC_INDETERMINATE;
    out->battery_lvl = UINT8_MAX;

    if (!GetSystemPowerStatus(&status)) { return; }

    if (status.ACLineStatus == LDG_SYS_MACHINE_AC_ONLINE) { out->pwr_src = LDG_SYS_MACHINE_PWR_SRC_AC; }
    else if (status.ACLineStatus == LDG_SYS_MACHINE_AC_OFFLINE) { out->pwr_src = LDG_SYS_MACHINE_PWR_SRC_BATTERY; }

    if ((status.BatteryFlag & LDG_SYS_MACHINE_BATTERY_ABSENT_FLAG) != 0) { return; }

    if (status.BatteryLifePercent <= LDG_SYS_MACHINE_BATTERY_LVL_MAX) { out->battery_lvl = (uint8_t)status.BatteryLifePercent; }
}

static uint8_t sys_machine_elevated_get(void)
{
    TOKEN_ELEVATION elevation = LDG_STRUCT_ZERO_INIT;
    HANDLE tok = 0x0;
    DWORD len = 0;
    uint8_t verdict = LDG_TRUTH_INDETERMINATE;

    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok)) { return LDG_TRUTH_INDETERMINATE; }

    if (GetTokenInformation(tok, TokenElevation, &elevation, (DWORD)sizeof(TOKEN_ELEVATION), &len)) { verdict = (elevation.TokenIsElevated != 0) ? LDG_TRUTH_TRUE : LDG_TRUTH_FALSE; }

    if (!CloseHandle(tok)) { return LDG_TRUTH_INDETERMINATE; }

    return verdict;
}

static uint32_t sys_machine_pci_id_get(const char *txt, const char *key, uint32_t *out)
{
    uint64_t pos = 0;
    uint64_t key_len = 0;
    uint64_t val = 0;
    uint32_t ret = 0;

    *out = UINT32_MAX;

    ret = ldg_str_substring_find(txt, key, LDG_SYS_MACHINE_TXT_MAX, &pos);
    if (ret != LDG_ERR_AOK) { return ret; }

    ret = ldg_str_len_get(key, LDG_SYS_MACHINE_TXT_MAX, &key_len);
    if (ret != LDG_ERR_AOK) { return ret; }

    ret = ldg_str_uint_parse(&txt[pos + key_len], LDG_BASE_HEX, LDG_SYS_MACHINE_PCI_ID_LEN, &val);
    if (ret != LDG_ERR_AOK) { return ret; }

    *out = (uint32_t)val;

    return LDG_ERR_AOK;
}

static void sys_machine_video_adapter_rd(ldg_sys_machine_video_t *out)
{
    DISPLAY_DEVICEA dev = LDG_STRUCT_ZERO_INIT;
    DWORD idx = 0;

    dev.cb = (DWORD)sizeof(DISPLAY_DEVICEA);

    for (idx = 0; EnumDisplayDevicesA(0x0, idx, &dev, LDG_SYS_MACHINE_DISPLAY_ENUM_FLAGS); idx++)
    {
        if ((dev.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE) != 0) { break; }

        dev.cb = (DWORD)sizeof(DISPLAY_DEVICEA);
    }

    if ((dev.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE) == 0) { return; }

    dev.DeviceString[sizeof(dev.DeviceString) - LDG_STR_TERM_SIZE] = LDG_STR_TERM;
    dev.DeviceID[sizeof(dev.DeviceID) - LDG_STR_TERM_SIZE] = LDG_STR_TERM;

    if (ldg_str_rbrcpy(out->model, dev.DeviceString, LDG_SYS_MACHINE_TXT_MAX) != LDG_ERR_AOK) { out->model[0] = LDG_STR_TERM; }

    if (sys_machine_pci_id_get(dev.DeviceID, LDG_SYS_MACHINE_PCI_MAKER_KEY, &out->maker_id) != LDG_ERR_AOK) { return; }

    if (sys_machine_pci_id_get(dev.DeviceID, LDG_SYS_MACHINE_PCI_DEV_KEY, &out->dev_id) != LDG_ERR_AOK) { out->dev_id = UINT32_MAX; }

    if (ldg_sys_machine_video_maker_get(out->maker_id, out->maker, LDG_SYS_MACHINE_TXT_MAX) != LDG_ERR_AOK) { out->maker[0] = LDG_STR_TERM; }
}

static void sys_machine_video_rd(ldg_sys_machine_video_t *out)
{
    DEVMODEA mode = LDG_STRUCT_ZERO_INIT;
    int32_t mon_cunt = 0;

    sys_machine_video_adapter_rd(out);

    mon_cunt = (int32_t)GetSystemMetrics(SM_CMONITORS);
    if (mon_cunt >= 0) { out->display_cunt = (uint32_t)mon_cunt; }

    mode.dmSize = (WORD)sizeof(DEVMODEA);

    if (!EnumDisplaySettingsA(0x0, ENUM_CURRENT_SETTINGS, &mode)) { return; }

    out->display_width = (uint32_t)mode.dmPelsWidth;
    out->display_height = (uint32_t)mode.dmPelsHeight;
    out->mode = LDG_SYS_MACHINE_VIDEO_MODE_PXL;
    out->mode_width = (uint32_t)mode.dmPelsWidth;
    out->mode_height = (uint32_t)mode.dmPelsHeight;
    out->mode_depth = (uint32_t)mode.dmBitsPerPel;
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
    SIZE_T huge = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_mem_secure_zero(out, (uint64_t)sizeof(ldg_sys_machine_t));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_sys_machine_cpu_get(&out->cpu);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (ldg_sys_mem_total_get(&out->mem.total) != LDG_ERR_AOK) { out->mem.total = UINT64_MAX; }

    if (ldg_sys_mem_avail_get(&out->mem.avail) != LDG_ERR_AOK) { out->mem.avail = UINT64_MAX; }

    if (ldg_sys_page_size_get(&out->mem.page_size) != LDG_ERR_AOK) { out->mem.page_size = UINT64_MAX; }

    huge = GetLargePageMinimum();
    out->mem.page_huge_size = (huge != 0) ? (uint64_t)huge : UINT64_MAX;

    if (sys_machine_layer_rd(&out->layer) != LDG_ERR_AOK) { out->layer.kernel_release[0] = LDG_STR_TERM; }

    sys_machine_io_rd(&out->io);
    sys_machine_time_rd(&out->time);

    if (ldg_sys_hostname_get(out->hostname, LDG_SYS_MACHINE_TXT_MAX) != LDG_ERR_AOK) { out->hostname[0] = LDG_STR_TERM; }

    if (sys_machine_id_rd(out->machine_id) != LDG_ERR_AOK) { out->machine_id[0] = LDG_STR_TERM; }

    out->board.firmware_date = UINT32_MAX;
    out->board.pform_class = UINT8_MAX;
    out->firmware = (uint32_t)sys_machine_firmware_get();
    sys_machine_pwr_rd(out);
    out->elevated = sys_machine_elevated_get();

    ret = ldg_sys_machine_video_rst(&out->video);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    sys_machine_video_rd(&out->video);

    out->rev = LDG_SYS_MACHINE_REV;
    out->ptr_width = (uint32_t)(sizeof(void *) * LDG_BYTE_BITS);
    out->byte_order = (uint32_t)sys_machine_byte_order_get();

    return LDG_ERR_AOK;
}
