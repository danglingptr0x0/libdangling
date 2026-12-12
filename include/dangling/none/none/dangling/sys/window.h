#ifndef LDG_SYS_WINDOW_H
#define LDG_SYS_WINDOW_H

#include <stdint.h>
#include <dangling/core/macros.h>

#define LDG_SYS_WINDOW_FLASH_TGT_CAPTION 0x1U
#define LDG_SYS_WINDOW_FLASH_TGT_TRAY 0x2U
#define LDG_SYS_WINDOW_FLASH_TGT_ALL (LDG_SYS_WINDOW_FLASH_TGT_CAPTION | LDG_SYS_WINDOW_FLASH_TGT_TRAY)

#define LDG_SYS_WINDOW_FLASH_CUNT_DEFAULT 3U
#define LDG_SYS_WINDOW_FLASH_PERIOD_SYS 0U

typedef struct ldg_sys_window_flash_conf
{
    uint32_t cunt;
    uint32_t period;
    uint32_t tgt;
    uint8_t until_focus;
    uint8_t pudding[3];
} ldg_sys_window_flash_conf_t;

#define LDG_SYS_WINDOW_EVENT_CLOSE 0
#define LDG_SYS_WINDOW_EVENT_RESIZE 1
#define LDG_SYS_WINDOW_EVENT_EXPOSE 2
#define LDG_SYS_WINDOW_EVENT_FOCUS_IN 3
#define LDG_SYS_WINDOW_EVENT_FOCUS_OUT 4
#define LDG_SYS_WINDOW_EVENT_KEY_DOWN 5
#define LDG_SYS_WINDOW_EVENT_KEY_UP 6
#define LDG_SYS_WINDOW_EVENT_MOUSE_MOV 7
#define LDG_SYS_WINDOW_EVENT_MOUSE_DOWN 8
#define LDG_SYS_WINDOW_EVENT_MOUSE_UP 9
#define LDG_SYS_WINDOW_EVENT_MOUSE_WHEEL 10
#define LDG_SYS_WINDOW_EVENT_KEY_REPEAT 11

#define LDG_SYS_WINDOW_SCAN_NONE 0
#define LDG_SYS_WINDOW_SCAN_EXTENDED 0x100

#define LDG_SYS_WINDOW_MOD_RHS_SHIFT 0x01
#define LDG_SYS_WINDOW_MOD_LHS_SHIFT 0x02
#define LDG_SYS_WINDOW_MOD_CONTROL 0x04
#define LDG_SYS_WINDOW_MOD_ALT 0x08
#define LDG_SYS_WINDOW_MOD_SCROLL_LOCK 0x10
#define LDG_SYS_WINDOW_MOD_NUM_LOCK 0x20
#define LDG_SYS_WINDOW_MOD_CAPS_LOCK 0x40
#define LDG_SYS_WINDOW_MOD_INSERT 0x80
#define LDG_SYS_WINDOW_MOD_SHIFT (LDG_SYS_WINDOW_MOD_RHS_SHIFT | LDG_SYS_WINDOW_MOD_LHS_SHIFT)

#define LDG_SYS_WINDOW_WIDTH_DEFAULT 640
#define LDG_SYS_WINDOW_HEIGHT_DEFAULT 400
#define LDG_SYS_WINDOW_EVENT_CAP_DEFAULT 256
#define LDG_SYS_WINDOW_FONT_SIZE_SYS 0

typedef struct ldg_sys_window_conf
{
    const char *title;
    const char *font_name;
    const char *font_path;
    uint32_t width;
    uint32_t height;
    uint32_t font_size;
    uint32_t event_cap;
    uint8_t back_buff_en;
    uint8_t pudding[7];
} ldg_sys_window_conf_t;

typedef struct ldg_sys_window_event
{
    uint32_t kind;
    uint32_t key;
    uint32_t modifier;
    uint32_t pos_x;
    uint32_t pos_y;
    uint32_t width;
    uint32_t height;
    uint32_t btn;
} ldg_sys_window_event_t;

LDG_EXPORT uint32_t ldg_sys_window_flash_conf_default_get(ldg_sys_window_flash_conf_t *out);
LDG_EXPORT uint32_t ldg_sys_window_flash(void *native_window, const ldg_sys_window_flash_conf_t *conf);
LDG_EXPORT uint32_t ldg_sys_window_flash_stop(void *native_window);
LDG_EXPORT uint32_t ldg_sys_window_term_get(void **out);
LDG_EXPORT uint32_t ldg_sys_window_capture_exclude_set(void *native_window, uint8_t en);
LDG_EXPORT uint8_t ldg_sys_window_capture_active_is(void);
LDG_EXPORT uint32_t ldg_sys_window_conf_default_get(ldg_sys_window_conf_t *out);
LDG_EXPORT uint32_t ldg_sys_window_create(const ldg_sys_window_conf_t *conf, void **out);
LDG_EXPORT uint32_t ldg_sys_window_destroy(void *window);
LDG_EXPORT uint32_t ldg_sys_window_native_get(void *window, void **out);
LDG_EXPORT uint32_t ldg_sys_window_title_set(void *window, const char *title);
LDG_EXPORT uint32_t ldg_sys_window_event_poll(void *window, ldg_sys_window_event_t *out);
LDG_EXPORT uint32_t ldg_sys_window_event_wait(void *window, uint64_t timeout);
LDG_EXPORT uint32_t ldg_sys_window_event_handle_get(void *window, void **out);
LDG_EXPORT uint32_t ldg_sys_window_cell_size_get(void *window, uint32_t *width, uint32_t *height);
LDG_EXPORT uint32_t ldg_sys_window_text_draw(void *window, uint32_t pos_x, uint32_t pos_y, const uint8_t *text, uint32_t len, uint32_t fg, uint32_t bg);
LDG_EXPORT uint32_t ldg_sys_window_rectangle_fill(void *window, uint32_t pos_x, uint32_t pos_y, uint32_t width, uint32_t height, uint32_t color);
LDG_EXPORT uint32_t ldg_sys_window_img_draw(void *window, uint32_t pos_x, uint32_t pos_y, uint32_t width, uint32_t height, const uint8_t *pixels, uint32_t stride);
LDG_EXPORT uint32_t ldg_sys_window_present(void *window);

#endif
