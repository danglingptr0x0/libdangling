#include <string.h>
#include <systemd/sd-bus.h>

#include <dangling/core/err.h>
#include <dangling/mem/cpy.h>
#include <dangling/str/str.h>

#include "browser.h"
#include "props.h"

#define MEDIA_UTF8_CONT_MASK 0xC0U
#define MEDIA_UTF8_CONT_TAG 0x80U
#define MEDIA_ARTIST_SEP ", "

typedef enum media_dict_kind
{
    MEDIA_DICT_PLAYER,
    MEDIA_DICT_METADATA,
    MEDIA_DICT_ROOT
} media_dict_kind_t;

typedef struct media_props
{
    ldg_sys_media_info_t *info;
    const char *desktop_entry;
    const char *identity;
    uint8_t can;
    uint8_t pudding[7];
} media_props_t;

static uint32_t media_text_add(char *dst, uint64_t *used, const char *src)
{
    uint64_t start = *used;
    uint64_t len = 0;
    uint32_t ret = 0;
    uint8_t truncated = LDG_TRUTH_FALSE;

    if (!src[0]) { return LDG_ERR_AOK; }

    if (start) { start += sizeof(MEDIA_ARTIST_SEP) - LDG_STR_TERM_SIZE; }

    if (start >= LDG_SYS_MEDIA_TEXT_MAX - LDG_STR_TERM_SIZE) { return LDG_ERR_AOK; }

    ret = ldg_str_len_get(src, LDG_SYS_MEDIA_TEXT_MAX - start, &len);
    if (ret == LDG_ERR_STR_TRUNC)
    {
        truncated = LDG_TRUTH_TRUE;
        len--;
        while (len && ((uint8_t)src[len] & MEDIA_UTF8_CONT_MASK) == MEDIA_UTF8_CONT_TAG) { len--; }
    }
    else if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (len)
    {
        if (*used)
        {
            ret = ldg_mem_cpy(dst + *used, MEDIA_ARTIST_SEP, sizeof(MEDIA_ARTIST_SEP) - LDG_STR_TERM_SIZE);
            if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
        }

        ret = ldg_mem_cpy(dst + start, src, len);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

        dst[start + len] = LDG_STR_TERM;
    }

    *used = truncated ? LDG_SYS_MEDIA_TEXT_MAX : start + len;
    return LDG_ERR_AOK;
}

static uint32_t media_artists_rd(sd_bus_message *reply, char *out)
{
    const char *text = 0x0;
    uint64_t used = 0;
    int32_t status = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(sd_bus_message_enter_container(reply, 'a', "s") <= 0)) { return LDG_ERR_IO_FMT; }

    while ((status = sd_bus_message_read(reply, "s", &text)) > 0)
    {
        ret = media_text_add(out, &used, text);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
    }
    if (LDG_UNLIKELY(status < 0 || sd_bus_message_exit_container(reply) < 0)) { return LDG_ERR_IO_FMT; }

    return LDG_ERR_AOK;
}

static uint32_t media_time_rd(sd_bus_message *reply, uint64_t *out)
{
    int64_t time = 0;

    if (LDG_UNLIKELY(sd_bus_message_read(reply, "x", &time) <= 0)) { return LDG_ERR_IO_FMT; }

    *out = time > 0 ? (uint64_t)time / LDG_US_PER_MS : 0;
    return LDG_ERR_AOK;
}

static uint32_t media_metadata_field_rd(sd_bus_message *reply, const char *key, const char *sig, ldg_sys_media_info_t *out)
{
    const char *text = 0x0;
    char *dst = 0x0;
    uint64_t used = 0;

    if (strcmp(key, "mpris:length") == 0 && strcmp(sig, "x") == 0) { return media_time_rd(reply, &out->len); }

    if (strcmp(key, "xesam:artist") == 0 && strcmp(sig, "as") == 0) { return media_artists_rd(reply, out->artist); }

    if (strcmp(sig, "s") == 0) { if (strcmp(key, "xesam:title") == 0) { dst = out->title; }
        else if (strcmp(key, "xesam:album") == 0) { dst = out->album; } }

    if (dst)
    {
        if (LDG_UNLIKELY(sd_bus_message_read(reply, "s", &text) <= 0)) { return LDG_ERR_IO_FMT; }

        return media_text_add(dst, &used, text);
    }

    if (LDG_UNLIKELY(sd_bus_message_skip(reply, sig) <= 0)) { return LDG_ERR_IO_FMT; }

    return LDG_ERR_AOK;
}

static uint32_t media_playback_field_rd(sd_bus_message *reply, const char *key, const char *sig, ldg_sys_media_info_t *out, uint8_t *can)
{
    const char *text = 0x0;
    uint8_t mask = 0;
    int32_t enabled = 0;

    if (strcmp(key, "PlaybackStatus") == 0)
    {
        if (LDG_UNLIKELY(strcmp(sig, "s") != 0 || sd_bus_message_read(reply, "s", &text) <= 0)) { return LDG_ERR_IO_FMT; }

        if (strcmp(text, "Playing") == 0) { out->status = LDG_SYS_MEDIA_STATUS_PLAYING; }
        else if (strcmp(text, "Paused") == 0) { out->status = LDG_SYS_MEDIA_STATUS_PAUSED; }
        else if (strcmp(text, "Stopped") == 0) { out->status = LDG_SYS_MEDIA_STATUS_STOPPED; }
        else { return LDG_ERR_IO_FMT; }

        return LDG_ERR_AOK;
    }

    if (strcmp(key, "Position") == 0 && strcmp(sig, "x") == 0) { return media_time_rd(reply, &out->pos); }

    if (strcmp(sig, "b") == 0)
    {
        if (strcmp(key, "CanControl") == 0) { mask = LDG_SYS_MEDIA_CAN_ALL; }
        else if (strcmp(key, "CanPlay") == 0) { mask = LDG_SYS_MEDIA_CAN_PLAY; }
        else if (strcmp(key, "CanPause") == 0) { mask = LDG_SYS_MEDIA_CAN_PAUSE; }
        else if (strcmp(key, "CanGoNext") == 0) { mask = LDG_SYS_MEDIA_CAN_NEXT; }
        else if (strcmp(key, "CanGoPrevious") == 0) { mask = LDG_SYS_MEDIA_CAN_PREV; }

        if (LDG_UNLIKELY(sd_bus_message_read(reply, "b", &enabled) <= 0)) { return LDG_ERR_IO_FMT; }

        if (!enabled) { *can &= (uint8_t) ~mask; }

        return LDG_ERR_AOK;
    }

    if (LDG_UNLIKELY(sd_bus_message_skip(reply, sig) <= 0)) { return LDG_ERR_IO_FMT; }

    return LDG_ERR_AOK;
}

static uint32_t media_root_field_rd(sd_bus_message *reply, const char *key, const char *sig, media_props_t *props)
{
    const char **dst = 0x0;

    if (strcmp(sig, "s") == 0) { if (strcmp(key, "DesktopEntry") == 0) { dst = &props->desktop_entry; }
        else if (strcmp(key, "Identity") == 0) { dst = &props->identity; } }

    if (dst) { if (LDG_UNLIKELY(sd_bus_message_read(reply, "s", dst) <= 0)) { return LDG_ERR_IO_FMT; } }
    else if (LDG_UNLIKELY(sd_bus_message_skip(reply, sig) <= 0)) { return LDG_ERR_IO_FMT; }

    return LDG_ERR_AOK;
}

static uint32_t media_dict_rd(sd_bus_message *reply, media_props_t *props, media_dict_kind_t kind)
{
    const char *key = 0x0;
    const char *sig = 0x0;
    int32_t status = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(sd_bus_message_enter_container(reply, 'a', "{sv}") <= 0)) { return LDG_ERR_IO_FMT; }

    while ((status = sd_bus_message_enter_container(reply, 'e', "sv")) > 0)
    {
        if (LDG_UNLIKELY(sd_bus_message_read(reply, "s", &key) <= 0 || sd_bus_message_peek_type(reply, 0x0, &sig) <= 0)) { return LDG_ERR_IO_FMT; }

        if (LDG_UNLIKELY(sd_bus_message_enter_container(reply, 'v', sig) <= 0)) { return LDG_ERR_IO_FMT; }

        if (kind == MEDIA_DICT_ROOT) { ret = media_root_field_rd(reply, key, sig, props); }
        else if (kind == MEDIA_DICT_METADATA) { ret = media_metadata_field_rd(reply, key, sig, props->info); }
        else if (strcmp(key, "Metadata") == 0 && strcmp(sig, "a{sv}") == 0) { ret = media_dict_rd(reply, props, MEDIA_DICT_METADATA); }
        else { ret = media_playback_field_rd(reply, key, sig, props->info, &props->can); }

        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

        if (LDG_UNLIKELY(sd_bus_message_exit_container(reply) < 0 || sd_bus_message_exit_container(reply) < 0)) { return LDG_ERR_IO_FMT; }
    }
    if (LDG_UNLIKELY(status < 0 || sd_bus_message_exit_container(reply) < 0)) { return LDG_ERR_IO_FMT; }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_media_props_rd(sd_bus_message *reply, ldg_sys_media_info_t *out, uint8_t *can)
{
    media_props_t props = { .info = out, .can = LDG_SYS_MEDIA_CAN_ALL };
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!reply || !out || !can)) { return LDG_ERR_FUNC_ARG_NULL; }

    *can = 0;
    out->status = LDG_SYS_MEDIA_STATUS_CLOSED;
    if (LDG_UNLIKELY(!sd_bus_message_has_signature(reply, "a{sv}"))) { return LDG_ERR_IO_FMT; }

    ret = media_dict_rd(reply, &props, MEDIA_DICT_PLAYER);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(out->status == LDG_SYS_MEDIA_STATUS_CLOSED)) { return LDG_ERR_IO_FMT; }

    *can = props.can;
    return LDG_ERR_AOK;
}

uint8_t ldg_sys_media_root_browser_is(sd_bus_message *reply, const char *instance)
{
    media_props_t props = LDG_STRUCT_ZERO_INIT;

    if (reply && sd_bus_message_has_signature(reply, "a{sv}") && media_dict_rd(reply, &props, MEDIA_DICT_ROOT) == LDG_ERR_AOK) { return ldg_sys_media_browser_is(instance, props.desktop_entry, props.identity); }

    return ldg_sys_media_browser_is(instance, 0x0, 0x0);
}
