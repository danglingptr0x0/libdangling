#ifdef LDG_AUDIO_WASAPI

#define COBJMACROS
#define INITGUID

#include <string.h>
#include <windows.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <audiopolicy.h>
#include <audioclient.h>
#include <mmreg.h>
#include <ksmedia.h>
#include <functiondiscoverykeys_devpkey.h>

#include <dangling/audio/audio.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/mem/alloc.h>
#include <dangling/mem/cpy.h>
#include <dangling/str/str.h>

#define LDG_AUDIO_DUCK_STACK_MAX 16
#define LDG_AUDIO_SESH_MAX 256
#define LDG_AUDIO_MAX_ENDPOINTS 32

#define LDG_AUDIO_PCM_BITS_PER_BYTE 8
#define LDG_AUDIO_PCM_NONE 0
#define LDG_AUDIO_PCM_SILENCE 0
#define LDG_AUDIO_PCM_NO_FLAG 0
#define LDG_AUDIO_PCM_DEFAULT_STACK 0
#define LDG_AUDIO_PCM_BUFF_DUR 1000000
#define LDG_AUDIO_PCM_WAIT_MS 200
#define LDG_AUDIO_PCM_RETRY_MS 250
#define LDG_AUDIO_PCM_FAIL_MAX 4
#define LDG_AUDIO_PCM_VOL_FULL 1.0
#define LDG_AUDIO_PCM_THREAD_OK 0
#define LDG_AUDIO_PCM_AUTO_CONVERT 0x80000000U
#define LDG_AUDIO_PCM_SRC_QUALITY 0x08000000U
#define LDG_AUDIO_PCM_CHANNEL_MONO 1
#define LDG_AUDIO_PCM_CHANNEL_STEREO 2
#define LDG_AUDIO_PCM_CHANNEL_QUAD 4
#define LDG_AUDIO_PCM_CHANNEL_SURROUND_5_1 6
#define LDG_AUDIO_PCM_CHANNEL_SURROUND_7_1 8
#define LDG_AUDIO_PCM_GUID_BRACE(d1, d2, d3, b0, b1, b2, b3, b4, b5, b6, b7) { d1, d2, d3, { b0, b1, b2, b3, b4, b5, b6, b7 } }
#define LDG_AUDIO_PCM_GUID_INIT(...) LDG_AUDIO_PCM_GUID_BRACE(__VA_ARGS__)
#define LDG_AUDIO_PATH_SEP '\\'
#define LDG_AUDIO_PATH_SEP_LEN 1
#define LDG_AUDIO_STREAM_ID_ENDPOINT 0

typedef struct ldg_audio_sesh
{
    uint32_t id;
    char name[LDG_AUDIO_NAME_MAX];
    char app_name[LDG_AUDIO_NAME_MAX];
    uint32_t sink_id;
    double vol;
    uint8_t muted;
    uint8_t pudding[7];
    ISimpleAudioVolume *vol_ctrl;
    IAudioSessionControl2 *sesh_ctrl;
} ldg_audio_sesh_t;

typedef struct ldg_audio_endpoint
{
    uint32_t id;
    char name[LDG_AUDIO_NAME_MAX];
    char desc[LDG_AUDIO_DESC_MAX];
    uint8_t pudding0[4];
    double vol;
    uint8_t muted;
    uint8_t is_default;
    uint8_t pudding1[6];
    IMMDevice *dev;
    IAudioEndpointVolume *endpoint_vol;
} ldg_audio_endpoint_t;

typedef struct ldg_audio_duck_entry
{
    double factor;
    uint32_t exclude_stream_id;
    uint8_t pudding0[4];
    uint32_t *stream_ids;
    double *orig_vols;
    uint32_t stream_cunt;
    uint32_t sink_id;
} ldg_audio_duck_entry_t;

typedef struct ldg_audio_ctx
{
    IMMDeviceEnumerator *enumerator;
    ldg_audio_endpoint_t sinks[LDG_AUDIO_MAX_ENDPOINTS];
    ldg_audio_endpoint_t srcs[LDG_AUDIO_MAX_ENDPOINTS];
    ldg_audio_sesh_t sesh[LDG_AUDIO_SESH_MAX];
    uint32_t sink_cunt;
    uint32_t src_cunt;
    uint32_t sesh_cunt;
    uint32_t next_id;
    ldg_audio_duck_entry_t duck_stack[LDG_AUDIO_DUCK_STACK_MAX];
    uint32_t duck_cunt;
    uint8_t is_init;
    uint8_t pudding1[3];
} ldg_audio_ctx_t;

typedef struct ldg_audio_dev_state
{
    IMMDevice *mm;
    IAudioClient *client;
    IAudioRenderClient *render;
    ISimpleAudioVolume *vol_ctrl;
    HANDLE thread;
    HANDLE evt;
    SRWLOCK src_lock;
    ldg_audio_pcm_pull_cb_t src_cb;
    void *src_user;
    double vol;
    uint32_t buff_frame_cunt;
    uint32_t frame_size;
    uint32_t rate;
    uint32_t recover_cunt;
    uint32_t thread_id;
    uint16_t channel_cunt;
    uint16_t bit_depth;
    volatile uint8_t running;
    volatile uint8_t paused;
    uint8_t is_open;
    uint8_t pudding[5];
} ldg_audio_dev_state_t;

static ldg_audio_ctx_t g_audio_ctx = { .is_init = LDG_TRUTH_FALSE };

static void audio_wstr_to_utf8(const WCHAR *src, char *dst, uint64_t dst_size)
{
    int32_t src_len = 0;

    if (LDG_UNLIKELY(!src || !dst || dst_size == 0)) { return; }

    src_len = (int32_t)lstrlenW(src) + 1;
    WideCharToMultiByte(CP_UTF8, 0, src, (int)src_len, dst, (int)(dst_size - LDG_STR_TERM_SIZE), 0x0, 0x0);
    dst[dst_size - LDG_STR_TERM_SIZE] = LDG_STR_TERM;
}

static void audio_endpoint_name_get(IMMDevice *dev, char *name, uint64_t name_size, char *desc, uint64_t desc_size)
{
    IPropertyStore *props = 0x0;
    PROPVARIANT pv = LDG_STRUCT_ZERO_INIT;
    HRESULT hr = 0;

    PropVariantInit(&pv);

    hr = IMMDevice_OpenPropertyStore(dev, STGM_READ, &props);
    if (LDG_UNLIKELY(FAILED(hr))) { return; }

    hr = IPropertyStore_GetValue(props, &PKEY_Device_FriendlyName, &pv);
    if (SUCCEEDED(hr) && pv.vt == VT_LPWSTR && pv.pwszVal)
    {
        if (desc) { audio_wstr_to_utf8(pv.pwszVal, desc, desc_size); }

        if (name) { audio_wstr_to_utf8(pv.pwszVal, name, name_size); }
    }

    PropVariantClear(&pv);

    hr = IPropertyStore_GetValue(props, &PKEY_DeviceInterface_FriendlyName, &pv);
    if (SUCCEEDED(hr) && pv.vt == VT_LPWSTR && pv.pwszVal) { if (name) { audio_wstr_to_utf8(pv.pwszVal, name, name_size); } }

    PropVariantClear(&pv);

    IPropertyStore_Release(props);
}

static void audio_endpoints_enumerate(EDataFlow flow, ldg_audio_endpoint_t *eps, uint32_t *cunt, IMMDevice *default_dev)
{
    IMMDeviceCollection *coll = 0x0;
    IMMDevice *dev = 0x0;
    UINT dev_cunt = 0;
    UINT idx = 0;
    HRESULT hr = 0;
    LPWSTR default_id = 0x0;
    LPWSTR dev_id = 0x0;

    *cunt = 0;

    if (default_dev) { IMMDevice_GetId(default_dev, &default_id); }

    hr = IMMDeviceEnumerator_EnumAudioEndpoints(g_audio_ctx.enumerator, flow, DEVICE_STATE_ACTIVE, &coll);
    if (LDG_UNLIKELY(FAILED(hr)))
    {
        if (default_id) { CoTaskMemFree(default_id); }

        return;
    }

    IMMDeviceCollection_GetCount(coll, &dev_cunt);

    for (idx = 0; idx < dev_cunt && *cunt < LDG_AUDIO_MAX_ENDPOINTS; idx++)
    {
        hr = IMMDeviceCollection_Item(coll, idx, &dev);
        if (LDG_UNLIKELY(FAILED(hr))) { continue; }

        eps[*cunt].id = g_audio_ctx.next_id++;
        eps[*cunt].dev = dev;
        eps[*cunt].is_default = LDG_TRUTH_FALSE;

        audio_endpoint_name_get(dev, eps[*cunt].name, LDG_AUDIO_NAME_MAX, eps[*cunt].desc, LDG_AUDIO_DESC_MAX);

        hr = IMMDevice_GetId(dev, &dev_id);
        if (SUCCEEDED(hr) && default_id && dev_id)
        {
            if (lstrcmpW(dev_id, default_id) == 0) { eps[*cunt].is_default = LDG_TRUTH_TRUE; }

            CoTaskMemFree(dev_id);
        }

        hr = IMMDevice_Activate(dev, &IID_IAudioEndpointVolume, CLSCTX_ALL, 0x0, (void **)&eps[*cunt].endpoint_vol);
        if (SUCCEEDED(hr) && eps[*cunt].endpoint_vol)
        {
            float com_vol = 0.0f;
            BOOL muted = FALSE;
            IAudioEndpointVolume_GetMasterVolumeLevelScalar(eps[*cunt].endpoint_vol, &com_vol);
            IAudioEndpointVolume_GetMute(eps[*cunt].endpoint_vol, &muted);
            eps[*cunt].vol = (double)com_vol;
            eps[*cunt].muted = muted ? 1 : 0;
        }

        (*cunt)++;
    }

    if (default_id) { CoTaskMemFree(default_id); }

    IMMDeviceCollection_Release(coll);
}

static void audio_sesh_sink_enumerate(uint32_t sink_idx)
{
    IAudioSessionManager2 *mngr = 0x0;
    IAudioSessionEnumerator *sesh_enum = 0x0;
    IAudioSessionControl *ctrl = 0x0;
    IAudioSessionControl2 *ctrl2 = 0x0;
    ISimpleAudioVolume *vol = 0x0;
    ldg_audio_sesh_t *sesh = 0x0;
    LPWSTR disp_name = 0x0;
    HANDLE proc = 0x0;
    char *slash = 0x0;
    char path[MAX_PATH] = LDG_ARR_ZERO_INIT;
    AudioSessionState state = AudioSessionStateInactive;
    HRESULT hr = 0;
    DWORD pid = 0;
    DWORD path_size = 0;
    BOOL fmuted = FALSE;
    float fvol = 0.0;
    int32_t com_cunt = 0;
    int32_t pos = 0;

    if (LDG_UNLIKELY(sink_idx >= g_audio_ctx.sink_cunt || !g_audio_ctx.sinks[sink_idx].dev)) { return; }

    hr = IMMDevice_Activate(g_audio_ctx.sinks[sink_idx].dev, &IID_IAudioSessionManager2, CLSCTX_ALL, 0x0, (void **)&mngr);
    if (LDG_UNLIKELY(FAILED(hr))) { return; }

    hr = IAudioSessionManager2_GetSessionEnumerator(mngr, &sesh_enum);
    if (LDG_UNLIKELY(FAILED(hr))) { IAudioSessionManager2_Release(mngr); return; }

    if (LDG_UNLIKELY(FAILED(IAudioSessionEnumerator_GetCount(sesh_enum, &com_cunt)))) { com_cunt = 0; }

    for (pos = 0; pos < com_cunt && g_audio_ctx.sesh_cunt < LDG_AUDIO_SESH_MAX; pos++)
    {
        hr = IAudioSessionEnumerator_GetSession(sesh_enum, pos, &ctrl);
        if (LDG_UNLIKELY(FAILED(hr))) { continue; }

        state = AudioSessionStateInactive;
        IAudioSessionControl_GetState(ctrl, &state);
        if (state == AudioSessionStateExpired) { IAudioSessionControl_Release(ctrl); continue; }

        hr = IAudioSessionControl_QueryInterface(ctrl, &IID_IAudioSessionControl2, (void **)&ctrl2);
        if (LDG_UNLIKELY(FAILED(hr))) { IAudioSessionControl_Release(ctrl); continue; }

        hr = IAudioSessionControl_QueryInterface(ctrl, &IID_ISimpleAudioVolume, (void **)&vol);
        if (LDG_UNLIKELY(FAILED(hr))) { IAudioSessionControl2_Release(ctrl2); IAudioSessionControl_Release(ctrl); continue; }

        sesh = &g_audio_ctx.sesh[g_audio_ctx.sesh_cunt];
        if (LDG_UNLIKELY(ldg_mem_zero(sesh, sizeof(ldg_audio_sesh_t)) != LDG_ERR_AOK))
        {
            ISimpleAudioVolume_Release(vol);
            IAudioSessionControl2_Release(ctrl2);
            IAudioSessionControl_Release(ctrl);
            continue;
        }

        sesh->id = g_audio_ctx.next_id++;
        sesh->sink_id = g_audio_ctx.sinks[sink_idx].id;
        sesh->sesh_ctrl = ctrl2;
        sesh->vol_ctrl = vol;

        disp_name = 0x0;
        hr = IAudioSessionControl_GetDisplayName(ctrl, &disp_name);
        if (SUCCEEDED(hr) && disp_name)
        {
            audio_wstr_to_utf8(disp_name, sesh->name, LDG_AUDIO_NAME_MAX);
            audio_wstr_to_utf8(disp_name, sesh->app_name, LDG_AUDIO_NAME_MAX);
            CoTaskMemFree(disp_name);
        }

        if (sesh->name[0] == LDG_STR_TERM)
        {
            pid = 0;
            IAudioSessionControl2_GetProcessId(ctrl2, &pid);
            proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
            if (proc)
            {
                path_size = MAX_PATH;
                if (ldg_mem_zero(path, MAX_PATH) == LDG_ERR_AOK && QueryFullProcessImageNameA(proc, LDG_AUDIO_PCM_NO_FLAG, path, &path_size))
                {
                    slash = strrchr(path, LDG_AUDIO_PATH_SEP);
                    if (slash) { slash += LDG_AUDIO_PATH_SEP_LEN; }
                    else { slash = path; }

                    if (LDG_UNLIKELY(ldg_str_rbrcpy(sesh->name, slash, LDG_AUDIO_NAME_MAX) != LDG_ERR_AOK)) { LDG_ERRLOG_WARN("audio: session name truncated"); }

                    if (LDG_UNLIKELY(ldg_str_rbrcpy(sesh->app_name, slash, LDG_AUDIO_NAME_MAX) != LDG_ERR_AOK)) { LDG_ERRLOG_WARN("audio: session app name truncated"); }
                }

                CloseHandle(proc);
            }
        }

        fvol = 0.0;
        fmuted = FALSE;
        ISimpleAudioVolume_GetMasterVolume(vol, &fvol);
        ISimpleAudioVolume_GetMute(vol, &fmuted);
        sesh->vol = (double)fvol;
        sesh->muted = fmuted ? LDG_TRUTH_TRUE : LDG_TRUTH_FALSE;

        IAudioSessionControl_Release(ctrl);
        g_audio_ctx.sesh_cunt++;
    }

    IAudioSessionEnumerator_Release(sesh_enum);
    IAudioSessionManager2_Release(mngr);
}

static void audio_sesh_enumerate(void)
{
    uint32_t idx = 0;

    g_audio_ctx.sesh_cunt = 0;

    for (idx = 0; idx < g_audio_ctx.sink_cunt; idx++) { audio_sesh_sink_enumerate(idx); }
}

static uint32_t audio_sesh_find(uint32_t id, ldg_audio_sesh_t **out)
{
    uint32_t idx = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;

    for (idx = 0; idx < g_audio_ctx.sesh_cunt; idx++) { if (g_audio_ctx.sesh[idx].id == id) { *out = &g_audio_ctx.sesh[idx]; return LDG_ERR_AOK; } }

    return LDG_ERR_NOT_FOUND;
}

static uint32_t audio_default_sink_find(ldg_audio_endpoint_t **out)
{
    uint32_t idx = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;

    for (idx = 0; idx < g_audio_ctx.sink_cunt; idx++) { if (g_audio_ctx.sinks[idx].is_default == LDG_TRUTH_TRUE) { *out = &g_audio_ctx.sinks[idx]; return LDG_ERR_AOK; } }

    if (g_audio_ctx.sink_cunt > 0) { *out = &g_audio_ctx.sinks[0]; return LDG_ERR_AOK; }

    return LDG_ERR_NOT_FOUND;
}

static uint32_t audio_default_src_find(ldg_audio_endpoint_t **out)
{
    uint32_t idx = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;

    for (idx = 0; idx < g_audio_ctx.src_cunt; idx++) { if (g_audio_ctx.srcs[idx].is_default == LDG_TRUTH_TRUE) { *out = &g_audio_ctx.srcs[idx]; return LDG_ERR_AOK; } }

    if (g_audio_ctx.src_cunt > 0) { *out = &g_audio_ctx.srcs[0]; return LDG_ERR_AOK; }

    return LDG_ERR_NOT_FOUND;
}

static void audio_sesh_release(void)
{
    uint32_t idx = 0;

    for (idx = 0; idx < g_audio_ctx.sesh_cunt; idx++)
    {
        if (g_audio_ctx.sesh[idx].vol_ctrl) { ISimpleAudioVolume_Release(g_audio_ctx.sesh[idx].vol_ctrl); }

        if (g_audio_ctx.sesh[idx].sesh_ctrl) { IAudioSessionControl2_Release(g_audio_ctx.sesh[idx].sesh_ctrl); }
    }

    g_audio_ctx.sesh_cunt = 0;
}

static void audio_endpoints_release(ldg_audio_endpoint_t *eps, uint32_t cunt)
{
    uint32_t idx = 0;

    for (idx = 0; idx < cunt; idx++)
    {
        if (eps[idx].endpoint_vol) { IAudioEndpointVolume_Release(eps[idx].endpoint_vol); eps[idx].endpoint_vol = 0x0; }

        if (eps[idx].dev) { IMMDevice_Release(eps[idx].dev); eps[idx].dev = 0x0; }
    }
}

static uint32_t audio_dev_ck(const ldg_audio_dev_t *dev)
{
    if (LDG_UNLIKELY(!dev)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(g_audio_ctx.is_init != LDG_TRUTH_TRUE)) { return LDG_ERR_AUDIO_NOT_INIT; }

    if (LDG_UNLIKELY(dev->open != LDG_TRUTH_TRUE)) { return LDG_ERR_NOT_INIT; }

    return LDG_ERR_AOK;
}

static uint32_t audio_dev_sink_find(const ldg_audio_dev_t *dev, ldg_audio_endpoint_t **out)
{
    uint32_t idx = 0;

    *out = 0x0;

    for (idx = 0; idx < g_audio_ctx.sink_cunt; idx++) { if (g_audio_ctx.sinks[idx].id == dev->id)
        {
            *out = &g_audio_ctx.sinks[idx];
            return LDG_ERR_AOK;
        }
    }

    return LDG_ERR_AUDIO_SINK_NOT_FOUND;
}

static uint32_t audio_dev_sesh_find(const ldg_audio_dev_t *dev, uint32_t id, ldg_audio_sesh_t **out)
{
    uint32_t ret = 0;

    ret = audio_sesh_find(id, out);
    if (ret != LDG_ERR_AOK) { return LDG_ERR_AUDIO_STREAM_NOT_FOUND; }

    if ((*out)->sink_id != dev->id || !(*out)->vol_ctrl)
    {
        *out = 0x0;
        return LDG_ERR_AUDIO_STREAM_NOT_FOUND;
    }

    return LDG_ERR_AOK;
}

static void audio_sesh_stream_fill(ldg_audio_stream_t *stream, const ldg_audio_sesh_t *sesh)
{
    stream->id = sesh->id;
    stream->sink_id = sesh->sink_id;
    stream->vol = sesh->vol;
    stream->muted = sesh->muted;

    if (LDG_UNLIKELY(ldg_str_rbrcpy(stream->name, sesh->name, LDG_AUDIO_NAME_MAX) != LDG_ERR_AOK)) { LDG_ERRLOG_WARN("audio: stream name truncated"); }

    if (LDG_UNLIKELY(ldg_str_rbrcpy(stream->app_name, sesh->app_name, LDG_AUDIO_NAME_MAX) != LDG_ERR_AOK)) { LDG_ERRLOG_WARN("audio: stream app name truncated"); }
}

uint32_t ldg_audio_init(void)
{
    HRESULT hr = 0;
    IMMDevice *default_render = 0x0;
    IMMDevice *default_capture = 0x0;

    if (g_audio_ctx.is_init == LDG_TRUTH_TRUE) { return LDG_ERR_AOK; }

    if (LDG_UNLIKELY(memset(&g_audio_ctx, 0, sizeof(ldg_audio_ctx_t)) != &g_audio_ctx)) { return LDG_ERR_MEM_BAD; }

    g_audio_ctx.next_id = 1;

    hr = CoInitializeEx(0x0, COINIT_MULTITHREADED);
    if (LDG_UNLIKELY(FAILED(hr) && hr != RPC_E_CHANGED_MODE)) { return LDG_ERR_AUDIO_INIT; }

    hr = CoCreateInstance(&CLSID_MMDeviceEnumerator, 0x0, CLSCTX_ALL, &IID_IMMDeviceEnumerator, (void **)&g_audio_ctx.enumerator);
    if (LDG_UNLIKELY(FAILED(hr))) { return LDG_ERR_AUDIO_INIT; }

    IMMDeviceEnumerator_GetDefaultAudioEndpoint(g_audio_ctx.enumerator, eRender, eConsole, &default_render);
    IMMDeviceEnumerator_GetDefaultAudioEndpoint(g_audio_ctx.enumerator, eCapture, eConsole, &default_capture);

    audio_endpoints_enumerate(eRender, g_audio_ctx.sinks, &g_audio_ctx.sink_cunt, default_render);
    audio_endpoints_enumerate(eCapture, g_audio_ctx.srcs, &g_audio_ctx.src_cunt, default_capture);

    if (default_render) { IMMDevice_Release(default_render); }

    if (default_capture) { IMMDevice_Release(default_capture); }

    audio_sesh_enumerate();

    g_audio_ctx.is_init = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

void ldg_audio_shutdown(void)
{
    uint32_t idx = 0;

    if (g_audio_ctx.is_init != LDG_TRUTH_TRUE) { return; }

    g_audio_ctx.is_init = LDG_TRUTH_FALSE;

    for (idx = 0; idx < LDG_AUDIO_DUCK_STACK_MAX; idx++)
    {
        if (g_audio_ctx.duck_stack[idx].stream_ids) { ldg_mem_dealloc(g_audio_ctx.duck_stack[idx].stream_ids); }

        if (g_audio_ctx.duck_stack[idx].orig_vols) { ldg_mem_dealloc(g_audio_ctx.duck_stack[idx].orig_vols); }
    }

    audio_sesh_release();
    audio_endpoints_release(g_audio_ctx.sinks, g_audio_ctx.sink_cunt);
    audio_endpoints_release(g_audio_ctx.srcs, g_audio_ctx.src_cunt);

    if (g_audio_ctx.enumerator) { IMMDeviceEnumerator_Release(g_audio_ctx.enumerator); }

    CoUninitialize();
}

uint32_t ldg_audio_sync(void)
{
    if (LDG_UNLIKELY(g_audio_ctx.is_init != LDG_TRUTH_TRUE)) { return LDG_ERR_AUDIO_NOT_INIT; }

    audio_sesh_release();
    audio_sesh_enumerate();

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_dev_list(ldg_audio_dev_info_t *out, uint32_t cap, uint32_t *out_cunt)
{
    uint32_t idx = 0;

    if (LDG_UNLIKELY(!out_cunt)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_cunt = 0;

    if (LDG_UNLIKELY(!out && cap > 0)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(g_audio_ctx.is_init != LDG_TRUTH_TRUE)) { return LDG_ERR_AUDIO_NOT_INIT; }

    for (idx = 0; idx < g_audio_ctx.sink_cunt; idx++)
    {
        if (idx >= cap)
        {
            *out_cunt = idx;
            return LDG_ERR_FULL;
        }

        if (LDG_UNLIKELY(ldg_mem_zero(&out[idx], sizeof(ldg_audio_dev_info_t)) != LDG_ERR_AOK))
        {
            *out_cunt = idx;
            return LDG_ERR_MEM_BAD;
        }

        out[idx].id = g_audio_ctx.sinks[idx].id;
        out[idx].is_default = g_audio_ctx.sinks[idx].is_default;

        if (LDG_UNLIKELY(ldg_str_rbrcpy(out[idx].name, g_audio_ctx.sinks[idx].name, LDG_AUDIO_NAME_MAX) != LDG_ERR_AOK)) { LDG_ERRLOG_WARN("audio: dev name truncated"); }

        if (LDG_UNLIKELY(ldg_str_rbrcpy(out[idx].desc, g_audio_ctx.sinks[idx].desc, LDG_AUDIO_DESC_MAX) != LDG_ERR_AOK)) { LDG_ERRLOG_WARN("audio: dev desc truncated"); }
    }

    *out_cunt = idx;

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_dev_open(uint32_t id, ldg_audio_dev_t *out)
{
    ldg_audio_dev_state_t *st = 0x0;
    ldg_audio_endpoint_t *ep = 0x0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    LDG_BOOL_ASSERT(sizeof(ldg_audio_dev_state_t) <= sizeof(out->state));

    ret = ldg_mem_zero(out, sizeof(ldg_audio_dev_t));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(g_audio_ctx.is_init != LDG_TRUTH_TRUE)) { return LDG_ERR_AUDIO_NOT_INIT; }

    if (id == LDG_AUDIO_DEV_ID_DEFAULT) { if (audio_default_sink_find(&ep) != LDG_ERR_AOK) { return LDG_ERR_AUDIO_NO_DEFAULT; } }
    else
    {
        out->id = id;
        ret = audio_dev_sink_find(out, &ep);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { out->id = 0; return ret; }
    }

    if (LDG_UNLIKELY(!ep->dev)) { return LDG_ERR_AUDIO_SINK_NOT_FOUND; }

    st = (ldg_audio_dev_state_t *)(void *)out->state;
    InitializeSRWLock(&st->src_lock);
    st->mm = ep->dev;
    IMMDevice_AddRef(st->mm);

    out->id = ep->id;
    out->open = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_dev_close(ldg_audio_dev_t *dev)
{
    ldg_audio_dev_state_t *st = 0x0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!dev)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (dev->open != LDG_TRUTH_TRUE) { return LDG_ERR_AOK; }

    ret = ldg_audio_sink_pcm_close(dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    st = (ldg_audio_dev_state_t *)(void *)dev->state;

    if (st->mm != 0x0)
    {
        IMMDevice_Release(st->mm);
        st->mm = 0x0;
    }

    return ldg_mem_zero(dev, sizeof(ldg_audio_dev_t));
}

uint32_t ldg_audio_master_vol_get(ldg_audio_dev_t *dev, double *vol)
{
    ldg_audio_endpoint_t *sink = 0x0;
    float fvol = 0.0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!vol)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = audio_dev_ck(dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = audio_dev_sink_find(dev, &sink);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(!sink->endpoint_vol)) { return LDG_ERR_UNSUPPORTED; }

    if (LDG_UNLIKELY(FAILED(IAudioEndpointVolume_GetMasterVolumeLevelScalar(sink->endpoint_vol, &fvol)))) { return LDG_ERR_AUDIO_NOT_AVAIL; }

    *vol = (double)fvol;

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_master_vol_set(ldg_audio_dev_t *dev, double vol)
{
    ldg_audio_endpoint_t *sink = 0x0;
    uint32_t ret = 0;

    ret = audio_dev_ck(dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(vol < 0.0 || vol > 1.0)) { return LDG_ERR_AUDIO_VOL_RANGE; }

    ret = audio_dev_sink_find(dev, &sink);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(!sink->endpoint_vol)) { return LDG_ERR_UNSUPPORTED; }

    if (LDG_UNLIKELY(FAILED(IAudioEndpointVolume_SetMasterVolumeLevelScalar(sink->endpoint_vol, (float)vol, 0x0)))) { return LDG_ERR_AUDIO_NOT_AVAIL; }

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_stream_vol_get(ldg_audio_dev_t *dev, uint32_t stream_id, double *vol)
{
    ldg_audio_sesh_t *sesh = 0x0;
    float fvol = 0.0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!vol)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = audio_dev_ck(dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = audio_dev_sesh_find(dev, stream_id, &sesh);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(FAILED(ISimpleAudioVolume_GetMasterVolume(sesh->vol_ctrl, &fvol)))) { return LDG_ERR_AUDIO_NOT_AVAIL; }

    *vol = (double)fvol;

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_stream_vol_set(ldg_audio_dev_t *dev, uint32_t stream_id, double vol)
{
    ldg_audio_sesh_t *sesh = 0x0;
    uint32_t ret = 0;

    ret = audio_dev_ck(dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(vol < 0.0 || vol > 1.0)) { return LDG_ERR_AUDIO_VOL_RANGE; }

    ret = audio_dev_sesh_find(dev, stream_id, &sesh);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(FAILED(ISimpleAudioVolume_SetMasterVolume(sesh->vol_ctrl, (float)vol, 0x0)))) { return LDG_ERR_AUDIO_NOT_AVAIL; }

    sesh->vol = vol;

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_stream_mute_get(ldg_audio_dev_t *dev, uint32_t stream_id, uint8_t *muted)
{
    ldg_audio_sesh_t *sesh = 0x0;
    ldg_audio_endpoint_t *sink = 0x0;
    BOOL com_muted = FALSE;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!muted)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = audio_dev_ck(dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (stream_id == LDG_AUDIO_STREAM_ID_ENDPOINT)
    {
        ret = audio_dev_sink_find(dev, &sink);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

        if (LDG_UNLIKELY(!sink->endpoint_vol)) { return LDG_ERR_UNSUPPORTED; }

        if (LDG_UNLIKELY(FAILED(IAudioEndpointVolume_GetMute(sink->endpoint_vol, &com_muted)))) { return LDG_ERR_AUDIO_NOT_AVAIL; }

        *muted = com_muted ? LDG_TRUTH_TRUE : LDG_TRUTH_FALSE;
        return LDG_ERR_AOK;
    }

    ret = audio_dev_sesh_find(dev, stream_id, &sesh);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(FAILED(ISimpleAudioVolume_GetMute(sesh->vol_ctrl, &com_muted)))) { return LDG_ERR_AUDIO_NOT_AVAIL; }

    *muted = com_muted ? LDG_TRUTH_TRUE : LDG_TRUTH_FALSE;

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_stream_mute_set(ldg_audio_dev_t *dev, uint32_t stream_id, uint8_t muted)
{
    ldg_audio_sesh_t *sesh = 0x0;
    ldg_audio_endpoint_t *sink = 0x0;
    uint32_t ret = 0;

    ret = audio_dev_ck(dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (stream_id == LDG_AUDIO_STREAM_ID_ENDPOINT)
    {
        ret = audio_dev_sink_find(dev, &sink);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

        if (LDG_UNLIKELY(!sink->endpoint_vol)) { return LDG_ERR_UNSUPPORTED; }

        if (LDG_UNLIKELY(FAILED(IAudioEndpointVolume_SetMute(sink->endpoint_vol, (muted == LDG_TRUTH_TRUE) ? TRUE : FALSE, 0x0)))) { return LDG_ERR_AUDIO_NOT_AVAIL; }

        return LDG_ERR_AOK;
    }

    ret = audio_dev_sesh_find(dev, stream_id, &sesh);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(FAILED(ISimpleAudioVolume_SetMute(sesh->vol_ctrl, (muted == LDG_TRUTH_TRUE) ? TRUE : FALSE, 0x0)))) { return LDG_ERR_AUDIO_NOT_AVAIL; }

    sesh->muted = (muted == LDG_TRUTH_TRUE) ? LDG_TRUTH_TRUE : LDG_TRUTH_FALSE;

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_stream_list(ldg_audio_dev_t *dev, ldg_audio_stream_t **streams, uint32_t *cunt)
{
    ldg_audio_stream_t *arr = 0x0;
    uint32_t total = 0;
    uint32_t pos = 0;
    uint32_t idx = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!streams || !cunt)) { return LDG_ERR_FUNC_ARG_NULL; }

    *streams = 0x0;
    *cunt = 0;

    ret = audio_dev_ck(dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    for (idx = 0; idx < g_audio_ctx.sesh_cunt; idx++) { if (g_audio_ctx.sesh[idx].sink_id == dev->id) { total++; } }

    if (total == 0) { return LDG_ERR_EMPTY; }

    if (LDG_UNLIKELY(ldg_mem_alloc(total * sizeof(ldg_audio_stream_t), (void **)&arr) != LDG_ERR_AOK)) { return LDG_ERR_ALLOC_NULL; }

    if (LDG_UNLIKELY(ldg_mem_zero(arr, total * sizeof(ldg_audio_stream_t)) != LDG_ERR_AOK))
    {
        ldg_mem_dealloc(arr);
        return LDG_ERR_MEM_BAD;
    }

    for (idx = 0; idx < g_audio_ctx.sesh_cunt && pos < total; idx++)
    {
        if (g_audio_ctx.sesh[idx].sink_id != dev->id) { continue; }

        audio_sesh_stream_fill(&arr[pos], &g_audio_ctx.sesh[idx]);
        pos++;
    }

    *streams = arr;
    *cunt = pos;

    return LDG_ERR_AOK;
}

void ldg_audio_stream_free(ldg_audio_stream_t *streams)
{
    if (LDG_UNLIKELY(!streams)) { return; }

    ldg_mem_dealloc(streams);
}

uint32_t ldg_audio_stream_name_get(ldg_audio_dev_t *dev, const char *name, ldg_audio_stream_t *stream)
{
    uint32_t idx = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!name || !stream)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = audio_dev_ck(dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    for (idx = 0; idx < g_audio_ctx.sesh_cunt; idx++)
    {
        if (g_audio_ctx.sesh[idx].sink_id != dev->id || strcmp(g_audio_ctx.sesh[idx].name, name) != 0) { continue; }

        ret = ldg_mem_zero(stream, sizeof(ldg_audio_stream_t));
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

        audio_sesh_stream_fill(stream, &g_audio_ctx.sesh[idx]);

        return LDG_ERR_AOK;
    }

    return LDG_ERR_AUDIO_STREAM_NOT_FOUND;
}

void ldg_audio_self_reg(ldg_audio_dev_t *dev, uint32_t stream_id)
{
    if (LDG_UNLIKELY(!dev)) { return; }

    dev->self_stream_id = stream_id;
}

uint64_t ldg_audio_self_id_get(ldg_audio_dev_t *dev)
{
    if (LDG_UNLIKELY(audio_dev_ck(dev) != LDG_ERR_AOK)) { return UINT64_MAX; }

    return (uint64_t)dev->self_stream_id;
}

uint32_t ldg_audio_stream_self_get(ldg_audio_dev_t *dev, ldg_audio_stream_t *stream)
{
    ldg_audio_sesh_t *sesh = 0x0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!stream)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = audio_dev_ck(dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(dev->self_stream_id == 0)) { return LDG_ERR_AUDIO_STREAM_NOT_FOUND; }

    ret = audio_dev_sesh_find(dev, dev->self_stream_id, &sesh);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_mem_zero(stream, sizeof(ldg_audio_stream_t));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    audio_sesh_stream_fill(stream, sesh);

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_self_vol_get(ldg_audio_dev_t *dev, double *vol)
{
    if (LDG_UNLIKELY(!dev)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(dev->self_stream_id == 0)) { return LDG_ERR_AUDIO_STREAM_NOT_FOUND; }

    return ldg_audio_stream_vol_get(dev, dev->self_stream_id, vol);
}

uint32_t ldg_audio_self_vol_set(ldg_audio_dev_t *dev, double vol)
{
    if (LDG_UNLIKELY(!dev)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(dev->self_stream_id == 0)) { return LDG_ERR_AUDIO_STREAM_NOT_FOUND; }

    return ldg_audio_stream_vol_set(dev, dev->self_stream_id, vol);
}

uint32_t ldg_audio_sink_list(ldg_audio_sink_t **sinks, uint32_t *cunt)
{
    ldg_audio_sink_t *arr = 0x0;
    uint32_t idx = 0;

    if (LDG_UNLIKELY(!sinks || !cunt)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(g_audio_ctx.is_init != LDG_TRUTH_TRUE)) { return LDG_ERR_AUDIO_NOT_INIT; }

    if (g_audio_ctx.sink_cunt == 0)
    {
        *sinks = 0x0;
        *cunt = 0;
        return LDG_ERR_EMPTY;
    }

    if (LDG_UNLIKELY(ldg_mem_alloc(g_audio_ctx.sink_cunt * sizeof(ldg_audio_sink_t), (void **)&arr) != LDG_ERR_AOK)) { return LDG_ERR_ALLOC_NULL; }

    if (LDG_UNLIKELY(memset(arr, 0, g_audio_ctx.sink_cunt * sizeof(ldg_audio_sink_t)) != arr)) { return LDG_ERR_MEM_BAD; }

    for (idx = 0; idx < g_audio_ctx.sink_cunt; idx++)
    {
        arr[idx].id = g_audio_ctx.sinks[idx].id;
        ldg_str_rbrcpy(arr[idx].name, g_audio_ctx.sinks[idx].name, LDG_AUDIO_NAME_MAX);
        ldg_str_rbrcpy(arr[idx].desc, g_audio_ctx.sinks[idx].desc, LDG_AUDIO_DESC_MAX);
        arr[idx].vol = g_audio_ctx.sinks[idx].vol;
        arr[idx].muted = g_audio_ctx.sinks[idx].muted;
        arr[idx].is_default = g_audio_ctx.sinks[idx].is_default;
    }

    *sinks = arr;
    *cunt = g_audio_ctx.sink_cunt;

    return LDG_ERR_AOK;
}

void ldg_audio_sink_free(ldg_audio_sink_t *sinks)
{
    if (LDG_UNLIKELY(!sinks)) { return; }

    ldg_mem_dealloc(sinks);
}

uint32_t ldg_audio_src_list(ldg_audio_src_t **srcs, uint32_t *cunt)
{
    ldg_audio_src_t *arr = 0x0;
    uint32_t idx = 0;

    if (LDG_UNLIKELY(!srcs || !cunt)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(g_audio_ctx.is_init != LDG_TRUTH_TRUE)) { return LDG_ERR_AUDIO_NOT_INIT; }

    if (g_audio_ctx.src_cunt == 0)
    {
        *srcs = 0x0;
        *cunt = 0;
        return LDG_ERR_EMPTY;
    }

    if (LDG_UNLIKELY(ldg_mem_alloc(g_audio_ctx.src_cunt * sizeof(ldg_audio_src_t), (void **)&arr) != LDG_ERR_AOK)) { return LDG_ERR_ALLOC_NULL; }

    if (LDG_UNLIKELY(memset(arr, 0, g_audio_ctx.src_cunt * sizeof(ldg_audio_src_t)) != arr)) { return LDG_ERR_MEM_BAD; }

    for (idx = 0; idx < g_audio_ctx.src_cunt; idx++)
    {
        arr[idx].id = g_audio_ctx.srcs[idx].id;
        ldg_str_rbrcpy(arr[idx].name, g_audio_ctx.srcs[idx].name, LDG_AUDIO_NAME_MAX);
        ldg_str_rbrcpy(arr[idx].desc, g_audio_ctx.srcs[idx].desc, LDG_AUDIO_DESC_MAX);
        arr[idx].vol = g_audio_ctx.srcs[idx].vol;
        arr[idx].muted = g_audio_ctx.srcs[idx].muted;
        arr[idx].is_default = g_audio_ctx.srcs[idx].is_default;
    }

    *srcs = arr;
    *cunt = g_audio_ctx.src_cunt;

    return LDG_ERR_AOK;
}

void ldg_audio_src_free(ldg_audio_src_t *srcs)
{
    if (LDG_UNLIKELY(!srcs)) { return; }

    ldg_mem_dealloc(srcs);
}

uint32_t ldg_audio_default_sink_get(ldg_audio_sink_t *sink)
{
    ldg_audio_endpoint_t *ep = 0x0;

    if (LDG_UNLIKELY(!sink)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(g_audio_ctx.is_init != LDG_TRUTH_TRUE)) { return LDG_ERR_AUDIO_NOT_INIT; }

    if (audio_default_sink_find(&ep) != LDG_ERR_AOK) { return LDG_ERR_AUDIO_NO_DEFAULT; }

    if (LDG_UNLIKELY(memset(sink, 0, sizeof(ldg_audio_sink_t)) != sink)) { return LDG_ERR_MEM_BAD; }

    sink->id = ep->id;
    ldg_str_rbrcpy(sink->name, ep->name, LDG_AUDIO_NAME_MAX);
    ldg_str_rbrcpy(sink->desc, ep->desc, LDG_AUDIO_DESC_MAX);
    sink->vol = ep->vol;
    sink->muted = ep->muted;
    sink->is_default = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_default_src_get(ldg_audio_src_t *src)
{
    ldg_audio_endpoint_t *ep = 0x0;

    if (LDG_UNLIKELY(!src)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(g_audio_ctx.is_init != LDG_TRUTH_TRUE)) { return LDG_ERR_AUDIO_NOT_INIT; }

    if (audio_default_src_find(&ep) != LDG_ERR_AOK) { return LDG_ERR_AUDIO_NO_DEFAULT; }

    if (LDG_UNLIKELY(memset(src, 0, sizeof(ldg_audio_src_t)) != src)) { return LDG_ERR_MEM_BAD; }

    src->id = ep->id;
    ldg_str_rbrcpy(src->name, ep->name, LDG_AUDIO_NAME_MAX);
    ldg_str_rbrcpy(src->desc, ep->desc, LDG_AUDIO_DESC_MAX);
    src->vol = ep->vol;
    src->muted = ep->muted;
    src->is_default = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_duck(ldg_audio_dev_t *dev, double factor, uint32_t exclude_stream_id)
{
    ldg_audio_duck_entry_t *entry = 0x0;
    ldg_audio_sesh_t *sesh = 0x0;
    uint32_t cunt = 0;
    uint32_t idx = 0;
    uint32_t pos = 0;
    uint32_t ret = 0;

    ret = audio_dev_ck(dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(factor < 0.0 || factor > 1.0)) { return LDG_ERR_AUDIO_VOL_RANGE; }

    if (g_audio_ctx.duck_cunt >= LDG_AUDIO_DUCK_STACK_MAX) { return LDG_ERR_AUDIO_DUCK_FULL; }

    for (idx = 0; idx < g_audio_ctx.sesh_cunt; idx++) { if (g_audio_ctx.sesh[idx].id != exclude_stream_id && g_audio_ctx.sesh[idx].sink_id == dev->id) { cunt++; } }

    entry = &g_audio_ctx.duck_stack[g_audio_ctx.duck_cunt];

    ret = ldg_mem_zero(entry, sizeof(ldg_audio_duck_entry_t));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    entry->factor = factor;
    entry->exclude_stream_id = exclude_stream_id;
    entry->sink_id = dev->id;

    if (cunt > 0)
    {
        if (ldg_mem_alloc(cunt * sizeof(uint32_t), (void **)&entry->stream_ids) != LDG_ERR_AOK || ldg_mem_alloc(cunt * sizeof(double), (void **)&entry->orig_vols) != LDG_ERR_AOK)
        {
            if (entry->stream_ids) { ldg_mem_dealloc(entry->stream_ids); }

            if (entry->orig_vols) { ldg_mem_dealloc(entry->orig_vols); }

            ret = ldg_mem_zero(entry, sizeof(ldg_audio_duck_entry_t));
            if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

            return LDG_ERR_ALLOC_NULL;
        }

        for (idx = 0; idx < g_audio_ctx.sesh_cunt && pos < cunt; idx++)
        {
            sesh = &g_audio_ctx.sesh[idx];

            if (sesh->id == exclude_stream_id || sesh->sink_id != dev->id) { continue; }

            entry->stream_ids[pos] = sesh->id;
            entry->orig_vols[pos] = sesh->vol;

            if (sesh->vol_ctrl) { if (LDG_UNLIKELY(FAILED(ISimpleAudioVolume_SetMasterVolume(sesh->vol_ctrl, (float)(sesh->vol * factor), 0x0)))) { LDG_ERRLOG_WARN("audio: duck volume set failed"); } }

            pos++;
        }
    }

    entry->stream_cunt = pos;
    g_audio_ctx.duck_cunt++;

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_unduck(ldg_audio_dev_t *dev)
{
    ldg_audio_duck_entry_t *entry = 0x0;
    ldg_audio_sesh_t *sesh = 0x0;
    uint32_t idx = 0;
    uint32_t pos = 0;
    uint32_t ret = 0;

    ret = audio_dev_ck(dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    idx = UINT32_MAX;
    for (pos = 0; pos < g_audio_ctx.duck_cunt; pos++) { if (g_audio_ctx.duck_stack[pos].sink_id == dev->id) { idx = pos; } }

    if (idx == UINT32_MAX) { return LDG_ERR_AUDIO_DUCK_EMPTY; }

    entry = &g_audio_ctx.duck_stack[idx];

    for (pos = 0; pos < entry->stream_cunt; pos++)
    {
        if (audio_sesh_find(entry->stream_ids[pos], &sesh) != LDG_ERR_AOK || !sesh->vol_ctrl) { continue; }

        if (LDG_UNLIKELY(FAILED(ISimpleAudioVolume_SetMasterVolume(sesh->vol_ctrl, (float)entry->orig_vols[pos], 0x0)))) { LDG_ERRLOG_WARN("audio: unduck volume restore failed"); }
    }

    if (entry->stream_ids) { ldg_mem_dealloc(entry->stream_ids); }

    if (entry->orig_vols) { ldg_mem_dealloc(entry->orig_vols); }

    g_audio_ctx.duck_cunt--;

    for (pos = idx; pos < g_audio_ctx.duck_cunt; pos++) { g_audio_ctx.duck_stack[pos] = g_audio_ctx.duck_stack[pos + 1]; }

    return ldg_mem_zero(&g_audio_ctx.duck_stack[g_audio_ctx.duck_cunt], sizeof(ldg_audio_duck_entry_t));
}

static void audio_pcm_release(ldg_audio_dev_state_t *st)
{
    if (st->vol_ctrl != 0x0)
    {
        ISimpleAudioVolume_Release(st->vol_ctrl);
        st->vol_ctrl = 0x0;
    }

    if (st->render != 0x0)
    {
        IAudioRenderClient_Release(st->render);
        st->render = 0x0;
    }

    if (st->client != 0x0)
    {
        if (FAILED(IAudioClient_Stop(st->client))) { LDG_ERRLOG_WARN("audio: pcm client stop failed"); }

        IAudioClient_Release(st->client);
        st->client = 0x0;
    }

    if (st->evt != 0x0)
    {
        CloseHandle(st->evt);
        st->evt = 0x0;
    }
}

static DWORD audio_pcm_channel_mask_get(uint16_t channel_cunt)
{
    if (channel_cunt == LDG_AUDIO_PCM_CHANNEL_MONO) { return KSAUDIO_SPEAKER_MONO; }

    if (channel_cunt == LDG_AUDIO_PCM_CHANNEL_STEREO) { return KSAUDIO_SPEAKER_STEREO; }

    if (channel_cunt == LDG_AUDIO_PCM_CHANNEL_QUAD) { return KSAUDIO_SPEAKER_QUAD; }

    if (channel_cunt == LDG_AUDIO_PCM_CHANNEL_SURROUND_5_1) { return KSAUDIO_SPEAKER_5POINT1; }

    if (channel_cunt == LDG_AUDIO_PCM_CHANNEL_SURROUND_7_1) { return KSAUDIO_SPEAKER_7POINT1; }

    return KSAUDIO_SPEAKER_DIRECTOUT;
}

static uint32_t audio_pcm_client_build(ldg_audio_dev_state_t *st)
{
    WAVEFORMATEXTENSIBLE fmt = LDG_STRUCT_ZERO_INIT;
    DWORD flags = 0;

    if (LDG_UNLIKELY(!st->mm)) { return LDG_ERR_AUDIO_SINK_NOT_FOUND; }

    if (FAILED(IMMDevice_Activate(st->mm, &IID_IAudioClient, CLSCTX_ALL, 0x0, (void **)&st->client))) { return LDG_ERR_AUDIO_NOT_AVAIL; }

    fmt.Format.wFormatTag = WAVE_FORMAT_EXTENSIBLE;
    fmt.Format.nChannels = st->channel_cunt;
    fmt.Format.nSamplesPerSec = st->rate;
    fmt.Format.wBitsPerSample = st->bit_depth;
    fmt.Format.nBlockAlign = (WORD)(st->channel_cunt * (st->bit_depth / LDG_AUDIO_PCM_BITS_PER_BYTE));
    fmt.Format.nAvgBytesPerSec = st->rate * fmt.Format.nBlockAlign;
    fmt.Format.cbSize = (WORD)(sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX));
    fmt.Samples.wValidBitsPerSample = st->bit_depth;
    fmt.dwChannelMask = audio_pcm_channel_mask_get(st->channel_cunt);
    fmt.SubFormat = (GUID)LDG_AUDIO_PCM_GUID_INIT(STATIC_KSDATAFORMAT_SUBTYPE_PCM);

    flags = AUDCLNT_STREAMFLAGS_EVENTCALLBACK | LDG_AUDIO_PCM_AUTO_CONVERT | LDG_AUDIO_PCM_SRC_QUALITY;

    if (FAILED(IAudioClient_Initialize(st->client, AUDCLNT_SHAREMODE_SHARED, flags, LDG_AUDIO_PCM_BUFF_DUR, LDG_AUDIO_PCM_NONE, &fmt.Format, 0x0)))
    {
        audio_pcm_release(st);
        return LDG_ERR_UNSUPPORTED;
    }

    st->evt = CreateEventW(0x0, FALSE, FALSE, 0x0);
    if (!st->evt)
    {
        audio_pcm_release(st);
        return LDG_ERR_ALLOC_NULL;
    }

    if (FAILED(IAudioClient_SetEventHandle(st->client, st->evt)))
    {
        audio_pcm_release(st);
        return LDG_ERR_AUDIO_NOT_AVAIL;
    }

    if (FAILED(IAudioClient_GetBufferSize(st->client, &st->buff_frame_cunt)))
    {
        audio_pcm_release(st);
        return LDG_ERR_AUDIO_NOT_AVAIL;
    }

    if (FAILED(IAudioClient_GetService(st->client, &IID_IAudioRenderClient, (void **)&st->render)))
    {
        audio_pcm_release(st);
        return LDG_ERR_AUDIO_NOT_AVAIL;
    }

    if (FAILED(IAudioClient_GetService(st->client, &IID_ISimpleAudioVolume, (void **)&st->vol_ctrl))) { LDG_ERRLOG_WARN("audio: pcm volume control unavailable"); }

    st->frame_size = (uint32_t)fmt.Format.nBlockAlign;

    if (st->vol_ctrl != 0x0) { if (FAILED(ISimpleAudioVolume_SetMasterVolume(st->vol_ctrl, (float)st->vol, 0x0))) { LDG_ERRLOG_WARN("audio: pcm volume restore failed"); } }

    return LDG_ERR_AOK;
}

static DWORD WINAPI audio_pcm_thread(LPVOID param)
{
    ldg_audio_dev_state_t *st = (ldg_audio_dev_state_t *)param;
    ldg_audio_pcm_pull_cb_t src_cb = 0x0;
    BYTE *data = 0x0;
    BYTE *tail = 0x0;
    uint32_t pad = 0;
    uint32_t avail = 0;
    uint32_t got = 0;
    uint32_t fail_cunt = 0;
    uint8_t step_ok = LDG_TRUTH_FALSE;

    if (LDG_UNLIKELY(!st)) { return LDG_AUDIO_PCM_THREAD_OK; }

    if (LDG_UNLIKELY(FAILED(CoInitializeEx(0x0, COINIT_MULTITHREADED)))) { return LDG_AUDIO_PCM_THREAD_OK; }

    while (st->running == LDG_TRUTH_TRUE)
    {
        if (st->client == 0x0)
        {
            Sleep(LDG_AUDIO_PCM_RETRY_MS);

            if (st->running != LDG_TRUTH_TRUE) { break; }

            if (audio_pcm_client_build(st) != LDG_ERR_AOK) { continue; }

            if (st->paused != LDG_TRUTH_TRUE) { if (FAILED(IAudioClient_Start(st->client)))
                {
                    audio_pcm_release(st);
                    continue;
                }
            }

            st->recover_cunt++;
            fail_cunt = 0;

            continue;
        }

        if (WaitForSingleObject(st->evt, LDG_AUDIO_PCM_WAIT_MS) == WAIT_FAILED) { fail_cunt++; }

        if (st->running != LDG_TRUTH_TRUE) { break; }

        if (st->paused == LDG_TRUTH_TRUE) { continue; }

        step_ok = LDG_TRUTH_FALSE;
        got = LDG_AUDIO_PCM_NONE;

        if (SUCCEEDED(IAudioClient_GetCurrentPadding(st->client, &pad)))
        {
            avail = st->buff_frame_cunt - pad;

            if (avail == 0) { step_ok = LDG_TRUTH_TRUE; }
            else if (SUCCEEDED(IAudioRenderClient_GetBuffer(st->render, avail, &data)))
            {
                if (TryAcquireSRWLockExclusive(&st->src_lock) != 0)
                {
                    src_cb = st->src_cb;

                    if (src_cb != 0x0) { if (src_cb(st->src_user, data, avail, &got) != LDG_ERR_AOK) { got = LDG_AUDIO_PCM_NONE; } }

                    ReleaseSRWLockExclusive(&st->src_lock);
                }

                if (got < avail)
                {
                    tail = data + (got * st->frame_size);
                    if (LDG_UNLIKELY(memset(tail, LDG_AUDIO_PCM_SILENCE, (avail - got) * st->frame_size) != tail)) { LDG_ERRLOG_WARN("audio: pcm silence fill failed"); }
                }

                if (SUCCEEDED(IAudioRenderClient_ReleaseBuffer(st->render, avail, LDG_AUDIO_PCM_NO_FLAG))) { step_ok = LDG_TRUTH_TRUE; }
            }
        }

        if (step_ok == LDG_TRUTH_TRUE)
        {
            fail_cunt = 0;
            continue;
        }

        fail_cunt++;

        if (fail_cunt >= LDG_AUDIO_PCM_FAIL_MAX)
        {
            LDG_ERRLOG_WARN("audio: pcm endpoint lost; rebuilding");
            audio_pcm_release(st);
            fail_cunt = 0;
        }
    }

    CoUninitialize();

    return LDG_AUDIO_PCM_THREAD_OK;
}

uint32_t ldg_audio_sink_pcm_open(ldg_audio_dev_t *dev, uint32_t rate, uint16_t channel_cunt, uint16_t bit_depth)
{
    ldg_audio_dev_state_t *st = 0x0;
    DWORD thread_id = 0;
    uint32_t ret = 0;

    ret = audio_dev_ck(dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    st = (ldg_audio_dev_state_t *)(void *)dev->state;

    if (st->is_open == LDG_TRUTH_TRUE) { return LDG_ERR_BUSY; }

    if (LDG_UNLIKELY(channel_cunt == 0 || bit_depth == 0 || rate == 0)) { return LDG_ERR_UNSUPPORTED; }

    st->rate = rate;
    st->channel_cunt = channel_cunt;
    st->bit_depth = bit_depth;
    st->vol = LDG_AUDIO_PCM_VOL_FULL;
    st->recover_cunt = 0;
    st->paused = LDG_TRUTH_FALSE;

    ret = audio_pcm_client_build(st);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    st->running = LDG_TRUTH_TRUE;

    st->thread = CreateThread(0x0, LDG_AUDIO_PCM_DEFAULT_STACK, audio_pcm_thread, st, LDG_AUDIO_PCM_NO_FLAG, &thread_id);
    if (LDG_UNLIKELY(!st->thread))
    {
        st->running = LDG_TRUTH_FALSE;
        audio_pcm_release(st);
        return LDG_ERR_ALLOC_NULL;
    }

    st->thread_id = (uint32_t)thread_id;

    if (LDG_UNLIKELY(FAILED(IAudioClient_Start(st->client))))
    {
        st->running = LDG_TRUTH_FALSE;
        if (WaitForSingleObject(st->thread, INFINITE) == WAIT_FAILED) { LDG_ERRLOG_WARN("audio: pcm thread join failed"); }

        CloseHandle(st->thread);
        st->thread = 0x0;
        st->thread_id = 0;
        audio_pcm_release(st);
        return LDG_ERR_AUDIO_NOT_AVAIL;
    }

    st->is_open = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_sink_pcm_close(ldg_audio_dev_t *dev)
{
    ldg_audio_dev_state_t *st = 0x0;
    uint32_t ret = 0;

    ret = audio_dev_ck(dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    st = (ldg_audio_dev_state_t *)(void *)dev->state;

    if (st->is_open != LDG_TRUTH_TRUE) { return LDG_ERR_AOK; }

    st->running = LDG_TRUTH_FALSE;

    if (st->thread != 0x0)
    {
        if (WaitForSingleObject(st->thread, INFINITE) == WAIT_FAILED) { LDG_ERRLOG_WARN("audio: pcm thread join failed"); }

        CloseHandle(st->thread);
        st->thread = 0x0;
    }

    audio_pcm_release(st);

    st->src_cb = 0x0;
    st->src_user = 0x0;
    st->thread_id = 0;

    st->buff_frame_cunt = LDG_AUDIO_PCM_NONE;
    st->frame_size = LDG_AUDIO_PCM_NONE;
    st->paused = LDG_TRUTH_FALSE;
    st->is_open = LDG_TRUTH_FALSE;

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_sink_pcm_src_set(ldg_audio_dev_t *dev, ldg_audio_pcm_pull_cb_t cb, void *user)
{
    ldg_audio_dev_state_t *st = 0x0;
    void *user_eff = 0x0;

    if (LDG_UNLIKELY(!dev)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(dev->open != LDG_TRUTH_TRUE)) { return LDG_ERR_NOT_INIT; }

    st = (ldg_audio_dev_state_t *)(void *)dev->state;

    user_eff = (cb != 0x0) ? user : 0x0;

    if (st->thread_id != 0 && (uint32_t)GetCurrentThreadId() == st->thread_id)
    {
        st->src_cb = cb;
        st->src_user = user_eff;

        return LDG_ERR_AOK;
    }

    AcquireSRWLockExclusive(&st->src_lock);

    st->src_cb = cb;
    st->src_user = user_eff;

    ReleaseSRWLockExclusive(&st->src_lock);

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_sink_pcm_pause_set(ldg_audio_dev_t *dev, uint8_t paused)
{
    ldg_audio_dev_state_t *st = 0x0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(paused > LDG_TRUTH_TRUE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    ret = audio_dev_ck(dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    st = (ldg_audio_dev_state_t *)(void *)dev->state;

    if (LDG_UNLIKELY(st->is_open != LDG_TRUTH_TRUE)) { return LDG_ERR_NOT_INIT; }

    st->paused = paused;

    if (st->client == 0x0) { return LDG_ERR_AOK; }

    if (paused == LDG_TRUTH_TRUE)
    {
        if (LDG_UNLIKELY(FAILED(IAudioClient_Stop(st->client)))) { return LDG_ERR_AUDIO_NOT_AVAIL; }

        return LDG_ERR_AOK;
    }

    if (LDG_UNLIKELY(FAILED(IAudioClient_Start(st->client)))) { return LDG_ERR_AUDIO_NOT_AVAIL; }

    return LDG_ERR_AOK;
}

uint32_t ldg_audio_sink_pcm_vol_set(ldg_audio_dev_t *dev, double vol)
{
    ldg_audio_dev_state_t *st = 0x0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(vol < 0.0 || vol > 1.0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    ret = audio_dev_ck(dev);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    st = (ldg_audio_dev_state_t *)(void *)dev->state;

    if (LDG_UNLIKELY(st->is_open != LDG_TRUTH_TRUE)) { return LDG_ERR_NOT_INIT; }

    st->vol = vol;

    if (LDG_UNLIKELY(!st->vol_ctrl)) { return LDG_ERR_UNSUPPORTED; }

    if (LDG_UNLIKELY(FAILED(ISimpleAudioVolume_SetMasterVolume(st->vol_ctrl, (float)vol, 0x0)))) { return LDG_ERR_AUDIO_NOT_AVAIL; }

    return LDG_ERR_AOK;
}

#endif
