#include <errno.h>
#include <string.h>
#include <systemd/sd-bus.h>

#include <dangling/core/err.h>
#include <dangling/mem/secure.h>
#include <dangling/sys/info.h>

#define SECRET_SERVICE "org.freedesktop.secrets"
#define SECRET_PATH "/org/freedesktop/secrets"
#define SECRET_INTERFACE "org.freedesktop.Secret.Service"
#define SECRET_COLLECTION "org.freedesktop.Secret.Collection"
#define SECRET_ITEM "org.freedesktop.Secret.Item"
#define SECRET_ROOT "/"
#define SECRET_PLAIN "plain"
#define SECRET_FIELDS "oayays"
#define SECRET_ATTR_CUNT 2U
#define SECRET_PROP_CUNT 2U
#define SECRET_COLLECTION_PROP_CUNT 1U

typedef struct sys_secret_ctx
{
    sd_bus *bus;
    sd_bus_message *matches;
    sd_bus_message *negotiation;
    sd_bus_message *alias;
    const char *owner;
    const char *item;
    const char *session;
    const char *collection;
    uint8_t locked;
    uint8_t pudding[7];
} sys_secret_ctx_t;

static void secret_close(sys_secret_ctx_t *ctx)
{
    ctx->alias = sd_bus_message_unref(ctx->alias);
    ctx->negotiation = sd_bus_message_unref(ctx->negotiation);
    ctx->matches = sd_bus_message_unref(ctx->matches);
    ctx->bus = sd_bus_close_unref(ctx->bus);
}

static uint32_t secret_bus_res(int32_t status, sd_bus_error *error, uint32_t fallback)
{
    uint32_t res = LDG_ERR_AOK;
    uint32_t code = 0;

    if (status < 0)
    {
        res = fallback;
        code = -(uint32_t)status;
        if (sd_bus_error_has_name(error, "org.freedesktop.Secret.Error.IsLocked") || sd_bus_error_has_name(error, SD_BUS_ERROR_ACCESS_DENIED) || sd_bus_error_has_name(error, SD_BUS_ERROR_INTERACTIVE_AUTHORIZATION_REQUIRED) || code == EACCES || code == EPERM) { res = LDG_ERR_DENIED; }
        else if (sd_bus_error_has_name(error, SD_BUS_ERROR_SERVICE_UNKNOWN) || sd_bus_error_has_name(error, SD_BUS_ERROR_NAME_HAS_NO_OWNER) || sd_bus_error_has_name(error, SD_BUS_ERROR_DISCONNECTED) || sd_bus_error_has_name(error, "org.freedesktop.Secret.Error.NoSession") || code == ENOTCONN || code == ECONNRESET || code == EPIPE) { res = LDG_ERR_IO_OPEN; }
        else if (code == ETIMEDOUT) { res = LDG_ERR_TIMEOUT; }
        else if (code == ENOMEM) { res = LDG_ERR_ALLOC_NULL; }
        else if (code == EMSGSIZE || code == E2BIG) { res = LDG_ERR_OVERFLOW; }
        else if (sd_bus_error_has_name(error, SD_BUS_ERROR_NOT_SUPPORTED)) { res = LDG_ERR_UNSUPPORTED; }
        else if (fallback != LDG_ERR_IO_OPEN && (sd_bus_error_has_name(error, "org.freedesktop.Secret.Error.NoSuchObject") || sd_bus_error_has_name(error, SD_BUS_ERROR_UNKNOWN_OBJECT))) { res = LDG_ERR_NOT_FOUND; }
    }

    sd_bus_error_free(error);
    return res;
}

static uint32_t secret_item_next(sys_secret_ctx_t *ctx)
{
    ctx->item = 0x0;
    if (LDG_UNLIKELY(sd_bus_message_read(ctx->matches, "o", &ctx->item) < 0)) { return LDG_ERR_IO_FMT; }

    return LDG_ERR_AOK;
}

static uint32_t secret_search(sys_secret_ctx_t *ctx, const char *app, const char *key)
{
    sd_bus_error error = SD_BUS_ERROR_NULL;
    const char *locked = 0x0;
    int32_t status = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(sd_bus_open_user(&ctx->bus) < 0)) { return LDG_ERR_IO_OPEN; }

    status = sd_bus_call_method(ctx->bus, SECRET_SERVICE, SECRET_PATH, SECRET_INTERFACE, "SearchItems", &error, &ctx->matches, "a{ss}", SECRET_ATTR_CUNT, "app", app, "key", key);
    res = secret_bus_res(status, &error, LDG_ERR_IO_OPEN);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    ctx->owner = sd_bus_message_get_sender(ctx->matches);
    if (LDG_UNLIKELY(!ctx->owner || ctx->owner[0] != ':' || !sd_bus_message_has_signature(ctx->matches, "aoao"))) { return LDG_ERR_IO_FMT; }

    if (LDG_UNLIKELY(sd_bus_message_skip(ctx->matches, "ao") <= 0 || sd_bus_message_enter_container(ctx->matches, 'a', "o") <= 0)) { return LDG_ERR_IO_FMT; }

    status = sd_bus_message_read(ctx->matches, "o", &locked);
    if (LDG_UNLIKELY(status < 0)) { return LDG_ERR_IO_FMT; }

    ctx->locked = status > 0;
    if (LDG_UNLIKELY(sd_bus_message_rewind(ctx->matches, 1) < 0 || sd_bus_message_enter_container(ctx->matches, 'a', "o") <= 0)) { return LDG_ERR_IO_FMT; }

    return secret_item_next(ctx);
}

static uint32_t secret_collection_access_ck(sys_secret_ctx_t *ctx, const char *path)
{
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int32_t locked = 0;
    int32_t status = 0;
    uint32_t res = 0;

    status = sd_bus_get_property_trivial(ctx->bus, ctx->owner, path, SECRET_COLLECTION, "Locked", &error, 'b', &locked);
    res = secret_bus_res(status, &error, LDG_ERR_IO_OPEN);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (locked) { return LDG_ERR_DENIED; }

    return LDG_ERR_AOK;
}

static uint32_t secret_collections_access_ck(sys_secret_ctx_t *ctx)
{
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *reply = 0x0;
    const char *path = 0x0;
    int32_t status = 0;
    uint32_t res = 0;

    status = sd_bus_get_property(ctx->bus, ctx->owner, SECRET_PATH, SECRET_INTERFACE, "Collections", &error, &reply, "ao");
    res = secret_bus_res(status, &error, LDG_ERR_IO_OPEN);
    if (res == LDG_ERR_AOK && sd_bus_message_enter_container(reply, 'a', "o") <= 0) { res = LDG_ERR_IO_FMT; }

    while (res == LDG_ERR_AOK)
    {
        status = sd_bus_message_read(reply, "o", &path);
        if (status <= 0) { break; }

        res = secret_collection_access_ck(ctx, path);
    }
    if (res == LDG_ERR_AOK && status < 0) { res = LDG_ERR_IO_FMT; }

    sd_bus_message_unref(reply);
    return res;
}

static uint32_t secret_default_get(sys_secret_ctx_t *ctx)
{
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int32_t status = 0;
    uint32_t res = 0;

    status = sd_bus_call_method(ctx->bus, ctx->owner, SECRET_PATH, SECRET_INTERFACE, "ReadAlias", &error, &ctx->alias, "s", "default");
    res = secret_bus_res(status, &error, LDG_ERR_IO_OPEN);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(sd_bus_message_read(ctx->alias, "o", &ctx->collection) <= 0)) { return LDG_ERR_IO_FMT; }

    if (strcmp(ctx->collection, SECRET_ROOT) == 0) { return LDG_ERR_AOK; }

    return secret_collection_access_ck(ctx, ctx->collection);
}

static uint32_t secret_session_open(sys_secret_ctx_t *ctx)
{
    sd_bus_error error = SD_BUS_ERROR_NULL;
    const char *output = 0x0;
    int32_t status = 0;
    uint32_t res = 0;

    status = sd_bus_call_method(ctx->bus, ctx->owner, SECRET_PATH, SECRET_INTERFACE, "OpenSession", &error, &ctx->negotiation, "sv", SECRET_PLAIN, "s", "");
    res = secret_bus_res(status, &error, LDG_ERR_IO_OPEN);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(sd_bus_message_read(ctx->negotiation, "vo", "s", &output, &ctx->session) <= 0 || output[0] || strcmp(ctx->session, SECRET_ROOT) == 0)) { return LDG_ERR_IO_FMT; }

    return LDG_ERR_AOK;
}

static uint32_t secret_delete(sys_secret_ctx_t *ctx)
{
    sd_bus_message *reply = 0x0;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    const char *prompt = 0x0;
    int32_t status = 0;
    uint32_t res = 0;

    status = sd_bus_call_method(ctx->bus, ctx->owner, ctx->item, SECRET_ITEM, "Delete", &error, &reply, "");
    res = secret_bus_res(status, &error, LDG_ERR_IO_WR);
    if (res == LDG_ERR_AOK) { if (sd_bus_message_read(reply, "o", &prompt) <= 0) { res = LDG_ERR_IO_FMT; }
        else if (strcmp(prompt, SECRET_ROOT) != 0) { res = LDG_ERR_DENIED; } }
    else if (res == LDG_ERR_NOT_FOUND) { res = LDG_ERR_AOK; }

    sd_bus_message_unref(reply);
    return res;
}

static uint32_t secret_created_get(sd_bus_message *reply, const char **path)
{
    const char *prompt = 0x0;

    if (LDG_UNLIKELY(!sd_bus_message_has_signature(reply, "oo") || sd_bus_message_read(reply, "oo", path, &prompt) <= 0)) { return LDG_ERR_IO_FMT; }

    if (strcmp(prompt, SECRET_ROOT) != 0) { return LDG_ERR_DENIED; }

    if (LDG_UNLIKELY(strcmp(*path, SECRET_ROOT) == 0)) { return LDG_ERR_IO_FMT; }

    return LDG_ERR_AOK;
}

static uint32_t secret_default_create(sys_secret_ctx_t *ctx)
{
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int32_t status = 0;
    uint32_t res = 0;

    ctx->collection = 0x0;
    ctx->alias = sd_bus_message_unref(ctx->alias);
    status = sd_bus_call_method(ctx->bus, ctx->owner, SECRET_PATH, SECRET_INTERFACE, "CreateCollection", &error, &ctx->alias, "a{sv}s", SECRET_COLLECTION_PROP_CUNT, SECRET_COLLECTION ".Label", "s", "Default", "default");
    res = secret_bus_res(status, &error, LDG_ERR_IO_OPEN);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return secret_created_get(ctx->alias, &ctx->collection);
}

static uint32_t secret_wr(sys_secret_ctx_t *ctx, const char *app, const char *key, const char *secret)
{
    sd_bus_message *req = 0x0;
    sd_bus_message *reply = 0x0;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    const char *item = 0x0;
    int32_t status = 0;
    uint32_t res = 0;

    if (ctx->item) { status = sd_bus_message_new_method_call(ctx->bus, &req, ctx->owner, ctx->item, SECRET_ITEM, "SetSecret"); }
    else { status = sd_bus_message_new_method_call(ctx->bus, &req, ctx->owner, ctx->collection, SECRET_COLLECTION, "CreateItem"); }

    if (status >= 0) { status = sd_bus_message_sensitive(req); }

    if (status >= 0 && !ctx->item) { status = sd_bus_message_append(req, "a{sv}", SECRET_PROP_CUNT, SECRET_ITEM ".Label", "s", key, SECRET_ITEM ".Attributes", "a{ss}", SECRET_ATTR_CUNT, "app", app, "key", key); }

    if (status >= 0) { status = sd_bus_message_open_container(req, 'r', SECRET_FIELDS); }

    if (status >= 0) { status = sd_bus_message_append(req, "oay", ctx->session, 0U); }

    if (status >= 0) { status = sd_bus_message_append_array(req, 'y', secret, strlen(secret)); }

    if (status >= 0) { status = sd_bus_message_append(req, "s", "text/plain"); }

    if (status >= 0) { status = sd_bus_message_close_container(req); }

    if (status >= 0 && !ctx->item) { status = sd_bus_message_append(req, "b", 1); }

    if (status >= 0) { status = sd_bus_call(ctx->bus, req, 0, &error, &reply); }

    res = secret_bus_res(status, &error, LDG_ERR_IO_WR);
    if (res == LDG_ERR_AOK && !ctx->item) { res = secret_created_get(reply, &item); }

    sd_bus_message_unref(reply);
    sd_bus_message_unref(req);
    return res;
}

uint32_t ldg_sys_secret_set(const char *app, const char *key, const char *secret)
{
    sys_secret_ctx_t ctx = LDG_STRUCT_ZERO_INIT;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!app || !key || !secret)) { return LDG_ERR_FUNC_ARG_NULL; }

    res = secret_search(&ctx, app, key);
    if (res == LDG_ERR_AOK && ctx.locked) { res = LDG_ERR_DENIED; }

    if (res == LDG_ERR_AOK && !secret[0]) { res = secret_collections_access_ck(&ctx); }

    if (res == LDG_ERR_AOK && secret[0] && !ctx.item) { res = secret_default_get(&ctx); }

    if (res == LDG_ERR_AOK && secret[0]) { res = secret_session_open(&ctx); }

    if (res == LDG_ERR_AOK && secret[0] && !ctx.item)
    {
        if (strcmp(ctx.collection, SECRET_ROOT) == 0) { res = secret_default_create(&ctx); }

        if (res == LDG_ERR_AOK) { res = secret_wr(&ctx, app, key, secret); }
    }

    while (res == LDG_ERR_AOK && ctx.item)
    {
        if (secret[0]) { res = secret_wr(&ctx, app, key, secret); }
        else { res = secret_delete(&ctx); }

        if (res == LDG_ERR_AOK) { res = secret_item_next(&ctx); }
    }
    secret_close(&ctx);
    return res;
}

static uint32_t secret_cpy(sd_bus_message *reply, const char *session, char *out, uint64_t cap)
{
    const char *path = 0x0;
    const void *data = 0x0;
    uint64_t len = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(sd_bus_message_sensitive(reply) < 0 || !sd_bus_message_has_signature(reply, "(" SECRET_FIELDS ")"))) { return LDG_ERR_IO_FMT; }

    if (LDG_UNLIKELY(sd_bus_message_enter_container(reply, 'r', SECRET_FIELDS) <= 0 || sd_bus_message_read(reply, "o", &path) <= 0 || strcmp(session, path) != 0)) { return LDG_ERR_IO_FMT; }

    if (LDG_UNLIKELY(sd_bus_message_read_array(reply, 'y', &data, &len) <= 0 || len)) { return LDG_ERR_IO_FMT; }

    if (LDG_UNLIKELY(sd_bus_message_read_array(reply, 'y', &data, &len) <= 0 || sd_bus_message_skip(reply, "s") <= 0)) { return LDG_ERR_IO_FMT; }

    if (len && ((const char *)data)[len - 1] == LDG_STR_TERM) { len--; }

    if (LDG_UNLIKELY(len && memchr(data, LDG_STR_TERM, len))) { return LDG_ERR_IO_FMT; }

    if (LDG_UNLIKELY(len >= cap)) { return LDG_ERR_MEM_STR_TRUNC; }

    if (len)
    {
        res = ldg_mem_secure_cpy(out, data, len);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    out[len] = LDG_STR_TERM;
    return LDG_ERR_AOK;
}

uint32_t ldg_sys_secret_get(const char *app, const char *key, char *out, uint64_t out_size)
{
    sys_secret_ctx_t ctx = LDG_STRUCT_ZERO_INIT;
    sd_bus_message *reply = 0x0;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int32_t status = 0;
    uint32_t res = 0;

    if (out && out_size) { out[0] = LDG_STR_TERM; }

    if (LDG_UNLIKELY(!app || !key || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!out_size)) { return LDG_ERR_FUNC_ARG_INVALID; }

    res = secret_search(&ctx, app, key);
    if (res == LDG_ERR_AOK && !ctx.item)
    {
        if (ctx.locked) { res = LDG_ERR_DENIED; }
        else { res = secret_collections_access_ck(&ctx); }

        if (res == LDG_ERR_AOK) { res = LDG_ERR_NOT_FOUND; }
    }

    if (res == LDG_ERR_AOK) { res = secret_session_open(&ctx); }

    if (res == LDG_ERR_AOK)
    {
        status = sd_bus_call_method(ctx.bus, ctx.owner, ctx.item, SECRET_ITEM, "GetSecret", &error, &reply, "o", ctx.session);
        res = secret_bus_res(status, &error, LDG_ERR_IO_RD);
        if (res == LDG_ERR_AOK) { res = secret_cpy(reply, ctx.session, out, out_size); }
    }

    sd_bus_message_unref(reply);
    secret_close(&ctx);
    return res;
}
