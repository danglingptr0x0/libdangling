#include <windows.h>

#include <string.h>

#include <dangling/sys/window.h>
#include <dangling/mem/alloc.h>
#include <dangling/str/str.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/core/bits.h>

#define LDG_SYS_WINDOW_CLASS_NAME "ldg_sys_window"
#define LDG_SYS_WINDOW_TITLE_NONE ""
#define LDG_SYS_WINDOW_MSG_DONE 0
#define LDG_SYS_WINDOW_ERASE_DONE 1
#define LDG_SYS_WINDOW_MSG_FILTER_NONE 0
#define LDG_SYS_WINDOW_STYLE_EX_NONE 0
#define LDG_SYS_WINDOW_COORD_ORIG 0
#define LDG_SYS_WINDOW_KEY_HELD_MASK 0x8000
#define LDG_SYS_WINDOW_KEY_TOGGLED_MASK LDG_BIT(0)
#define LDG_SYS_WINDOW_SCAN_BREAK 0x146
#define LDG_SYS_WINDOW_SCAN_PRINT 0x137
#define LDG_SYS_WINDOW_SYS_CMD_MASK 0xFFF0
#define LDG_SYS_WINDOW_BTN_MASK (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON | MK_XBUTTON1 | MK_XBUTTON2)
#define LDG_SYS_WINDOW_DIB_PLANE_CUNT 1
#define LDG_SYS_WINDOW_DIB_BITS 32
#define LDG_SYS_WINDOW_PXL_BYTES 4
#define LDG_SYS_WINDOW_SCAN_FIRST 0
#define LDG_SYS_WINDOW_WAIT_HANDLE_CUNT 0
#define LDG_SYS_WINDOW_TXT_CHUNK_MAX 255
#define LDG_SYS_WINDOW_CHAR_INVALID '?'
#define LDG_SYS_WINDOW_COLORREF(color) RGB(((color) >> LDG_BYTE_SHIFT_2) & LDG_BYTE_MASK, ((color) >> LDG_BYTE_SHIFT_1) & LDG_BYTE_MASK, (color) & LDG_BYTE_MASK)

typedef struct sys_window_ctx
{
    HWND hwnd;
    HDC window_dc;
    HDC back_dc;
    HDC draw_dc;
    HBITMAP back_bitmap;
    HGDIOBJ back_bitmap_orig;
    HFONT font;
    ldg_sys_window_event_t *events;
    uint32_t event_cap;
    uint32_t event_hd;
    uint32_t event_last;
    uint32_t event_cunt;
    uint32_t width;
    uint32_t height;
    uint32_t back_width;
    uint32_t back_height;
    uint32_t cell_width;
    uint32_t cell_height;
    uint8_t back_buff_en;
    uint8_t font_owned;
    uint8_t font_registered;
    char font_path[MAX_PATH];
    uint8_t pudding[1];
} sys_window_ctx_t;

static uint32_t sys_window_modifier_get(void)
{
    uint32_t modifier = 0;

    if ((GetKeyState(VK_RSHIFT) & LDG_SYS_WINDOW_KEY_HELD_MASK) != 0) { modifier |= LDG_SYS_WINDOW_MOD_RHS_SHIFT; }

    if ((GetKeyState(VK_LSHIFT) & LDG_SYS_WINDOW_KEY_HELD_MASK) != 0) { modifier |= LDG_SYS_WINDOW_MOD_LHS_SHIFT; }

    if ((GetKeyState(VK_CONTROL) & LDG_SYS_WINDOW_KEY_HELD_MASK) != 0) { modifier |= LDG_SYS_WINDOW_MOD_CONTROL; }

    if ((GetKeyState(VK_MENU) & LDG_SYS_WINDOW_KEY_HELD_MASK) != 0) { modifier |= LDG_SYS_WINDOW_MOD_ALT; }

    if (((uint16_t)GetKeyState(VK_SCROLL) & LDG_SYS_WINDOW_KEY_TOGGLED_MASK) != 0) { modifier |= LDG_SYS_WINDOW_MOD_SCROLL_LOCK; }

    if (((uint16_t)GetKeyState(VK_NUMLOCK) & LDG_SYS_WINDOW_KEY_TOGGLED_MASK) != 0) { modifier |= LDG_SYS_WINDOW_MOD_NUM_LOCK; }

    if (((uint16_t)GetKeyState(VK_CAPITAL) & LDG_SYS_WINDOW_KEY_TOGGLED_MASK) != 0) { modifier |= LDG_SYS_WINDOW_MOD_CAPS_LOCK; }

    if (((uint16_t)GetKeyState(VK_INSERT) & LDG_SYS_WINDOW_KEY_TOGGLED_MASK) != 0) { modifier |= LDG_SYS_WINDOW_MOD_INSERT; }

    return modifier;
}

static uint32_t sys_window_scan_get(WPARAM wparam, LPARAM lparam)
{
    uint32_t flags = (uint32_t)HIWORD(lparam);
    uint32_t scan = flags & LDG_BYTE_MASK;

    if (wparam == VK_PAUSE) { return LDG_SYS_WINDOW_SCAN_BREAK; }

    if (wparam == VK_SNAPSHOT) { return LDG_SYS_WINDOW_SCAN_PRINT; }

    if (wparam == VK_NUMLOCK) { return scan; }

    if (scan == LDG_SYS_WINDOW_SCAN_NONE) { scan = (uint32_t)MapVirtualKeyA((UINT)wparam, MAPVK_VK_TO_VSC) & LDG_BYTE_MASK; }

    if ((flags & KF_EXTENDED) != 0) { scan |= LDG_SYS_WINDOW_SCAN_EXTENDED; }

    return scan;
}

static uint32_t sys_window_btn_get(UINT msg, WPARAM wparam)
{
    if (msg == WM_LBUTTONDOWN || msg == WM_LBUTTONUP) { return MK_LBUTTON; }

    if (msg == WM_RBUTTONDOWN || msg == WM_RBUTTONUP) { return MK_RBUTTON; }

    if (msg == WM_MBUTTONDOWN || msg == WM_MBUTTONUP) { return MK_MBUTTON; }

    if (HIWORD(wparam) == XBUTTON1) { return MK_XBUTTON1; }

    return MK_XBUTTON2;
}

static void sys_window_event_push(sys_window_ctx_t *ctx, const ldg_sys_window_event_t *event)
{
    uint32_t tail = 0;

    if (ctx->event_cunt > 0 && ctx->events[ctx->event_last].kind == event->kind && (event->kind == LDG_SYS_WINDOW_EVENT_MOUSE_MOV || event->kind == LDG_SYS_WINDOW_EVENT_RESIZE))
    {
        ctx->events[ctx->event_last] = *event;
        return;
    }

    if (LDG_UNLIKELY(ctx->event_cunt == ctx->event_cap)) { return; }

    tail = (ctx->event_hd + ctx->event_cunt) % ctx->event_cap;
    ctx->events[tail] = *event;
    ctx->event_last = tail;
    ctx->event_cunt++;
}

static void sys_window_mouse_push(sys_window_ctx_t *ctx, uint32_t kind, uint32_t btn, LONG raw_x, LONG raw_y)
{
    ldg_sys_window_event_t event = LDG_STRUCT_ZERO_INIT;

    event.kind = kind;
    event.btn = btn;
    event.modifier = sys_window_modifier_get();
    if (raw_x > 0) { event.pos_x = (uint32_t)raw_x; }

    if (raw_y > 0) { event.pos_y = (uint32_t)raw_y; }

    sys_window_event_push(ctx, &event);
}

static uint32_t sys_window_back_grow(sys_window_ctx_t *ctx, uint32_t width, uint32_t height)
{
    HBITMAP grown = 0x0;
    HGDIOBJ prior = 0x0;
    HGDIOBJ prior_orig = 0x0;
    HDC prior_dc = 0x0;
    uint32_t grown_width = ctx->back_width;
    uint32_t grown_height = ctx->back_height;

    if (!ctx->back_dc) { return LDG_ERR_AOK; }

    if (width <= ctx->back_width && height <= ctx->back_height) { return LDG_ERR_AOK; }

    if (width > grown_width) { grown_width = width; }

    if (height > grown_height) { grown_height = height; }

    grown = CreateCompatibleBitmap(ctx->window_dc, (INT)grown_width, (INT)grown_height);
    if (LDG_UNLIKELY(!grown)) { return LDG_ERR_ALLOC_NULL; }

    prior = SelectObject(ctx->back_dc, grown);
    if (!ctx->back_bitmap) { ctx->back_bitmap_orig = prior; }

    if (ctx->back_bitmap)
    {
        prior_dc = CreateCompatibleDC(ctx->window_dc);
        if (prior_dc)
        {
            prior_orig = SelectObject(prior_dc, ctx->back_bitmap);
            BitBlt(ctx->back_dc, LDG_SYS_WINDOW_COORD_ORIG, LDG_SYS_WINDOW_COORD_ORIG, (INT)ctx->back_width, (INT)ctx->back_height, prior_dc, LDG_SYS_WINDOW_COORD_ORIG, LDG_SYS_WINDOW_COORD_ORIG, SRCCOPY);
            SelectObject(prior_dc, prior_orig);
            DeleteDC(prior_dc);
        }

        DeleteObject(ctx->back_bitmap);
    }

    ctx->back_bitmap = grown;
    ctx->back_width = grown_width;
    ctx->back_height = grown_height;

    return LDG_ERR_AOK;
}

static LRESULT CALLBACK sys_window_msg_cb(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    ldg_sys_window_event_t event = LDG_STRUCT_ZERO_INIT;
    PAINTSTRUCT paint = LDG_STRUCT_ZERO_INIT;
    LONG wheel_pos[2] = LDG_ARR_ZERO_INIT;
    sys_window_ctx_t *ctx = 0x0;
    HDC paint_dc = 0x0;

    if (msg == WM_NCCREATE)
    {
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTA *)lparam)->lpCreateParams);
        return DefWindowProcA(hwnd, msg, wparam, lparam);
    }

    ctx = (sys_window_ctx_t *)GetWindowLongPtrA(hwnd, GWLP_USERDATA);
    if (!ctx) { return DefWindowProcA(hwnd, msg, wparam, lparam); }

    switch (msg)
    {
        case WM_CLOSE:
        {
            event.kind = LDG_SYS_WINDOW_EVENT_CLOSE;
            sys_window_event_push(ctx, &event);
            return LDG_SYS_WINDOW_MSG_DONE;
        }

        case WM_ERASEBKGND: { return LDG_SYS_WINDOW_ERASE_DONE;
        }

        case WM_PAINT:
        {
            paint_dc = BeginPaint(hwnd, &paint);
            if (ctx->back_buff_en == LDG_TRUTH_TRUE && paint_dc) { BitBlt(paint_dc, (INT)paint.rcPaint.left, (INT)paint.rcPaint.top, (INT)(paint.rcPaint.right - paint.rcPaint.left), (INT)(paint.rcPaint.bottom - paint.rcPaint.top), ctx->back_dc, (INT)paint.rcPaint.left, (INT)paint.rcPaint.top, SRCCOPY); }

            if (ctx->back_buff_en == LDG_TRUTH_FALSE)
            {
                event.kind = LDG_SYS_WINDOW_EVENT_EXPOSE;
                event.pos_x = (uint32_t)paint.rcPaint.left;
                event.pos_y = (uint32_t)paint.rcPaint.top;
                event.width = (uint32_t)(paint.rcPaint.right - paint.rcPaint.left);
                event.height = (uint32_t)(paint.rcPaint.bottom - paint.rcPaint.top);
                sys_window_event_push(ctx, &event);
            }

            EndPaint(hwnd, &paint);
            return LDG_SYS_WINDOW_MSG_DONE;
        }

        case WM_SIZE:
        {
            if (wparam == SIZE_MINIMIZED) { return LDG_SYS_WINDOW_MSG_DONE; }

            event.kind = LDG_SYS_WINDOW_EVENT_RESIZE;
            event.width = (uint32_t)LOWORD(lparam);
            event.height = (uint32_t)HIWORD(lparam);
            if (event.width == ctx->width && event.height == ctx->height) { return LDG_SYS_WINDOW_MSG_DONE; }

            if (LDG_UNLIKELY(sys_window_back_grow(ctx, event.width, event.height) != LDG_ERR_AOK)) { return LDG_SYS_WINDOW_MSG_DONE; }

            ctx->width = event.width;
            ctx->height = event.height;
            sys_window_event_push(ctx, &event);
            return LDG_SYS_WINDOW_MSG_DONE;
        }

        case WM_SETFOCUS:
        {
            event.kind = LDG_SYS_WINDOW_EVENT_FOCUS_IN;
            sys_window_event_push(ctx, &event);
            return LDG_SYS_WINDOW_MSG_DONE;
        }

        case WM_KILLFOCUS:
        {
            event.kind = LDG_SYS_WINDOW_EVENT_FOCUS_OUT;
            sys_window_event_push(ctx, &event);
            return LDG_SYS_WINDOW_MSG_DONE;
        }

        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
        {
            event.kind = LDG_SYS_WINDOW_EVENT_KEY_DOWN;
            if ((HIWORD(lparam) & KF_REPEAT) != 0) { event.kind = LDG_SYS_WINDOW_EVENT_KEY_REPEAT; }

            event.key = sys_window_scan_get(wparam, lparam);
            event.modifier = sys_window_modifier_get();
            sys_window_event_push(ctx, &event);
            if (msg == WM_KEYDOWN) { return LDG_SYS_WINDOW_MSG_DONE; }

            break;
        }

        case WM_KEYUP:
        case WM_SYSKEYUP:
        {
            event.kind = LDG_SYS_WINDOW_EVENT_KEY_UP;
            event.key = sys_window_scan_get(wparam, lparam);
            event.modifier = sys_window_modifier_get();
            sys_window_event_push(ctx, &event);
            if (msg == WM_KEYUP) { return LDG_SYS_WINDOW_MSG_DONE; }

            break;
        }

        case WM_SYSCOMMAND:
        {
            if ((wparam & LDG_SYS_WINDOW_SYS_CMD_MASK) == SC_KEYMENU) { return LDG_SYS_WINDOW_MSG_DONE; }

            break;
        }

        case WM_MOUSEMOVE:
        {
            sys_window_mouse_push(ctx, LDG_SYS_WINDOW_EVENT_MOUSE_MOV, (uint32_t)(wparam & LDG_SYS_WINDOW_BTN_MASK), (LONG)(SHORT)LOWORD(lparam), (LONG)(SHORT)HIWORD(lparam));
            return LDG_SYS_WINDOW_MSG_DONE;
        }

        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN:
        case WM_XBUTTONDOWN:
        {
            sys_window_mouse_push(ctx, LDG_SYS_WINDOW_EVENT_MOUSE_DOWN, sys_window_btn_get(msg, wparam), (LONG)(SHORT)LOWORD(lparam), (LONG)(SHORT)HIWORD(lparam));
            SetCapture(hwnd);
            return LDG_SYS_WINDOW_MSG_DONE;
        }

        case WM_LBUTTONUP:
        case WM_RBUTTONUP:
        case WM_MBUTTONUP:
        case WM_XBUTTONUP:
        {
            sys_window_mouse_push(ctx, LDG_SYS_WINDOW_EVENT_MOUSE_UP, sys_window_btn_get(msg, wparam), (LONG)(SHORT)LOWORD(lparam), (LONG)(SHORT)HIWORD(lparam));
            if ((wparam & LDG_SYS_WINDOW_BTN_MASK) == 0) { ReleaseCapture(); }

            return LDG_SYS_WINDOW_MSG_DONE;
        }

        case WM_MOUSEWHEEL:
        {
            wheel_pos[0] = (LONG)(SHORT)LOWORD(lparam);
            wheel_pos[1] = (LONG)(SHORT)HIWORD(lparam);
            ScreenToClient(hwnd, (POINT *)wheel_pos);
            sys_window_mouse_push(ctx, LDG_SYS_WINDOW_EVENT_MOUSE_WHEEL, (uint32_t)(LONG)(SHORT)HIWORD(wparam), wheel_pos[0], wheel_pos[1]);
            return LDG_SYS_WINDOW_MSG_DONE;
        }

        default: { break;
        }
    }

    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

#define LDG_SYS_WINDOW_AFFINITY_EXCLUDE 0x00000011

uint32_t ldg_sys_window_flash_conf_default_get(ldg_sys_window_flash_conf_t *out)
{
    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    out->cunt = LDG_SYS_WINDOW_FLASH_CUNT_DEFAULT;
    out->period = LDG_SYS_WINDOW_FLASH_PERIOD_SYS;
    out->tgt = LDG_SYS_WINDOW_FLASH_TGT_ALL;
    out->until_focus = LDG_TRUTH_FALSE;
    out->pudding[0] = 0;
    out->pudding[1] = 0;
    out->pudding[2] = 0;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_flash(void *native_window, const ldg_sys_window_flash_conf_t *conf)
{
    FLASHWINFO info = LDG_STRUCT_ZERO_INIT;
    DWORD flags = 0;

    if (LDG_UNLIKELY(!native_window || !conf)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(conf->tgt == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY((conf->tgt & ~(uint32_t)LDG_SYS_WINDOW_FLASH_TGT_ALL) != 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(conf->until_focus > LDG_TRUTH_TRUE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(IsWindow((HWND)native_window) == FALSE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if ((conf->tgt & LDG_SYS_WINDOW_FLASH_TGT_CAPTION) != 0) { flags |= FLASHW_CAPTION; }

    if ((conf->tgt & LDG_SYS_WINDOW_FLASH_TGT_TRAY) != 0) { flags |= FLASHW_TRAY; }

    if (conf->until_focus == LDG_TRUTH_TRUE) { flags |= FLASHW_TIMERNOFG; }

    info.cbSize = (UINT)sizeof(FLASHWINFO);
    info.hwnd = (HWND)native_window;
    info.dwFlags = flags;
    info.uCount = (UINT)conf->cunt;
    info.dwTimeout = (DWORD)conf->period;

    FlashWindowEx(&info);

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_flash_stop(void *native_window)
{
    FLASHWINFO info = LDG_STRUCT_ZERO_INIT;

    if (LDG_UNLIKELY(!native_window)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(IsWindow((HWND)native_window) == FALSE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    info.cbSize = (UINT)sizeof(FLASHWINFO);
    info.hwnd = (HWND)native_window;
    info.dwFlags = FLASHW_STOP;

    FlashWindowEx(&info);

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_term_get(void **out)
{
    HWND hwnd = 0x0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;

    hwnd = GetConsoleWindow();
    if (LDG_UNLIKELY(!hwnd)) { return LDG_ERR_NOT_FOUND; }

    *out = (void *)hwnd;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_capture_exclude_set(void *native_window, uint8_t en)
{
    if (LDG_UNLIKELY(!native_window)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(en > LDG_TRUTH_TRUE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(IsWindow((HWND)native_window) == FALSE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (en == LDG_TRUTH_FALSE)
    {
        if (LDG_UNLIKELY(SetWindowDisplayAffinity((HWND)native_window, WDA_NONE) == FALSE)) { return LDG_ERR_DENIED; }

        return LDG_ERR_AOK;
    }

    if (SetWindowDisplayAffinity((HWND)native_window, LDG_SYS_WINDOW_AFFINITY_EXCLUDE) != FALSE) { return LDG_ERR_AOK; }

    if (LDG_UNLIKELY(GetLastError() == ERROR_ACCESS_DENIED)) { return LDG_ERR_DENIED; }

    if (SetWindowDisplayAffinity((HWND)native_window, WDA_MONITOR) != FALSE) { return LDG_ERR_AOK; }

    return LDG_ERR_UNSUPPORTED;
}

uint8_t ldg_sys_window_capture_active_is(void)
{
    return LDG_TRUTH_INDETERMINATE;
}

static uint32_t sys_window_release(sys_window_ctx_t *ctx)
{
    uint32_t ret = 0x0;

    if (ctx->hwnd)
    {
        SetWindowLongPtrA(ctx->hwnd, GWLP_USERDATA, (LONG_PTR)0x0);
        DestroyWindow(ctx->hwnd);
    }

    if (ctx->back_dc)
    {
        if (ctx->back_bitmap)
        {
            SelectObject(ctx->back_dc, ctx->back_bitmap_orig);
            DeleteObject(ctx->back_bitmap);
        }

        DeleteDC(ctx->back_dc);
    }

    if (ctx->font_owned == LDG_TRUTH_TRUE) { DeleteObject(ctx->font); }

    if (ctx->font_registered == LDG_TRUTH_TRUE) { RemoveFontResourceExA(ctx->font_path, FR_PRIVATE, 0x0); }

    if (ctx->events)
    {
        ret = ldg_mem_dealloc(ctx->events);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
    }

    return ldg_mem_dealloc(ctx);
}

static uint32_t sys_window_font_open(sys_window_ctx_t *ctx, const ldg_sys_window_conf_t *conf)
{
    LOGFONTA font_desc = LDG_STRUCT_ZERO_INIT;
    TEXTMETRICA metrics = LDG_STRUCT_ZERO_INIT;
    char face[LF_FACESIZE] = LDG_ARR_ZERO_INIT;
    HGDIOBJ prior = 0x0;
    uint64_t name_len = 0;

    if (!conf->font_name)
    {
        ctx->font = (HFONT)GetStockObject(OEM_FIXED_FONT);
        if (LDG_UNLIKELY(!ctx->font)) { return LDG_ERR_NOT_FOUND; }
    }

    if (conf->font_name)
    {
        name_len = (uint64_t)strlen(conf->font_name);
        if (LDG_UNLIKELY(name_len >= LF_FACESIZE)) { return LDG_ERR_STR_TRUNC; }

        memcpy(font_desc.lfFaceName, conf->font_name, name_len + LDG_STR_TERM_SIZE);
        font_desc.lfHeight = (LONG)conf->font_size;
        font_desc.lfCharSet = OEM_CHARSET;
        font_desc.lfQuality = NONANTIALIASED_QUALITY;
        font_desc.lfPitchAndFamily = FIXED_PITCH | FF_MODERN;

        ctx->font = CreateFontIndirectA(&font_desc);
        if (LDG_UNLIKELY(!ctx->font)) { return LDG_ERR_ALLOC_NULL; }

        ctx->font_owned = LDG_TRUTH_TRUE;
        prior = SelectObject(ctx->window_dc, ctx->font);
        if (GetTextFaceA(ctx->window_dc, LF_FACESIZE, face) == 0 || lstrcmpiA(face, conf->font_name) != 0)
        {
            SelectObject(ctx->window_dc, prior);
            DeleteObject(ctx->font);
            ctx->font_owned = LDG_TRUTH_FALSE;
            font_desc.lfCharSet = DEFAULT_CHARSET;

            ctx->font = CreateFontIndirectA(&font_desc);
            if (LDG_UNLIKELY(!ctx->font)) { return LDG_ERR_ALLOC_NULL; }

            ctx->font_owned = LDG_TRUTH_TRUE;
            SelectObject(ctx->window_dc, ctx->font);
            if (LDG_UNLIKELY(GetTextFaceA(ctx->window_dc, LF_FACESIZE, face) == 0 || lstrcmpiA(face, conf->font_name) != 0))
            {
                SelectObject(ctx->window_dc, prior);
                return LDG_ERR_NOT_FOUND;
            }
        }
    }

    SelectObject(ctx->window_dc, ctx->font);
    if (ctx->back_dc) { SelectObject(ctx->back_dc, ctx->font); }

    if (LDG_UNLIKELY(GetTextMetricsA(ctx->window_dc, &metrics) == FALSE)) { return LDG_ERR_INVALID; }

    ctx->cell_width = (uint32_t)metrics.tmAveCharWidth;
    ctx->cell_height = (uint32_t)metrics.tmHeight;

    return LDG_ERR_AOK;
}

static uint32_t sys_window_setup(sys_window_ctx_t *ctx, const ldg_sys_window_conf_t *conf)
{
    WNDCLASSEXA class_desc = LDG_STRUCT_ZERO_INIT;
    RECT frame = LDG_STRUCT_ZERO_INIT;
    HINSTANCE inst = 0x0;
    uint64_t path_len = 0;
    uint32_t ret = 0x0;

    inst = GetModuleHandleA(0x0);

    if (conf->font_path)
    {
        path_len = (uint64_t)strlen(conf->font_path);
        if (LDG_UNLIKELY(path_len >= sizeof(ctx->font_path))) { return LDG_ERR_STR_TRUNC; }

        memcpy(ctx->font_path, conf->font_path, path_len + LDG_STR_TERM_SIZE);
        if (LDG_UNLIKELY(AddFontResourceExA(ctx->font_path, FR_PRIVATE, 0x0) == 0)) { return LDG_ERR_IO_OPEN; }

        ctx->font_registered = LDG_TRUTH_TRUE;
    }

    class_desc.cbSize = (UINT)sizeof(WNDCLASSEXA);
    class_desc.style = CS_OWNDC;
    class_desc.lpfnWndProc = sys_window_msg_cb;
    class_desc.hInstance = inst;
    class_desc.hCursor = LoadCursorA(0x0, (LPCSTR)IDC_ARROW);
    class_desc.lpszClassName = LDG_SYS_WINDOW_CLASS_NAME;
    if (LDG_UNLIKELY(RegisterClassExA(&class_desc) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)) { return LDG_ERR_INVALID; }

    frame.right = (LONG)conf->width;
    frame.bottom = (LONG)conf->height;
    if (LDG_UNLIKELY(AdjustWindowRectEx(&frame, WS_OVERLAPPEDWINDOW, FALSE, LDG_SYS_WINDOW_STYLE_EX_NONE) == FALSE)) { return LDG_ERR_INVALID; }

    ctx->width = conf->width;
    ctx->height = conf->height;
    ctx->hwnd = CreateWindowExA(LDG_SYS_WINDOW_STYLE_EX_NONE, LDG_SYS_WINDOW_CLASS_NAME, conf->title ? conf->title : LDG_SYS_WINDOW_TITLE_NONE, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, (INT)(frame.right - frame.left), (INT)(frame.bottom - frame.top), 0x0, 0x0, inst, ctx);
    if (LDG_UNLIKELY(!ctx->hwnd)) { return LDG_ERR_ALLOC_NULL; }

    ctx->window_dc = GetDC(ctx->hwnd);
    if (LDG_UNLIKELY(!ctx->window_dc)) { return LDG_ERR_ALLOC_NULL; }

    ctx->draw_dc = ctx->window_dc;
    if (ctx->back_buff_en == LDG_TRUTH_TRUE)
    {
        ctx->back_dc = CreateCompatibleDC(ctx->window_dc);
        if (LDG_UNLIKELY(!ctx->back_dc)) { return LDG_ERR_ALLOC_NULL; }

        ret = sys_window_back_grow(ctx, ctx->width, ctx->height);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

        ctx->draw_dc = ctx->back_dc;
    }

    ret = sys_window_font_open(ctx, conf);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ShowWindow(ctx->hwnd, SW_SHOW);
    UpdateWindow(ctx->hwnd);

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_conf_default_get(ldg_sys_window_conf_t *out)
{
    ldg_sys_window_conf_t blank = LDG_STRUCT_ZERO_INIT;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = blank;
    out->width = LDG_SYS_WINDOW_WIDTH_DEFAULT;
    out->height = LDG_SYS_WINDOW_HEIGHT_DEFAULT;
    out->font_size = LDG_SYS_WINDOW_FONT_SIZE_SYS;
    out->event_cap = LDG_SYS_WINDOW_EVENT_CAP_DEFAULT;
    out->back_buff_en = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_create(const ldg_sys_window_conf_t *conf, void **out)
{
    sys_window_ctx_t blank = LDG_STRUCT_ZERO_INIT;
    sys_window_ctx_t *ctx = 0x0;
    void *mem = 0x0;
    uint32_t ret = 0x0;
    uint32_t cleanup = 0x0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;

    if (LDG_UNLIKELY(!conf)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(conf->width == 0 || conf->height == 0 || conf->event_cap == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(conf->width > INT16_MAX || conf->height > INT16_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(conf->back_buff_en > LDG_TRUTH_TRUE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    ret = ldg_mem_alloc(sizeof(sys_window_ctx_t), &mem);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ctx = (sys_window_ctx_t *)mem;
    *ctx = blank;
    ctx->event_cap = conf->event_cap;
    ctx->back_buff_en = conf->back_buff_en;

    ret = ldg_mem_alloc((uint64_t)conf->event_cap * sizeof(ldg_sys_window_event_t), &mem);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        cleanup = ldg_mem_dealloc(ctx);
        if (LDG_UNLIKELY(cleanup != LDG_ERR_AOK)) { return cleanup; }

        return ret;
    }

    ctx->events = (ldg_sys_window_event_t *)mem;

    ret = sys_window_setup(ctx, conf);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        cleanup = sys_window_release(ctx);
        if (LDG_UNLIKELY(cleanup != LDG_ERR_AOK)) { return cleanup; }

        return ret;
    }

    *out = ctx;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_destroy(void *window)
{
    if (LDG_UNLIKELY(!window)) { return LDG_ERR_FUNC_ARG_NULL; }

    return sys_window_release((sys_window_ctx_t *)window);
}

uint32_t ldg_sys_window_native_get(void *window, void **out)
{
    sys_window_ctx_t *ctx = (sys_window_ctx_t *)window;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;

    if (LDG_UNLIKELY(!ctx)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = (void *)ctx->hwnd;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_title_set(void *window, const char *title)
{
    sys_window_ctx_t *ctx = (sys_window_ctx_t *)window;

    if (LDG_UNLIKELY(!ctx || !title)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(SetWindowTextA(ctx->hwnd, title) == FALSE)) { return LDG_ERR_INVALID; }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_event_poll(void *window, ldg_sys_window_event_t *out)
{
    ldg_sys_window_event_t blank = LDG_STRUCT_ZERO_INIT;
    MSG msg = LDG_STRUCT_ZERO_INIT;
    sys_window_ctx_t *ctx = (sys_window_ctx_t *)window;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = blank;

    if (LDG_UNLIKELY(!ctx)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (ctx->event_cunt == 0) { while (PeekMessageA(&msg, 0x0, LDG_SYS_WINDOW_MSG_FILTER_NONE, LDG_SYS_WINDOW_MSG_FILTER_NONE, PM_REMOVE) != FALSE) { DispatchMessageA(&msg); } }

    if (ctx->event_cunt == 0) { return LDG_ERR_EMPTY; }

    *out = ctx->events[ctx->event_hd];
    ctx->event_hd++;
    ctx->event_hd %= ctx->event_cap;
    ctx->event_cunt--;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_event_wait(void *window, uint64_t timeout)
{
    MSG msg = LDG_STRUCT_ZERO_INIT;
    sys_window_ctx_t *ctx = (sys_window_ctx_t *)window;
    DWORD span = INFINITE;
    DWORD waited = 0;

    if (LDG_UNLIKELY(!ctx)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (ctx->event_cunt > 0) { return LDG_ERR_AOK; }

    if (PeekMessageA(&msg, 0x0, LDG_SYS_WINDOW_MSG_FILTER_NONE, LDG_SYS_WINDOW_MSG_FILTER_NONE, PM_NOREMOVE) != FALSE) { return LDG_ERR_AOK; }

    if (timeout < INFINITE) { span = (DWORD)timeout; }

    waited = MsgWaitForMultipleObjects(LDG_SYS_WINDOW_WAIT_HANDLE_CUNT, 0x0, FALSE, span, QS_ALLINPUT);
    if (waited == WAIT_TIMEOUT) { return LDG_ERR_TIMEOUT; }

    if (LDG_UNLIKELY(waited == WAIT_FAILED)) { return LDG_ERR_INVALID; }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_event_handle_get(void *window, void **out)
{
    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;

    if (LDG_UNLIKELY(!window)) { return LDG_ERR_FUNC_ARG_NULL; }

    return LDG_ERR_UNSUPPORTED;
}

uint32_t ldg_sys_window_cell_size_get(void *window, uint32_t *width, uint32_t *height)
{
    sys_window_ctx_t *ctx = (sys_window_ctx_t *)window;

    if (LDG_UNLIKELY(!ctx || !width || !height)) { return LDG_ERR_FUNC_ARG_NULL; }

    *width = ctx->cell_width;
    *height = ctx->cell_height;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_txt_draw(void *window, uint32_t pos_x, uint32_t pos_y, const uint8_t *txt, uint32_t len, uint32_t fg, uint32_t bg)
{
    uint8_t txt_ascii[LDG_SYS_WINDOW_TXT_CHUNK_MAX] = LDG_ARR_ZERO_INIT;
    sys_window_ctx_t *ctx = (sys_window_ctx_t *)window;
    uint32_t done = 0;
    uint32_t chunk = 0;
    uint32_t idx = 0;

    if (LDG_UNLIKELY(!ctx || !txt)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(pos_x > INT16_MAX || pos_y > INT16_MAX || len > INT16_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (len == 0) { return LDG_ERR_AOK; }

    if (LDG_UNLIKELY(SetTextColor(ctx->draw_dc, LDG_SYS_WINDOW_COLORREF(fg)) == CLR_INVALID)) { return LDG_ERR_IO_WR; }

    if (LDG_UNLIKELY(SetBkColor(ctx->draw_dc, LDG_SYS_WINDOW_COLORREF(bg)) == CLR_INVALID)) { return LDG_ERR_IO_WR; }

    for (done = 0; done < len; done += chunk)
    {
        chunk = len - done;
        if (chunk > LDG_SYS_WINDOW_TXT_CHUNK_MAX) { chunk = LDG_SYS_WINDOW_TXT_CHUNK_MAX; }

        for (idx = 0; idx < chunk; idx++)
        {
            txt_ascii[idx] = txt[done + idx];
            if (txt_ascii[idx] > LDG_ASCII_MAX) { txt_ascii[idx] = LDG_SYS_WINDOW_CHAR_INVALID; }
        }

        if (LDG_UNLIKELY(TextOutA(ctx->draw_dc, (INT)(pos_x + done * ctx->cell_width), (INT)pos_y, (LPCSTR)txt_ascii, (INT)chunk) == FALSE)) { return LDG_ERR_IO_WR; }
    }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_rectangle_fill(void *window, uint32_t pos_x, uint32_t pos_y, uint32_t width, uint32_t height, uint32_t color)
{
    RECT area = LDG_STRUCT_ZERO_INIT;
    sys_window_ctx_t *ctx = (sys_window_ctx_t *)window;

    if (LDG_UNLIKELY(!ctx)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(pos_x > INT16_MAX || pos_y > INT16_MAX || width > INT16_MAX || height > INT16_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (width == 0 || height == 0) { return LDG_ERR_AOK; }

    area.left = (LONG)pos_x;
    area.top = (LONG)pos_y;
    area.right = (LONG)(pos_x + width);
    area.bottom = (LONG)(pos_y + height);
    if (LDG_UNLIKELY(SetDCBrushColor(ctx->draw_dc, LDG_SYS_WINDOW_COLORREF(color)) == CLR_INVALID)) { return LDG_ERR_IO_WR; }

    if (LDG_UNLIKELY(FillRect(ctx->draw_dc, &area, (HBRUSH)GetStockObject(DC_BRUSH)) == 0)) { return LDG_ERR_IO_WR; }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_img_draw(void *window, uint32_t pos_x, uint32_t pos_y, uint32_t width, uint32_t height, const uint8_t *pxl, uint32_t stride)
{
    BITMAPINFO img_desc = LDG_STRUCT_ZERO_INIT;
    sys_window_ctx_t *ctx = (sys_window_ctx_t *)window;

    if (LDG_UNLIKELY(!ctx || !pxl)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(pos_x > INT16_MAX || pos_y > INT16_MAX || width > INT16_MAX || height > INT16_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(width == 0 || height == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(stride < width * LDG_SYS_WINDOW_PXL_BYTES || stride % LDG_SYS_WINDOW_PXL_BYTES != 0 || stride > INT32_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    img_desc.bmiHeader.biSize = (DWORD)sizeof(BITMAPINFOHEADER);
    img_desc.bmiHeader.biWidth = (LONG)(stride / LDG_SYS_WINDOW_PXL_BYTES);
    img_desc.bmiHeader.biHeight = -(LONG)height;
    img_desc.bmiHeader.biPlanes = LDG_SYS_WINDOW_DIB_PLANE_CUNT;
    img_desc.bmiHeader.biBitCount = LDG_SYS_WINDOW_DIB_BITS;
    img_desc.bmiHeader.biCompression = BI_RGB;
    if (LDG_UNLIKELY(SetDIBitsToDevice(ctx->draw_dc, (INT)pos_x, (INT)pos_y, (DWORD)width, (DWORD)height, LDG_SYS_WINDOW_COORD_ORIG, LDG_SYS_WINDOW_COORD_ORIG, LDG_SYS_WINDOW_SCAN_FIRST, (UINT)height, pxl, &img_desc, DIB_RGB_COLORS) == 0)) { return LDG_ERR_IO_WR; }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_present(void *window)
{
    sys_window_ctx_t *ctx = (sys_window_ctx_t *)window;

    if (LDG_UNLIKELY(!ctx)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (ctx->back_buff_en == LDG_TRUTH_FALSE) { return LDG_ERR_AOK; }

    if (LDG_UNLIKELY(BitBlt(ctx->window_dc, LDG_SYS_WINDOW_COORD_ORIG, LDG_SYS_WINDOW_COORD_ORIG, (INT)ctx->width, (INT)ctx->height, ctx->back_dc, LDG_SYS_WINDOW_COORD_ORIG, LDG_SYS_WINDOW_COORD_ORIG, SRCCOPY) == FALSE)) { return LDG_ERR_IO_WR; }

    return LDG_ERR_AOK;
}
