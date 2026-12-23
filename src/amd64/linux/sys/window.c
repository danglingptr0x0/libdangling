#include <string.h>
#include <stdlib.h>
#include <poll.h>
#include <xcb/xcb.h>

#include <dangling/sys/window.h>
#include <dangling/sys/info.h>
#include <dangling/sys/lib.h>
#include <dangling/mem/alloc.h>
#include <dangling/mem/cpy.h>
#include <dangling/str/str.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>

#define LDG_SYS_WINDOW_TERM_ENV "WINDOWID"
#define LDG_SYS_WINDOW_TERM_ID_STR_MAX 24
#define LDG_SYS_WINDOW_TERM_ID_NONE 0
#define LDG_SYS_WINDOW_XCB_LIB "libxcb.so.1"
#define LDG_SYS_WINDOW_FONT_DEFAULT "fixed"
#define LDG_SYS_WINDOW_TITLE_NONE ""
#define LDG_SYS_WINDOW_ATOM_PROTOCOLS "WM_PROTOCOLS"
#define LDG_SYS_WINDOW_ATOM_DELETE "WM_DELETE_WINDOW"
#define LDG_SYS_WINDOW_ATOM_STATE "_NET_WM_STATE"
#define LDG_SYS_WINDOW_ATOM_ATTENTION "_NET_WM_STATE_DEMANDS_ATTENTION"
#define LDG_SYS_WINDOW_ATOM_CREATE 0
#define LDG_SYS_WINDOW_STATE_REMOVE 0
#define LDG_SYS_WINDOW_STATE_ADD 1
#define LDG_SYS_WINDOW_STATE_SRC_APP 1
#define LDG_SYS_WINDOW_STATE_ACTION_IDX 0
#define LDG_SYS_WINDOW_STATE_ATOM_IDX 1
#define LDG_SYS_WINDOW_STATE_SRC_IDX 3
#define LDG_SYS_WINDOW_PROPAGATE_NONE 0
#define LDG_SYS_WINDOW_EVENT_CODE_MASK 0x7F
#define LDG_SYS_WINDOW_DEPTH 24
#define LDG_SYS_WINDOW_PXL_BYTES 4
#define LDG_SYS_WINDOW_PROP_FMT_BYTE 8
#define LDG_SYS_WINDOW_PROP_FMT_DWORD 32
#define LDG_SYS_WINDOW_PROTOCOL_CUNT 1
#define LDG_SYS_WINDOW_COORD_ORIG 0
#define LDG_SYS_WINDOW_BORDER_NONE 0
#define LDG_SYS_WINDOW_PUDDING_NONE 0
#define LDG_SYS_WINDOW_RECTANGLE_CUNT 1
#define LDG_SYS_WINDOW_WINDOW_VAL_CUNT 2
#define LDG_SYS_WINDOW_WINDOW_VAL_GRAVITY_IDX 0
#define LDG_SYS_WINDOW_WINDOW_VAL_EVENT_IDX 1
#define LDG_SYS_WINDOW_GC_VAL_CUNT 4
#define LDG_SYS_WINDOW_GC_VAL_FONT_IDX 2
#define LDG_SYS_WINDOW_COLOR_CUNT 2
#define LDG_SYS_WINDOW_COLOR_FG_IDX 0
#define LDG_SYS_WINDOW_COLOR_BG_IDX 1
#define LDG_SYS_WINDOW_WAIT_FD_CUNT 1
#define LDG_SYS_WINDOW_WAIT_FOREVER (-1)
#define LDG_SYS_WINDOW_TXT_CHUNK_MAX 255
#define LDG_SYS_WINDOW_CHAR_INVALID '?'
#define LDG_SYS_WINDOW_WHEEL_BTN_MIN 4
#define LDG_SYS_WINDOW_WHEEL_BTN_MAX 7
#define LDG_SYS_WINDOW_FONT_PATH_SEP '/'
#define LDG_SYS_WINDOW_FONT_PATH_ELEM_MAX 255
#define LDG_SYS_WINDOW_FONT_PATH_LEN_BYTES 1
#define LDG_SYS_WINDOW_REQ_HDR_MAX 64
#define LDG_SYS_WINDOW_REQ_UNIT_BYTES 4
#define LDG_SYS_WINDOW_ROW_SINGLE 1
#define LDG_SYS_WINDOW_KEYCODE_OFF 8
#define LDG_SYS_WINDOW_SCAN_PLAIN_MAX 0x58

typedef struct sys_window_xcb
{
    xcb_connection_t *(*connect)(const char *, int32_t *);
    void (*disconnect)(xcb_connection_t *);
    int32_t (*conn_fault_has)(xcb_connection_t *);
    const struct xcb_setup_t *(*get_setup)(xcb_connection_t *);
    xcb_screen_iterator_t (*setup_roots_iterator)(const xcb_setup_t *);
    uint32_t (*generate_id)(xcb_connection_t *);
    int32_t (*flush)(xcb_connection_t *);
    int32_t (*get_file_desc)(xcb_connection_t *);
    xcb_generic_event_t *(*poll_for_event)(xcb_connection_t *);
    uint32_t (*get_max_req_len)(xcb_connection_t *);
    xcb_generic_error_t *(*req_ck)(xcb_connection_t *, xcb_void_cookie_t);
    xcb_void_cookie_t (*create_window)(xcb_connection_t *, uint8_t, xcb_window_t, xcb_window_t, int16_t, int16_t, uint16_t, uint16_t, uint16_t, uint16_t, xcb_visualid_t, uint32_t, const void *);
    xcb_void_cookie_t (*destroy_window)(xcb_connection_t *, xcb_window_t);
    xcb_void_cookie_t (*map_window)(xcb_connection_t *, xcb_window_t);
    xcb_void_cookie_t (*change_property)(xcb_connection_t *, uint8_t, xcb_window_t, xcb_atom_t, xcb_atom_t, uint8_t, uint32_t, const void *);
    xcb_intern_atom_cookie_t (*intern_atom)(xcb_connection_t *, uint8_t, uint16_t, const char *);
    xcb_intern_atom_reply_t *(*intern_atom_reply)(xcb_connection_t *, xcb_intern_atom_cookie_t, xcb_generic_error_t **);
    xcb_void_cookie_t (*send_event)(xcb_connection_t *, uint8_t, xcb_window_t, uint32_t, const char *);
    xcb_void_cookie_t (*create_gc)(xcb_connection_t *, xcb_gcontext_t, xcb_drawable_t, uint32_t, const void *);
    xcb_void_cookie_t (*change_gc)(xcb_connection_t *, xcb_gcontext_t, uint32_t, const void *);
    xcb_void_cookie_t (*free_gc)(xcb_connection_t *, xcb_gcontext_t);
    xcb_void_cookie_t (*open_font_ck)(xcb_connection_t *, xcb_font_t, uint16_t, const char *);
    xcb_void_cookie_t (*close_font)(xcb_connection_t *, xcb_font_t);
    xcb_query_font_cookie_t (*query_font)(xcb_connection_t *, xcb_fontable_t);
    xcb_query_font_reply_t *(*query_font_reply)(xcb_connection_t *, xcb_query_font_cookie_t, xcb_generic_error_t **);
    xcb_void_cookie_t (*img_txt_8)(xcb_connection_t *, uint8_t, xcb_drawable_t, xcb_gcontext_t, int16_t, int16_t, const char *);
    xcb_void_cookie_t (*poly_fill_rectangle)(xcb_connection_t *, xcb_drawable_t, xcb_gcontext_t, uint32_t, const xcb_rectangle_t *);
    xcb_void_cookie_t (*put_img)(xcb_connection_t *, uint8_t, xcb_drawable_t, xcb_gcontext_t, uint16_t, uint16_t, int16_t, int16_t, uint8_t, uint8_t, uint32_t, const uint8_t *);
    xcb_void_cookie_t (*create_pixmap)(xcb_connection_t *, uint8_t, xcb_pixmap_t, xcb_drawable_t, uint16_t, uint16_t);
    xcb_void_cookie_t (*free_pixmap)(xcb_connection_t *, xcb_pixmap_t);
    xcb_void_cookie_t (*cpy_area)(xcb_connection_t *, xcb_drawable_t, xcb_drawable_t, xcb_gcontext_t, int16_t, int16_t, int16_t, int16_t, uint16_t, uint16_t);
    xcb_get_font_path_cookie_t (*get_font_path)(xcb_connection_t *);
    xcb_get_font_path_reply_t *(*get_font_path_reply)(xcb_connection_t *, xcb_get_font_path_cookie_t, xcb_generic_error_t **);
    xcb_void_cookie_t (*set_font_path_ck)(xcb_connection_t *, uint16_t, const xcb_str_t *);
} sys_window_xcb_t;

typedef struct sys_window_ctx
{
    sys_window_xcb_t xcb;
    void *lib;
    xcb_connection_t *conn;
    xcb_generic_event_t *pending;
    xcb_window_t window;
    xcb_gcontext_t gc;
    xcb_font_t font;
    xcb_pixmap_t back_pixmap;
    xcb_drawable_t tgt;
    xcb_atom_t atom_protocols;
    xcb_atom_t atom_delete;
    uint32_t width;
    uint32_t height;
    uint32_t back_width;
    uint32_t back_height;
    uint32_t cell_width;
    uint32_t cell_height;
    uint32_t font_ascent;
    uint32_t wait_fd;
    uint8_t back_buff_en;
    uint8_t modifier;
    uint8_t pudding[2];
} sys_window_ctx_t;

static uint32_t sys_window_sym_get(void *lib, const char *name, void *out, uint64_t out_size)
{
    ldg_sys_lib_func_t func = 0x0;
    uint32_t ret = 0x0;

    if (LDG_UNLIKELY(out_size != sizeof(func))) { return LDG_ERR_FUNC_ARG_INVALID; }

    ret = ldg_sys_lib_sym_get(lib, name, &func);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    return ldg_mem_cpy(out, &func, out_size);
}

static uint32_t sys_window_xcb_ld(sys_window_xcb_t *xcb, void *lib)
{
    uint32_t ret = 0x0;

    ret = sys_window_sym_get(lib, "xcb_connect", &xcb->connect, sizeof(xcb->connect));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_disconnect", &xcb->disconnect, sizeof(xcb->disconnect));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_connection_has_error", &xcb->conn_fault_has, sizeof(xcb->conn_fault_has));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_get_setup", &xcb->get_setup, sizeof(xcb->get_setup));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_setup_roots_iterator", &xcb->setup_roots_iterator, sizeof(xcb->setup_roots_iterator));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_generate_id", &xcb->generate_id, sizeof(xcb->generate_id));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_flush", &xcb->flush, sizeof(xcb->flush));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_get_file_descriptor", &xcb->get_file_desc, sizeof(xcb->get_file_desc));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_poll_for_event", &xcb->poll_for_event, sizeof(xcb->poll_for_event));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_get_maximum_request_length", &xcb->get_max_req_len, sizeof(xcb->get_max_req_len));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_request_check", &xcb->req_ck, sizeof(xcb->req_ck));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_create_window", &xcb->create_window, sizeof(xcb->create_window));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_destroy_window", &xcb->destroy_window, sizeof(xcb->destroy_window));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_map_window", &xcb->map_window, sizeof(xcb->map_window));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_change_property", &xcb->change_property, sizeof(xcb->change_property));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_intern_atom", &xcb->intern_atom, sizeof(xcb->intern_atom));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_intern_atom_reply", &xcb->intern_atom_reply, sizeof(xcb->intern_atom_reply));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_send_event", &xcb->send_event, sizeof(xcb->send_event));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_create_gc", &xcb->create_gc, sizeof(xcb->create_gc));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_change_gc", &xcb->change_gc, sizeof(xcb->change_gc));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_free_gc", &xcb->free_gc, sizeof(xcb->free_gc));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_open_font_checked", &xcb->open_font_ck, sizeof(xcb->open_font_ck));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_close_font", &xcb->close_font, sizeof(xcb->close_font));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_query_font", &xcb->query_font, sizeof(xcb->query_font));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_query_font_reply", &xcb->query_font_reply, sizeof(xcb->query_font_reply));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_image_text_8", &xcb->img_txt_8, sizeof(xcb->img_txt_8));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_poly_fill_rectangle", &xcb->poly_fill_rectangle, sizeof(xcb->poly_fill_rectangle));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_put_image", &xcb->put_img, sizeof(xcb->put_img));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_create_pixmap", &xcb->create_pixmap, sizeof(xcb->create_pixmap));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_free_pixmap", &xcb->free_pixmap, sizeof(xcb->free_pixmap));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_copy_area", &xcb->cpy_area, sizeof(xcb->cpy_area));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_get_font_path", &xcb->get_font_path, sizeof(xcb->get_font_path));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_sym_get(lib, "xcb_get_font_path_reply", &xcb->get_font_path_reply, sizeof(xcb->get_font_path_reply));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    return sys_window_sym_get(lib, "xcb_set_font_path_checked", &xcb->set_font_path_ck, sizeof(xcb->set_font_path_ck));
}

static uint32_t sys_window_conn_open(sys_window_xcb_t *xcb, void **out_lib, xcb_connection_t **out_conn, xcb_screen_t **out_screen)
{
    xcb_screen_iterator_t screen = LDG_STRUCT_ZERO_INIT;
    xcb_connection_t *conn = 0x0;
    void *lib = 0x0;
    uint32_t ret = 0x0;
    uint32_t cleanup = 0x0;

    ret = ldg_sys_lib_open(LDG_SYS_WINDOW_XCB_LIB, &lib);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_xcb_ld(xcb, lib);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        cleanup = ldg_sys_lib_close(lib);
        if (LDG_UNLIKELY(cleanup != LDG_ERR_AOK)) { return cleanup; }

        return ret;
    }

    conn = xcb->connect(0x0, 0x0);
    if (conn && xcb->conn_fault_has(conn) == 0) { screen = xcb->setup_roots_iterator(xcb->get_setup(conn)); }

    if (LDG_UNLIKELY(!conn || !screen.data))
    {
        if (conn) { xcb->disconnect(conn); }

        cleanup = ldg_sys_lib_close(lib);
        if (LDG_UNLIKELY(cleanup != LDG_ERR_AOK)) { return cleanup; }

        return LDG_ERR_NET_CONN;
    }

    *out_lib = lib;
    *out_conn = conn;
    *out_screen = screen.data;

    return LDG_ERR_AOK;
}

static uint32_t sys_window_atom_get(sys_window_xcb_t *xcb, xcb_connection_t *conn, const char *name, xcb_atom_t *out)
{
    xcb_intern_atom_reply_t *reply = 0x0;

    reply = xcb->intern_atom_reply(conn, xcb->intern_atom(conn, LDG_SYS_WINDOW_ATOM_CREATE, (uint16_t)strlen(name), name), 0x0);
    if (LDG_UNLIKELY(!reply)) { return LDG_ERR_NET_PROTOCOL; }

    *out = reply->atom;
    free(reply);

    return LDG_ERR_AOK;
}

static uint32_t sys_window_attention_send(sys_window_xcb_t *xcb, xcb_connection_t *conn, xcb_screen_t *screen, xcb_window_t window, uint32_t action)
{
    xcb_client_message_event_t notice = LDG_STRUCT_ZERO_INIT;
    xcb_atom_t atom_state = XCB_ATOM_NONE;
    xcb_atom_t atom_attention = XCB_ATOM_NONE;
    uint32_t ret = 0x0;

    ret = sys_window_atom_get(xcb, conn, LDG_SYS_WINDOW_ATOM_STATE, &atom_state);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_atom_get(xcb, conn, LDG_SYS_WINDOW_ATOM_ATTENTION, &atom_attention);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    notice.response_type = XCB_CLIENT_MESSAGE;
    notice.format = LDG_SYS_WINDOW_PROP_FMT_DWORD;
    notice.window = window;
    notice.type = atom_state;
    notice.data.data32[LDG_SYS_WINDOW_STATE_ACTION_IDX] = action;
    notice.data.data32[LDG_SYS_WINDOW_STATE_ATOM_IDX] = atom_attention;
    notice.data.data32[LDG_SYS_WINDOW_STATE_SRC_IDX] = LDG_SYS_WINDOW_STATE_SRC_APP;
    xcb->send_event(conn, LDG_SYS_WINDOW_PROPAGATE_NONE, screen->root, XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY | XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT, (const char *)&notice);
    if (LDG_UNLIKELY(xcb->flush(conn) <= 0)) { return LDG_ERR_NET_SEND; }

    return LDG_ERR_AOK;
}

static uint32_t sys_window_attention_set(void *native_window, uint32_t action)
{
    sys_window_xcb_t xcb = LDG_STRUCT_ZERO_INIT;
    xcb_connection_t *conn = 0x0;
    xcb_screen_t *screen = 0x0;
    void *lib = 0x0;
    uint32_t ret = 0x0;
    uint32_t cleanup = 0x0;

    ret = sys_window_conn_open(&xcb, &lib, &conn, &screen);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_attention_send(&xcb, conn, screen, (xcb_window_t)(uintptr_t)native_window, action);
    xcb.disconnect(conn);

    cleanup = ldg_sys_lib_close(lib);
    if (LDG_UNLIKELY(cleanup != LDG_ERR_AOK)) { return cleanup; }

    return ret;
}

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
    if (LDG_UNLIKELY(!native_window || !conf)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(conf->tgt == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY((conf->tgt & ~(uint32_t)LDG_SYS_WINDOW_FLASH_TGT_ALL) != 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(conf->until_focus > LDG_TRUTH_TRUE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    return sys_window_attention_set(native_window, LDG_SYS_WINDOW_STATE_ADD);
}

uint32_t ldg_sys_window_flash_stop(void *native_window)
{
    if (LDG_UNLIKELY(!native_window)) { return LDG_ERR_FUNC_ARG_NULL; }

    return sys_window_attention_set(native_window, LDG_SYS_WINDOW_STATE_REMOVE);
}

uint32_t ldg_sys_window_term_get(void **out)
{
    char id_str[LDG_SYS_WINDOW_TERM_ID_STR_MAX] = LDG_ARR_ZERO_INIT;
    uint64_t id = 0x0;
    uint32_t ret = 0x0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;

    ret = ldg_sys_env_get(LDG_SYS_WINDOW_TERM_ENV, id_str, sizeof(id_str));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_str_uint_parse(id_str, LDG_BASE_DEC, sizeof(id_str), &id);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(id == LDG_SYS_WINDOW_TERM_ID_NONE)) { return LDG_ERR_NOT_FOUND; }

    *out = (void *)(uintptr_t)id;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_capture_exclude_set(void *native_window, uint8_t en)
{
    if (LDG_UNLIKELY(!native_window)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(en > LDG_TRUTH_TRUE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    return LDG_ERR_UNSUPPORTED;
}

uint8_t ldg_sys_window_capture_active_is(void)
{
    return LDG_TRUTH_INDETERMINATE;
}

static uint32_t sys_window_release(sys_window_ctx_t *ctx)
{
    uint32_t ret = 0x0;

    if (ctx->conn)
    {
        if (ctx->pending) { free(ctx->pending); }

        ctx->xcb.disconnect(ctx->conn);
    }

    if (ctx->lib)
    {
        ret = ldg_sys_lib_close(ctx->lib);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
    }

    return ldg_mem_dealloc(ctx);
}

static uint32_t sys_window_font_path_add(sys_window_ctx_t *ctx, const char *font_path)
{
    xcb_get_font_path_reply_t *reply = 0x0;
    const uint8_t *elems = 0x0;
    uint8_t *merged = 0x0;
    void *fault = 0x0;
    void *mem = 0x0;
    uint64_t elems_cap = 0;
    uint64_t offset = 0;
    uint64_t dir_len = 0;
    uint64_t idx = 0;
    uint32_t ret = 0x0;
    uint16_t elem_idx = 0;
    uint16_t elem_cunt = 0;
    uint8_t present = LDG_TRUTH_FALSE;

    for (idx = 0; font_path[idx] != LDG_STR_TERM; idx++) { if (font_path[idx] == LDG_SYS_WINDOW_FONT_PATH_SEP) { dir_len = idx; } }

    if (LDG_UNLIKELY(dir_len == 0 || dir_len > LDG_SYS_WINDOW_FONT_PATH_ELEM_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    reply = ctx->xcb.get_font_path_reply(ctx->conn, ctx->xcb.get_font_path(ctx->conn), 0x0);
    if (LDG_UNLIKELY(!reply)) { return LDG_ERR_NET_PROTOCOL; }

    elems = (const uint8_t *)reply + sizeof(xcb_get_font_path_reply_t);
    elems_cap = (uint64_t)reply->length * LDG_SYS_WINDOW_REQ_UNIT_BYTES;
    for (elem_idx = 0; elem_idx < reply->path_len && offset < elems_cap; elem_idx++)
    {
        if (elems[offset] == dir_len && offset + LDG_SYS_WINDOW_FONT_PATH_LEN_BYTES + dir_len <= elems_cap && memcmp(elems + offset + LDG_SYS_WINDOW_FONT_PATH_LEN_BYTES, font_path, dir_len) == 0) { present = LDG_TRUTH_TRUE; }

        offset += (uint64_t)elems[offset] + LDG_SYS_WINDOW_FONT_PATH_LEN_BYTES;
    }

    if (LDG_UNLIKELY(offset > elems_cap))
    {
        free(reply);
        return LDG_ERR_NET_PROTOCOL;
    }

    if (present == LDG_TRUTH_TRUE)
    {
        free(reply);
        return LDG_ERR_AOK;
    }

    ret = ldg_mem_alloc(offset + LDG_SYS_WINDOW_FONT_PATH_LEN_BYTES + dir_len, &mem);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        free(reply);
        return ret;
    }

    merged = (uint8_t *)mem;
    memcpy(merged, elems, offset);
    merged[offset] = (uint8_t)dir_len;
    memcpy(merged + offset + LDG_SYS_WINDOW_FONT_PATH_LEN_BYTES, font_path, dir_len);
    elem_cunt = reply->path_len;
    elem_cunt++;
    free(reply);

    fault = ctx->xcb.req_ck(ctx->conn, ctx->xcb.set_font_path_ck(ctx->conn, elem_cunt, (const xcb_str_t *)merged));
    ret = ldg_mem_dealloc(merged);
    if (LDG_UNLIKELY(fault))
    {
        free(fault);
        return LDG_ERR_DENIED;
    }

    return ret;
}

static uint32_t sys_window_font_open(sys_window_ctx_t *ctx, const char *font_name)
{
    xcb_query_font_reply_t *metrics = 0x0;
    void *fault = 0x0;
    uint64_t name_len = 0;

    name_len = (uint64_t)strlen(font_name);
    if (LDG_UNLIKELY(name_len == 0 || name_len > UINT16_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    ctx->font = ctx->xcb.generate_id(ctx->conn);
    fault = ctx->xcb.req_ck(ctx->conn, ctx->xcb.open_font_ck(ctx->conn, ctx->font, (uint16_t)name_len, font_name));
    if (LDG_UNLIKELY(fault))
    {
        free(fault);
        ctx->font = XCB_NONE;
        return LDG_ERR_NOT_FOUND;
    }

    metrics = ctx->xcb.query_font_reply(ctx->conn, ctx->xcb.query_font(ctx->conn, ctx->font), 0x0);
    if (LDG_UNLIKELY(!metrics)) { return LDG_ERR_NET_PROTOCOL; }

    if (LDG_UNLIKELY(metrics->max_bounds.character_width <= 0 || metrics->font_ascent < 0 || metrics->font_descent < 0))
    {
        free(metrics);
        return LDG_ERR_INVALID;
    }

    ctx->cell_width = (uint32_t)metrics->max_bounds.character_width;
    ctx->font_ascent = (uint32_t)metrics->font_ascent;
    ctx->cell_height = (uint32_t)metrics->font_ascent + (uint32_t)metrics->font_descent;
    free(metrics);

    return LDG_ERR_AOK;
}

static uint32_t sys_window_back_grow(sys_window_ctx_t *ctx, uint32_t width, uint32_t height)
{
    xcb_rectangle_t area = LDG_STRUCT_ZERO_INIT;
    xcb_pixmap_t grown = XCB_NONE;
    uint32_t blank = 0;
    uint32_t grown_width = ctx->back_width;
    uint32_t grown_height = ctx->back_height;

    if (ctx->back_buff_en == LDG_TRUTH_FALSE) { return LDG_ERR_AOK; }

    if (width <= ctx->back_width && height <= ctx->back_height) { return LDG_ERR_AOK; }

    if (width > grown_width) { grown_width = width; }

    if (height > grown_height) { grown_height = height; }

    if (LDG_UNLIKELY(grown_width > UINT16_MAX || grown_height > UINT16_MAX)) { return LDG_ERR_RANGE; }

    grown = ctx->xcb.generate_id(ctx->conn);
    area.width = (uint16_t)grown_width;
    area.height = (uint16_t)grown_height;
    ctx->xcb.create_pixmap(ctx->conn, LDG_SYS_WINDOW_DEPTH, grown, ctx->window, (uint16_t)grown_width, (uint16_t)grown_height);
    ctx->xcb.change_gc(ctx->conn, ctx->gc, XCB_GC_FOREGROUND, &blank);
    ctx->xcb.poly_fill_rectangle(ctx->conn, grown, ctx->gc, LDG_SYS_WINDOW_RECTANGLE_CUNT, &area);
    if (ctx->back_pixmap != XCB_NONE)
    {
        ctx->xcb.cpy_area(ctx->conn, ctx->back_pixmap, grown, ctx->gc, LDG_SYS_WINDOW_COORD_ORIG, LDG_SYS_WINDOW_COORD_ORIG, LDG_SYS_WINDOW_COORD_ORIG, LDG_SYS_WINDOW_COORD_ORIG, (uint16_t)ctx->back_width, (uint16_t)ctx->back_height);
        ctx->xcb.free_pixmap(ctx->conn, ctx->back_pixmap);
    }

    ctx->back_pixmap = grown;
    ctx->tgt = grown;
    ctx->back_width = grown_width;
    ctx->back_height = grown_height;

    return LDG_ERR_AOK;
}

static uint32_t sys_window_setup(sys_window_ctx_t *ctx, const ldg_sys_window_conf_t *conf, xcb_screen_t *screen)
{
    uint32_t window_vals[LDG_SYS_WINDOW_WINDOW_VAL_CUNT] = LDG_ARR_ZERO_INIT;
    uint32_t gc_vals[LDG_SYS_WINDOW_GC_VAL_CUNT] = LDG_ARR_ZERO_INIT;
    const xcb_setup_t *setup = 0x0;
    const char *title = LDG_SYS_WINDOW_TITLE_NONE;
    const char *font_name = LDG_SYS_WINDOW_FONT_DEFAULT;
    uint32_t ret = 0x0;

    setup = ctx->xcb.get_setup(ctx->conn);
    if (LDG_UNLIKELY(screen->root_depth != LDG_SYS_WINDOW_DEPTH || setup->image_byte_order != XCB_IMAGE_ORDER_LSB_FIRST)) { return LDG_ERR_UNSUPPORTED; }

    if (conf->font_path)
    {
        ret = sys_window_font_path_add(ctx, conf->font_path);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
    }

    if (conf->font_name) { font_name = conf->font_name; }

    ret = sys_window_font_open(ctx, font_name);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ctx->width = conf->width;
    ctx->height = conf->height;
    ctx->window = ctx->xcb.generate_id(ctx->conn);
    window_vals[LDG_SYS_WINDOW_WINDOW_VAL_GRAVITY_IDX] = XCB_GRAVITY_NORTH_WEST;
    window_vals[LDG_SYS_WINDOW_WINDOW_VAL_EVENT_IDX] = XCB_EVENT_MASK_EXPOSURE | XCB_EVENT_MASK_STRUCTURE_NOTIFY | XCB_EVENT_MASK_KEY_PRESS | XCB_EVENT_MASK_KEY_RELEASE | XCB_EVENT_MASK_BUTTON_PRESS | XCB_EVENT_MASK_BUTTON_RELEASE | XCB_EVENT_MASK_POINTER_MOTION | XCB_EVENT_MASK_FOCUS_CHANGE;
    ctx->xcb.create_window(ctx->conn, XCB_COPY_FROM_PARENT, ctx->window, screen->root, LDG_SYS_WINDOW_COORD_ORIG, LDG_SYS_WINDOW_COORD_ORIG, (uint16_t)conf->width, (uint16_t)conf->height, LDG_SYS_WINDOW_BORDER_NONE, XCB_WINDOW_CLASS_INPUT_OUTPUT, screen->root_visual, XCB_CW_BIT_GRAVITY | XCB_CW_EVENT_MASK, window_vals);

    if (conf->title) { title = conf->title; }

    ctx->xcb.change_property(ctx->conn, XCB_PROP_MODE_REPLACE, ctx->window, XCB_ATOM_WM_NAME, XCB_ATOM_STRING, LDG_SYS_WINDOW_PROP_FMT_BYTE, (uint32_t)strlen(title), title);

    ret = sys_window_atom_get(&ctx->xcb, ctx->conn, LDG_SYS_WINDOW_ATOM_PROTOCOLS, &ctx->atom_protocols);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = sys_window_atom_get(&ctx->xcb, ctx->conn, LDG_SYS_WINDOW_ATOM_DELETE, &ctx->atom_delete);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ctx->xcb.change_property(ctx->conn, XCB_PROP_MODE_REPLACE, ctx->window, ctx->atom_protocols, XCB_ATOM_ATOM, LDG_SYS_WINDOW_PROP_FMT_DWORD, LDG_SYS_WINDOW_PROTOCOL_CUNT, &ctx->atom_delete);

    ctx->gc = ctx->xcb.generate_id(ctx->conn);
    gc_vals[LDG_SYS_WINDOW_GC_VAL_FONT_IDX] = ctx->font;
    ctx->xcb.create_gc(ctx->conn, ctx->gc, ctx->window, XCB_GC_FOREGROUND | XCB_GC_BACKGROUND | XCB_GC_FONT | XCB_GC_GRAPHICS_EXPOSURES, gc_vals);

    ctx->tgt = ctx->window;
    ret = sys_window_back_grow(ctx, ctx->width, ctx->height);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ctx->xcb.map_window(ctx->conn, ctx->window);
    if (LDG_UNLIKELY(ctx->xcb.flush(ctx->conn) <= 0 || ctx->xcb.conn_fault_has(ctx->conn) != 0)) { return LDG_ERR_NET_CONN; }

    ctx->wait_fd = (uint32_t)ctx->xcb.get_file_desc(ctx->conn);

    return LDG_ERR_AOK;
}

static uint32_t sys_window_scan_get(uint32_t keycode)
{
    const uint8_t evdev[] = { 96, 97, 98, 99, 100, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 119, 125, 126, 127 };
    const uint16_t scan[] = { 0x11C, 0x11D, 0x135, 0x137, 0x138, 0x147, 0x148, 0x149, 0x14B, 0x14D, 0x14F, 0x150, 0x151, 0x152, 0x153, 0x146, 0x15B, 0x15C, 0x15D };
    uint32_t code = 0;
    uint32_t idx = 0;

    if (keycode < LDG_SYS_WINDOW_KEYCODE_OFF) { return LDG_SYS_WINDOW_SCAN_NONE; }

    code = keycode - LDG_SYS_WINDOW_KEYCODE_OFF;
    if (code <= LDG_SYS_WINDOW_SCAN_PLAIN_MAX) { return code; }

    while (idx < sizeof(evdev))
    {
        if (evdev[idx] == code) { return scan[idx]; }

        idx++;
    }

    return LDG_SYS_WINDOW_SCAN_NONE;
}

static uint32_t sys_window_modifier_get(sys_window_ctx_t *ctx, uint32_t state, uint32_t key, uint32_t kind)
{
    const uint16_t scan[] = { 0x2A, 0x36, 0x1D, 0x11D, 0x38, 0x138, 0x46, 0x152, 0x45, 0x3A };
    const uint8_t mask[] = { LDG_SYS_WINDOW_MOD_LHS_SHIFT, LDG_SYS_WINDOW_MOD_RHS_SHIFT, LDG_SYS_WINDOW_MOD_CONTROL, LDG_SYS_WINDOW_MOD_CONTROL, LDG_SYS_WINDOW_MOD_ALT, LDG_SYS_WINDOW_MOD_ALT, LDG_SYS_WINDOW_MOD_SCROLL_LOCK, LDG_SYS_WINDOW_MOD_INSERT, LDG_SYS_WINDOW_MOD_NUM_LOCK, LDG_SYS_WINDOW_MOD_CAPS_LOCK };
    uint32_t modifier = 0;
    uint32_t tracked = ctx->modifier;
    uint32_t own = 0;
    uint32_t idx = 0;

    while (idx < sizeof(mask))
    {
        if (scan[idx] == key) { own = mask[idx]; }

        idx++;
    }

    if ((state & XCB_MOD_MASK_CONTROL) != 0) { modifier |= LDG_SYS_WINDOW_MOD_CONTROL; }

    if ((state & XCB_MOD_MASK_1) != 0) { modifier |= LDG_SYS_WINDOW_MOD_ALT; }

    if ((state & XCB_MOD_MASK_2) != 0) { modifier |= LDG_SYS_WINDOW_MOD_NUM_LOCK; }

    if ((state & XCB_MOD_MASK_LOCK) != 0) { modifier |= LDG_SYS_WINDOW_MOD_CAPS_LOCK; }

    if ((own & LDG_SYS_WINDOW_MOD_SHIFT) == 0) { if ((state & XCB_MOD_MASK_SHIFT) == 0) { tracked &= ~(uint32_t)LDG_SYS_WINDOW_MOD_SHIFT; }
        else if ((tracked & LDG_SYS_WINDOW_MOD_SHIFT) == 0) { tracked |= LDG_SYS_WINDOW_MOD_LHS_SHIFT; } }

    if (kind == LDG_SYS_WINDOW_EVENT_KEY_DOWN)
    {
        tracked |= own & LDG_SYS_WINDOW_MOD_SHIFT;
        tracked ^= own & (LDG_SYS_WINDOW_MOD_SCROLL_LOCK | LDG_SYS_WINDOW_MOD_INSERT);
        modifier |= own & (LDG_SYS_WINDOW_MOD_CONTROL | LDG_SYS_WINDOW_MOD_ALT);
        modifier ^= own & (LDG_SYS_WINDOW_MOD_NUM_LOCK | LDG_SYS_WINDOW_MOD_CAPS_LOCK);
    }

    if (kind == LDG_SYS_WINDOW_EVENT_KEY_UP)
    {
        tracked &= ~(own & LDG_SYS_WINDOW_MOD_SHIFT);
        modifier &= ~(own & (LDG_SYS_WINDOW_MOD_CONTROL | LDG_SYS_WINDOW_MOD_ALT));
    }

    ctx->modifier = (uint8_t)tracked;

    return modifier | tracked;
}

static uint32_t sys_window_event_convert(sys_window_ctx_t *ctx, xcb_generic_event_t *raw, ldg_sys_window_event_t *out)
{
    xcb_key_press_event_t *next = 0x0;
    xcb_expose_event_t *expose = (xcb_expose_event_t *)raw;
    xcb_configure_notify_event_t *configure = (xcb_configure_notify_event_t *)raw;
    xcb_client_message_event_t *notice = (xcb_client_message_event_t *)raw;
    xcb_key_press_event_t *key_event = (xcb_key_press_event_t *)raw;
    xcb_button_press_event_t *btn_event = (xcb_button_press_event_t *)raw;
    xcb_motion_notify_event_t *motion = (xcb_motion_notify_event_t *)raw;
    uint32_t code = (uint32_t)raw->response_type & LDG_SYS_WINDOW_EVENT_CODE_MASK;
    uint32_t ret = 0x0;

    switch (code)
    {
        case XCB_EXPOSE:
        {
            if (ctx->back_buff_en == LDG_TRUTH_TRUE)
            {
                ctx->xcb.cpy_area(ctx->conn, ctx->back_pixmap, ctx->window, ctx->gc, (int16_t)expose->x, (int16_t)expose->y, (int16_t)expose->x, (int16_t)expose->y, expose->width, expose->height);
                return LDG_ERR_EMPTY;
            }

            out->kind = LDG_SYS_WINDOW_EVENT_EXPOSE;
            out->pos_x = expose->x;
            out->pos_y = expose->y;
            out->width = expose->width;
            out->height = expose->height;
            return LDG_ERR_AOK;
        }

        case XCB_CONFIGURE_NOTIFY:
        {
            if (configure->width == ctx->width && configure->height == ctx->height) { return LDG_ERR_EMPTY; }

            ret = sys_window_back_grow(ctx, configure->width, configure->height);
            if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

            ctx->width = configure->width;
            ctx->height = configure->height;
            out->kind = LDG_SYS_WINDOW_EVENT_RESIZE;
            out->width = configure->width;
            out->height = configure->height;
            return LDG_ERR_AOK;
        }

        case XCB_CLIENT_MESSAGE:
        {
            if (notice->type != ctx->atom_protocols || notice->data.data32[0] != ctx->atom_delete) { return LDG_ERR_EMPTY; }

            out->kind = LDG_SYS_WINDOW_EVENT_CLOSE;
            return LDG_ERR_AOK;
        }

        case XCB_FOCUS_IN:
        {
            out->kind = LDG_SYS_WINDOW_EVENT_FOCUS_IN;
            return LDG_ERR_AOK;
        }

        case XCB_FOCUS_OUT:
        {
            out->kind = LDG_SYS_WINDOW_EVENT_FOCUS_OUT;
            return LDG_ERR_AOK;
        }

        case XCB_KEY_PRESS:
        case XCB_KEY_RELEASE:
        {
            out->kind = LDG_SYS_WINDOW_EVENT_KEY_UP;
            if (code == XCB_KEY_PRESS) { out->kind = LDG_SYS_WINDOW_EVENT_KEY_DOWN; }

            out->key = sys_window_scan_get(key_event->detail);
            if (code == XCB_KEY_RELEASE) { next = (xcb_key_press_event_t *)ctx->xcb.poll_for_event(ctx->conn); }

            if (next && ((uint32_t)next->response_type & LDG_SYS_WINDOW_EVENT_CODE_MASK) == XCB_KEY_PRESS && next->detail == key_event->detail && next->time == key_event->time)
            {
                out->kind = LDG_SYS_WINDOW_EVENT_KEY_REPEAT;
                free(next);
                next = 0x0;
            }

            if (next) { ctx->pending = (xcb_generic_event_t *)next; }

            out->modifier = sys_window_modifier_get(ctx, key_event->state, out->key, out->kind);
            return LDG_ERR_AOK;
        }

        case XCB_BUTTON_PRESS:
        case XCB_BUTTON_RELEASE:
        {
            out->kind = LDG_SYS_WINDOW_EVENT_MOUSE_UP;
            if (code == XCB_BUTTON_PRESS) { out->kind = LDG_SYS_WINDOW_EVENT_MOUSE_DOWN; }

            if (btn_event->detail >= LDG_SYS_WINDOW_WHEEL_BTN_MIN && btn_event->detail <= LDG_SYS_WINDOW_WHEEL_BTN_MAX)
            {
                if (code == XCB_BUTTON_RELEASE) { return LDG_ERR_EMPTY; }

                out->kind = LDG_SYS_WINDOW_EVENT_MOUSE_WHEEL;
            }

            out->btn = btn_event->detail;
            out->modifier = sys_window_modifier_get(ctx, btn_event->state, LDG_SYS_WINDOW_SCAN_NONE, out->kind);
            if (btn_event->event_x > 0) { out->pos_x = (uint32_t)btn_event->event_x; }

            if (btn_event->event_y > 0) { out->pos_y = (uint32_t)btn_event->event_y; }

            return LDG_ERR_AOK;
        }

        case XCB_MOTION_NOTIFY:
        {
            out->kind = LDG_SYS_WINDOW_EVENT_MOUSE_MOV;
            out->modifier = sys_window_modifier_get(ctx, motion->state, LDG_SYS_WINDOW_SCAN_NONE, out->kind);
            if (motion->event_x > 0) { out->pos_x = (uint32_t)motion->event_x; }

            if (motion->event_y > 0) { out->pos_y = (uint32_t)motion->event_y; }

            return LDG_ERR_AOK;
        }

        default: { break;
        }
    }

    return LDG_ERR_EMPTY;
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
    xcb_screen_t *screen = 0x0;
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
    ctx->back_buff_en = conf->back_buff_en;

    ret = sys_window_conn_open(&ctx->xcb, &ctx->lib, &ctx->conn, &screen);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        cleanup = ldg_mem_dealloc(ctx);
        if (LDG_UNLIKELY(cleanup != LDG_ERR_AOK)) { return cleanup; }

        return ret;
    }

    ret = sys_window_setup(ctx, conf, screen);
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

    *out = (void *)(uintptr_t)ctx->window;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_title_set(void *window, const char *title)
{
    sys_window_ctx_t *ctx = (sys_window_ctx_t *)window;

    if (LDG_UNLIKELY(!ctx || !title)) { return LDG_ERR_FUNC_ARG_NULL; }

    ctx->xcb.change_property(ctx->conn, XCB_PROP_MODE_REPLACE, ctx->window, XCB_ATOM_WM_NAME, XCB_ATOM_STRING, LDG_SYS_WINDOW_PROP_FMT_BYTE, (uint32_t)strlen(title), title);
    if (LDG_UNLIKELY(ctx->xcb.flush(ctx->conn) <= 0)) { return LDG_ERR_NET_SEND; }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_event_poll(void *window, ldg_sys_window_event_t *out)
{
    ldg_sys_window_event_t blank = LDG_STRUCT_ZERO_INIT;
    sys_window_ctx_t *ctx = (sys_window_ctx_t *)window;
    xcb_generic_event_t *raw = 0x0;
    uint32_t ret = LDG_ERR_EMPTY;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = blank;

    if (LDG_UNLIKELY(!ctx)) { return LDG_ERR_FUNC_ARG_NULL; }

    while (ret == LDG_ERR_EMPTY)
    {
        raw = ctx->pending;
        ctx->pending = 0x0;
        if (!raw) { raw = ctx->xcb.poll_for_event(ctx->conn); }

        if (!raw)
        {
            if (LDG_UNLIKELY(ctx->xcb.flush(ctx->conn) <= 0 || ctx->xcb.conn_fault_has(ctx->conn) != 0)) { return LDG_ERR_CLOSED; }

            return LDG_ERR_EMPTY;
        }

        ret = sys_window_event_convert(ctx, raw, out);
        free(raw);
    }

    return ret;
}

uint32_t ldg_sys_window_event_wait(void *window, uint64_t timeout)
{
    struct pollfd watch = LDG_STRUCT_ZERO_INIT;
    sys_window_ctx_t *ctx = (sys_window_ctx_t *)window;
    int32_t span = LDG_SYS_WINDOW_WAIT_FOREVER;
    int32_t ready = 0;

    if (LDG_UNLIKELY(!ctx)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (ctx->pending) { return LDG_ERR_AOK; }

    ctx->pending = ctx->xcb.poll_for_event(ctx->conn);
    if (ctx->pending) { return LDG_ERR_AOK; }

    if (LDG_UNLIKELY(ctx->xcb.flush(ctx->conn) <= 0)) { return LDG_ERR_CLOSED; }

    if (timeout < INT32_MAX) { span = (int32_t)timeout; }

    watch.fd = (int32_t)ctx->wait_fd;
    watch.events = POLLIN;
    ready = (int32_t)poll(&watch, LDG_SYS_WINDOW_WAIT_FD_CUNT, span);
    if (ready == 0) { return LDG_ERR_TIMEOUT; }

    if (LDG_UNLIKELY(ready < 0)) { return LDG_ERR_INTERRUPTED; }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_event_handle_get(void *window, void **out)
{
    sys_window_ctx_t *ctx = (sys_window_ctx_t *)window;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;

    if (LDG_UNLIKELY(!ctx)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = (void *)(uintptr_t)ctx->wait_fd;

    return LDG_ERR_AOK;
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
    uint32_t colors[LDG_SYS_WINDOW_COLOR_CUNT] = LDG_ARR_ZERO_INIT;
    sys_window_ctx_t *ctx = (sys_window_ctx_t *)window;
    uint32_t done = 0;
    uint32_t chunk = 0;
    uint32_t cursor = 0;
    uint32_t idx = 0;

    if (LDG_UNLIKELY(!ctx || !txt)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(pos_x > INT16_MAX || pos_y + ctx->font_ascent > INT16_MAX || len > INT16_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (len == 0) { return LDG_ERR_AOK; }

    colors[LDG_SYS_WINDOW_COLOR_FG_IDX] = fg;
    colors[LDG_SYS_WINDOW_COLOR_BG_IDX] = bg;
    ctx->xcb.change_gc(ctx->conn, ctx->gc, XCB_GC_FOREGROUND | XCB_GC_BACKGROUND, colors);
    for (done = 0; done < len; done += chunk)
    {
        chunk = len - done;
        if (chunk > LDG_SYS_WINDOW_TXT_CHUNK_MAX) { chunk = LDG_SYS_WINDOW_TXT_CHUNK_MAX; }

        cursor = pos_x + done * ctx->cell_width;
        if (cursor > INT16_MAX) { return LDG_ERR_AOK; }

        for (idx = 0; idx < chunk; idx++)
        {
            txt_ascii[idx] = txt[done + idx];
            if (txt_ascii[idx] > LDG_ASCII_MAX) { txt_ascii[idx] = LDG_SYS_WINDOW_CHAR_INVALID; }
        }

        ctx->xcb.img_txt_8(ctx->conn, (uint8_t)chunk, ctx->tgt, ctx->gc, (int16_t)cursor, (int16_t)(pos_y + ctx->font_ascent), (const char *)txt_ascii);
    }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_rectangle_fill(void *window, uint32_t pos_x, uint32_t pos_y, uint32_t width, uint32_t height, uint32_t color)
{
    xcb_rectangle_t area = LDG_STRUCT_ZERO_INIT;
    sys_window_ctx_t *ctx = (sys_window_ctx_t *)window;

    if (LDG_UNLIKELY(!ctx)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(pos_x > INT16_MAX || pos_y > INT16_MAX || width > INT16_MAX || height > INT16_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (width == 0 || height == 0) { return LDG_ERR_AOK; }

    area.x = (int16_t)pos_x;
    area.y = (int16_t)pos_y;
    area.width = (uint16_t)width;
    area.height = (uint16_t)height;
    ctx->xcb.change_gc(ctx->conn, ctx->gc, XCB_GC_FOREGROUND, &color);
    ctx->xcb.poly_fill_rectangle(ctx->conn, ctx->tgt, ctx->gc, LDG_SYS_WINDOW_RECTANGLE_CUNT, &area);

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_img_draw(void *window, uint32_t pos_x, uint32_t pos_y, uint32_t width, uint32_t height, const uint8_t *pxl, uint32_t stride)
{
    sys_window_ctx_t *ctx = (sys_window_ctx_t *)window;
    uint64_t req_max = 0;
    uint64_t row_size = 0;
    uint32_t rows_max = LDG_SYS_WINDOW_ROW_SINGLE;
    uint32_t rows = 0;
    uint32_t row = 0;

    if (LDG_UNLIKELY(!ctx || !pxl)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(pos_x > INT16_MAX || pos_y > INT16_MAX || width > INT16_MAX || height > INT16_MAX || pos_y + height > INT16_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(width == 0 || height == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(stride < width * LDG_SYS_WINDOW_PXL_BYTES || stride % LDG_SYS_WINDOW_PXL_BYTES != 0 || stride > INT32_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    row_size = (uint64_t)width * LDG_SYS_WINDOW_PXL_BYTES;
    req_max = (uint64_t)ctx->xcb.get_max_req_len(ctx->conn) * LDG_SYS_WINDOW_REQ_UNIT_BYTES;
    if (LDG_UNLIKELY(req_max < LDG_SYS_WINDOW_REQ_HDR_MAX + row_size)) { return LDG_ERR_OVERFLOW; }

    if (stride == row_size) { rows_max = (uint32_t)((req_max - LDG_SYS_WINDOW_REQ_HDR_MAX) / row_size); }

    for (row = 0; row < height; row += rows)
    {
        rows = height - row;
        if (rows > rows_max) { rows = rows_max; }

        ctx->xcb.put_img(ctx->conn, XCB_IMAGE_FORMAT_Z_PIXMAP, ctx->tgt, ctx->gc, (uint16_t)width, (uint16_t)rows, (int16_t)pos_x, (int16_t)(pos_y + row), LDG_SYS_WINDOW_PUDDING_NONE, LDG_SYS_WINDOW_DEPTH, (uint32_t)(rows * row_size), pxl + (uint64_t)row * stride);
    }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_window_present(void *window)
{
    sys_window_ctx_t *ctx = (sys_window_ctx_t *)window;

    if (LDG_UNLIKELY(!ctx)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (ctx->back_buff_en == LDG_TRUTH_TRUE) { ctx->xcb.cpy_area(ctx->conn, ctx->back_pixmap, ctx->window, ctx->gc, LDG_SYS_WINDOW_COORD_ORIG, LDG_SYS_WINDOW_COORD_ORIG, LDG_SYS_WINDOW_COORD_ORIG, LDG_SYS_WINDOW_COORD_ORIG, (uint16_t)ctx->width, (uint16_t)ctx->height); }

    if (LDG_UNLIKELY(ctx->xcb.flush(ctx->conn) <= 0)) { return LDG_ERR_NET_SEND; }

    return LDG_ERR_AOK;
}
