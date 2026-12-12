#include <errno.h>
#include <string.h>
#include <systemd/sd-bus.h>

#include <dangling/core/err.h>
#include <dangling/mem/cpy.h>
#include <dangling/str/str.h>
#include <dangling/sys/info.h>

#include "props.h"

#define MEDIA_ROOT "org.mpris.MediaPlayer2"
#define MEDIA_PREFIX MEDIA_ROOT "."
#define MEDIA_PLAYER MEDIA_ROOT ".Player"
#define MEDIA_PATH "/org/mpris/MediaPlayer2"
#define MEDIA_PROPERTIES "org.freedesktop.DBus.Properties"
#define MEDIA_BUS "org.freedesktop.DBus"
#define MEDIA_BUS_PATH "/org/freedesktop/DBus"
#define MEDIA_PREFIX_LEN (sizeof(MEDIA_PREFIX) - LDG_STR_TERM_SIZE)

typedef enum media_order
{
    MEDIA_PLAYING,
    MEDIA_PLAYING_BROWSER,
    MEDIA_PAUSED,
    MEDIA_PAUSED_BROWSER,
    MEDIA_STOPPED,
    MEDIA_STOPPED_BROWSER,
    MEDIA_ORDER_CUNT
} media_order_t;

typedef struct media_query
{
    ldg_sys_media_info_t *list;
    uint32_t cap;
    uint32_t cunt;
    uint32_t end[MEDIA_ORDER_CUNT];
    char owner[LDG_SYS_MEDIA_TEXT_MAX];
    uint8_t can;
    uint8_t full;
    uint8_t pudding[6];
} media_query_t;

static uint32_t media_bus_res(int32_t status, const sd_bus_error *error)
{
    if (status >= 0) { return LDG_ERR_AOK; }

    if (sd_bus_error_has_name(error, SD_BUS_ERROR_NAME_HAS_NO_OWNER) || sd_bus_error_has_name(error, SD_BUS_ERROR_SERVICE_UNKNOWN) || sd_bus_error_has_name(error, SD_BUS_ERROR_UNKNOWN_OBJECT)) { return LDG_ERR_NOT_FOUND; }

    if (sd_bus_error_has_name(error, SD_BUS_ERROR_ACCESS_DENIED) || sd_bus_error_has_name(error, SD_BUS_ERROR_AUTH_FAILED)) { return LDG_ERR_DENIED; }

    if (sd_bus_error_has_name(error, SD_BUS_ERROR_NO_REPLY) || sd_bus_error_has_name(error, SD_BUS_ERROR_TIMEOUT) || sd_bus_error_has_name(error, SD_BUS_ERROR_TIMED_OUT)) { return LDG_ERR_TIMEOUT; }

    if (sd_bus_error_has_name(error, SD_BUS_ERROR_NOT_SUPPORTED) || sd_bus_error_has_name(error, SD_BUS_ERROR_UNKNOWN_METHOD) || sd_bus_error_has_name(error, SD_BUS_ERROR_UNKNOWN_INTERFACE)) { return LDG_ERR_UNSUPPORTED; }

    if (sd_bus_error_has_name(error, SD_BUS_ERROR_DISCONNECTED) || sd_bus_error_has_name(error, SD_BUS_ERROR_NO_SERVER)) { return LDG_ERR_IO_OPEN; }

    if (sd_bus_error_has_name(error, SD_BUS_ERROR_NO_MEMORY)) { return LDG_ERR_ALLOC_NULL; }

    if (sd_bus_error_is_set(error)) { return LDG_ERR_NET_RPC_FAIL; }

    if (status == -EACCES || status == -EPERM) { return LDG_ERR_DENIED; }

    if (status == -ETIMEDOUT) { return LDG_ERR_TIMEOUT; }

    if (status == -ENOTCONN || status == -ECONNRESET || status == -EPIPE) { return LDG_ERR_IO_OPEN; }

    if (status == -ENOMEM) { return LDG_ERR_ALLOC_NULL; }

    return LDG_ERR_NET_RPC_FAIL;
}

static uint32_t media_call(sd_bus *bus, const char *dst, const char *path, const char *interface, const char *member, const char *arg, sd_bus_message **out)
{
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *req = 0x0;
    int32_t status = 0;
    uint32_t res = 0;

    status = sd_bus_message_new_method_call(bus, &req, dst, path, interface, member);
    if (status >= 0) { status = sd_bus_message_set_auto_start(req, 0); }

    if (status >= 0 && arg) { status = sd_bus_message_append(req, "s", arg); }

    if (status >= 0) { status = sd_bus_call(bus, req, 0, &error, out); }

    res = media_bus_res(status, &error);
    sd_bus_error_free(&error);
    sd_bus_message_unref(req);
    return res;
}

static media_order_t media_order_get(ldg_sys_media_status_t status, uint8_t browser)
{
    if (status == LDG_SYS_MEDIA_STATUS_PLAYING) { return browser ? MEDIA_PLAYING_BROWSER : MEDIA_PLAYING; }

    if (status == LDG_SYS_MEDIA_STATUS_PAUSED) { return browser ? MEDIA_PAUSED_BROWSER : MEDIA_PAUSED; }

    return browser ? MEDIA_STOPPED_BROWSER : MEDIA_STOPPED;
}

static uint32_t media_query_insert(media_query_t *query, const ldg_sys_media_info_t *info, media_order_t order, const char *owner, uint8_t can)
{
    uint32_t at = order ? query->end[order - 1] : 0;
    uint32_t group = 0;
    uint32_t res = 0;
    uint32_t cunt = query->cunt;

    while (at < query->end[order] && strcmp(query->list[at].player, info->player) < 0) { at++; }
    if (cunt == query->cap) { query->full = LDG_TRUTH_TRUE; }
    else { cunt++; }

    if (at == query->cap) { return LDG_ERR_AOK; }

    if (at == 0)
    {
        res = ldg_str_rbrcpy(query->owner, owner, sizeof(query->owner));
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        query->can = can;
    }

    if (at < cunt - 1)
    {
        res = ldg_mem_mov(&query->list[at + 1], &query->list[at], (uint64_t)(cunt - at - 1) * sizeof(*info));
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    query->list[at] = *info;
    query->cunt = cunt;
    for (group = (uint32_t)order; group < MEDIA_ORDER_CUNT; group++) { if (query->end[group] < query->cap) { query->end[group]++; } }
    return LDG_ERR_AOK;
}

static uint32_t media_player_rd(sd_bus *bus, const char *name, uint8_t rank_is, media_query_t *query)
{
    ldg_sys_media_info_t info = LDG_STRUCT_ZERO_INIT;
    sd_bus_message *props = 0x0;
    sd_bus_message *root = 0x0;
    const char *owner = 0x0;
    uint8_t can = 0;
    uint8_t browser = LDG_TRUTH_FALSE;
    uint32_t res = 0;

    res = media_call(bus, name, MEDIA_PATH, MEDIA_PROPERTIES, "GetAll", MEDIA_PLAYER, &props);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    owner = sd_bus_message_get_sender(props);
    if (LDG_UNLIKELY(!owner || owner[0] != ':')) { res = LDG_ERR_IO_FMT; }

    if (res == LDG_ERR_AOK) { res = ldg_sys_media_props_rd(props, &info, &can); }

    if (res == LDG_ERR_AOK) { res = ldg_str_rbrcpy(info.player, name + MEDIA_PREFIX_LEN, sizeof(info.player)); }

    if (res == LDG_ERR_AOK)
    {
        if (rank_is)
        {
            uint32_t root_res = media_call(bus, owner, MEDIA_PATH, MEDIA_PROPERTIES, "GetAll", MEDIA_ROOT, &root);
            if (root_res == LDG_ERR_NOT_FOUND) { res = root_res; }
            else { browser = ldg_sys_media_root_browser_is(root, info.player); }
        }

        if (res == LDG_ERR_AOK) { res = media_query_insert(query, &info, media_order_get(info.status, browser), owner, can); }
    }

    sd_bus_message_unref(root);
    sd_bus_message_unref(props);
    return res;
}

static uint32_t media_list_rd(sd_bus *bus, media_query_t *query)
{
    sd_bus_message *names = 0x0;
    const char *name = 0x0;
    uint32_t first_err = LDG_ERR_AOK;
    uint32_t res = 0;
    int32_t status = 0;

    res = media_call(bus, MEDIA_BUS, MEDIA_BUS_PATH, MEDIA_BUS, "ListNames", 0x0, &names);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    status = sd_bus_message_enter_container(names, 'a', "s");
    if (status <= 0) { res = LDG_ERR_IO_FMT; }

    while (res == LDG_ERR_AOK && (status = sd_bus_message_read(names, "s", &name)) > 0)
    {
        uint32_t player_res = 0;
        if (strncmp(name, MEDIA_PREFIX, MEDIA_PREFIX_LEN) != 0 || strcmp(name, MEDIA_PREFIX "playerctld") == 0) { continue; }

        player_res = media_player_rd(bus, name, LDG_TRUTH_TRUE, query);
        if (player_res != LDG_ERR_AOK && player_res != LDG_ERR_NOT_FOUND && first_err == LDG_ERR_AOK) { first_err = player_res; }
    }
    sd_bus_message_unref(names);
    if (LDG_UNLIKELY(status < 0)) { return LDG_ERR_IO_FMT; }

    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (!query->cunt) { return first_err; }

    query->list[0].current = LDG_TRUTH_TRUE;
    return LDG_ERR_AOK;
}

uint32_t ldg_sys_media_list(ldg_sys_media_info_t *out, uint32_t cap, uint32_t *out_cunt)
{
    media_query_t query = { .list = out, .cap = cap };
    sd_bus *bus = 0x0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!out_cunt)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_cunt = 0;
    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!cap)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(sd_bus_open_user(&bus) < 0)) { return LDG_ERR_IO_OPEN; }

    res = media_list_rd(bus, &query);
    sd_bus_close_unref(bus);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    *out_cunt = query.cunt;
    return query.full ? LDG_ERR_FULL : LDG_ERR_AOK;
}

uint32_t ldg_sys_media_info_get(ldg_sys_media_info_t *out)
{
    uint32_t cunt = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    res = ldg_mem_zero(out, sizeof(*out));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_sys_media_list(out, 1, &cunt);
    if (res != LDG_ERR_AOK && res != LDG_ERR_FULL) { return res; }

    return cunt ? LDG_ERR_AOK : LDG_ERR_NOT_FOUND;
}

static uint32_t media_transport(const char *player, const char *method, uint8_t capability)
{
    ldg_sys_media_info_t info = LDG_STRUCT_ZERO_INIT;
    media_query_t query = { .list = &info, .cap = 1 };
    char name[LDG_SYS_MEDIA_TEXT_MAX] = MEDIA_PREFIX;
    sd_bus *bus = 0x0;
    uint32_t res = 0;

    if (player)
    {
        if (LDG_UNLIKELY(!player[0])) { return LDG_ERR_FUNC_ARG_INVALID; }

        res = ldg_str_rbrcpy(name + MEDIA_PREFIX_LEN, player, sizeof(name) - MEDIA_PREFIX_LEN);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK || sd_bus_service_name_is_valid(name) <= 0)) { return LDG_ERR_FUNC_ARG_INVALID; }
    }

    if (LDG_UNLIKELY(sd_bus_open_user(&bus) < 0)) { return LDG_ERR_IO_OPEN; }

    if (player) { res = media_player_rd(bus, name, LDG_TRUTH_FALSE, &query); }
    else { res = media_list_rd(bus, &query); }

    if (res == LDG_ERR_AOK) { if (!query.cunt) { res = LDG_ERR_NOT_FOUND; }
        else if (!(query.can & capability)) { res = LDG_ERR_UNSUPPORTED; }
        else { res = media_call(bus, query.owner, MEDIA_PATH, MEDIA_PLAYER, method, 0x0, 0x0); } }

    sd_bus_close_unref(bus);
    return res;
}

uint32_t ldg_sys_media_play(void)
{
    return media_transport(0x0, "Play", LDG_SYS_MEDIA_CAN_PLAY);
}

uint32_t ldg_sys_media_pause(void)
{
    return media_transport(0x0, "Pause", LDG_SYS_MEDIA_CAN_PAUSE);
}

uint32_t ldg_sys_media_next_skip(void)
{
    return media_transport(0x0, "Next", LDG_SYS_MEDIA_CAN_NEXT);
}

uint32_t ldg_sys_media_prev_skip(void)
{
    return media_transport(0x0, "Previous", LDG_SYS_MEDIA_CAN_PREV);
}

uint32_t ldg_sys_media_player_play(const char *player)
{
    if (LDG_UNLIKELY(!player)) { return LDG_ERR_FUNC_ARG_NULL; }

    return media_transport(player, "Play", LDG_SYS_MEDIA_CAN_PLAY);
}

uint32_t ldg_sys_media_player_pause(const char *player)
{
    if (LDG_UNLIKELY(!player)) { return LDG_ERR_FUNC_ARG_NULL; }

    return media_transport(player, "Pause", LDG_SYS_MEDIA_CAN_PAUSE);
}

uint32_t ldg_sys_media_player_next_skip(const char *player)
{
    if (LDG_UNLIKELY(!player)) { return LDG_ERR_FUNC_ARG_NULL; }

    return media_transport(player, "Next", LDG_SYS_MEDIA_CAN_NEXT);
}

uint32_t ldg_sys_media_player_prev_skip(const char *player)
{
    if (LDG_UNLIKELY(!player)) { return LDG_ERR_FUNC_ARG_NULL; }

    return media_transport(player, "Previous", LDG_SYS_MEDIA_CAN_PREV);
}
