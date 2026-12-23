#include <stdint.h>

#include <dangling/core/arith.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/mem/cpy.h>
#include <dangling/mem/secure.h>
#include <dangling/str/str.h>
#include <dangling/sys/info.h>
#include <dangling/sys/mod.h>
#include <dangling/sys/proc.h>
#include <dangling/thread/ref.h>
#include <dangling/thread/sync.h>
#include <dangling/runtime/lua.h>

#define LDG_RUNTIME_LUA_SRC_NAME "=eval"
#define LDG_RUNTIME_LUA_FUNC_TOP_GET 0
#define LDG_RUNTIME_LUA_FUNC_TOP_SET 1
#define LDG_RUNTIME_LUA_FUNC_TYPE_GET 2
#define LDG_RUNTIME_LUA_FUNC_STR_GET 3
#define LDG_RUNTIME_LUA_FUNC_NUMBER_GET 4
#define LDG_RUNTIME_LUA_FUNC_BOOL_GET 5
#define LDG_RUNTIME_LUA_FUNC_PTR_GET 6
#define LDG_RUNTIME_LUA_FUNC_SRC_RUN 7
#define LDG_RUNTIME_LUA_FUNC_INVOKE 8
#define LDG_RUNTIME_LUA_SYM_TOP_GET "lua_gettop"
#define LDG_RUNTIME_LUA_SYM_TOP_SET "lua_settop"
#define LDG_RUNTIME_LUA_SYM_TYPE_GET "lua_type"
#define LDG_RUNTIME_LUA_SYM_STR_GET "lua_tolstring"
#define LDG_RUNTIME_LUA_SYM_NUMBER_GET "lua_tonumber"
#define LDG_RUNTIME_LUA_SYM_BOOL_GET "lua_toboolean"
#define LDG_RUNTIME_LUA_SYM_PTR_GET "lua_topointer"
#define LDG_RUNTIME_LUA_SYM_SRC_RUN "luaL_loadbuffer"
#define LDG_RUNTIME_LUA_SYM_INVOKE "lua_pcall"
#define LDG_RUNTIME_LUA_INVOKE_PARAM_CUNT 0
#define LDG_RUNTIME_LUA_INVOKE_EXC_FUNC_IDX 0
#define LDG_RUNTIME_LUA_STACK_BASE_IDX 1

typedef int32_t (*lua_top_get_cb_t)(void *state);
typedef void (*lua_top_set_cb_t)(void *state, int32_t idx);
typedef int32_t (*lua_idx_get_cb_t)(void *state, int32_t idx);
typedef const char *(*lua_str_get_cb_t)(void *state, int32_t idx, uint64_t *out);
typedef double (*lua_number_get_cb_t)(void *state, int32_t idx);
typedef const void *(*lua_ptr_get_cb_t)(void *state, int32_t idx);
typedef int32_t (*lua_src_run_cb_t)(void *state, const char *src, uint64_t len, const char *name);
typedef int32_t (*lua_invoke_cb_t)(void *state, int32_t param_cunt, int32_t res_cunt, int32_t func_idx);

static uint32_t lua_func_name_get(uint32_t idx, const char **out)
{
    *out = 0x0;

    switch (idx)
    {
        case LDG_RUNTIME_LUA_FUNC_TOP_GET:
        {
            *out = LDG_RUNTIME_LUA_SYM_TOP_GET;
            break;
        }
        case LDG_RUNTIME_LUA_FUNC_TOP_SET:
        {
            *out = LDG_RUNTIME_LUA_SYM_TOP_SET;
            break;
        }
        case LDG_RUNTIME_LUA_FUNC_TYPE_GET:
        {
            *out = LDG_RUNTIME_LUA_SYM_TYPE_GET;
            break;
        }
        case LDG_RUNTIME_LUA_FUNC_STR_GET:
        {
            *out = LDG_RUNTIME_LUA_SYM_STR_GET;
            break;
        }
        case LDG_RUNTIME_LUA_FUNC_NUMBER_GET:
        {
            *out = LDG_RUNTIME_LUA_SYM_NUMBER_GET;
            break;
        }
        case LDG_RUNTIME_LUA_FUNC_BOOL_GET:
        {
            *out = LDG_RUNTIME_LUA_SYM_BOOL_GET;
            break;
        }
        case LDG_RUNTIME_LUA_FUNC_PTR_GET:
        {
            *out = LDG_RUNTIME_LUA_SYM_PTR_GET;
            break;
        }
        case LDG_RUNTIME_LUA_FUNC_SRC_RUN:
        {
            *out = LDG_RUNTIME_LUA_SYM_SRC_RUN;
            break;
        }
        case LDG_RUNTIME_LUA_FUNC_INVOKE:
        {
            *out = LDG_RUNTIME_LUA_SYM_INVOKE;
            break;
        }
        default: { return LDG_ERR_RANGE;
        }
    }

    return LDG_ERR_AOK;
}

static uint32_t lua_busy_mark(ldg_runtime_lua_t *lua)
{
    uint32_t res = 0;

    if (LDG_UNLIKELY(!lua)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!lua->ready)) { return LDG_ERR_NOT_INIT; }

    res = ldg_mut_trylock(&lua->mut);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(lua->busy))
    {
        res = ldg_mut_unlock(&lua->mut);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        return LDG_ERR_BUSY;
    }

    lua->busy = LDG_TRUTH_TRUE;
    return LDG_ERR_AOK;
}

static uint32_t lua_busy_rst(ldg_runtime_lua_t *lua, uint32_t ret)
{
    uint32_t res = 0;

    lua->busy = LDG_TRUTH_FALSE;
    res = ldg_mut_unlock(&lua->mut);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ret;
}

static uint32_t lua_abi_ck(const ldg_runtime_lua_t *lua)
{
    uint32_t idx = 0;

    if (LDG_UNLIKELY(!lua->abi)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(lua->abi != LDG_RUNTIME_LUA_ABI_51)) { return LDG_ERR_UNSUPPORTED; }

    for (idx = 0; idx < LDG_RUNTIME_LUA_FUNC_CAP; idx++) { if (!lua->func[idx]) { return LDG_ERR_NOT_INIT; } }

    return LDG_ERR_AOK;
}

static uint32_t lua_status_get(void *ctx, ldg_runtime_lua_status_t *out)
{
    ldg_runtime_lua_t *lua = ctx;
    uint32_t idx = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = (ldg_runtime_lua_status_t)LDG_STRUCT_ZERO_INIT;
    res = lua_busy_mark(lua);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    out->state = (uint64_t)(uintptr_t)lua->state;
    out->abi = lua->abi;
    out->thread_id = lua->thread_id;
    if (lua->state) { out->attached = LDG_TRUTH_TRUE; }

    for (idx = 0; idx < LDG_RUNTIME_LUA_FUNC_CAP; idx++) { if (lua->func[idx]) { out->bind_cunt++; } }

    return lua_busy_rst(lua, LDG_ERR_AOK);
}

static uint32_t lua_func_bind(void *ctx, const char *name, uint64_t addr, uint32_t abi)
{
    ldg_runtime_lua_t *lua = ctx;
    const char *sym = 0x0;
    uint32_t idx = 0;
    uint32_t cmp = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!name)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!addr)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(abi != LDG_RUNTIME_LUA_ABI_51)) { return LDG_ERR_UNSUPPORTED; }

    res = lua_busy_mark(lua);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(lua->state)) { return lua_busy_rst(lua, LDG_ERR_BUSY); }

    for (idx = 0; idx < LDG_RUNTIME_LUA_FUNC_CAP; idx++)
    {
        res = lua_func_name_get(idx, &sym);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return lua_busy_rst(lua, res); }

        res = ldg_str_cmp(name, sym, LDG_RUNTIME_LUA_TEXT_CAP, &cmp);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return lua_busy_rst(lua, res); }

        if (cmp != LDG_ARITH_ORD_EQ) { continue; }

        lua->func[idx] = (uintptr_t)addr;
        lua->abi = abi;
        return lua_busy_rst(lua, LDG_ERR_AOK);
    }

    return lua_busy_rst(lua, LDG_ERR_NOT_FOUND);
}

static uint32_t lua_mod_func_get(const ldg_sys_proc_t *proc, const char *name, uintptr_t *out)
{
    ldg_sys_mod_t mod = LDG_STRUCT_ZERO_INIT;
    const char *sym = 0x0;
    uint64_t addr = 0;
    uint32_t idx = 0;
    uint32_t res = 0;

    res = ldg_sys_mod_find(proc, name, &mod);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    for (idx = 0; idx < LDG_RUNTIME_LUA_FUNC_CAP; idx++)
    {
        res = lua_func_name_get(idx, &sym);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        res = ldg_sys_mod_sym_get(proc, &mod, sym, &addr);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        if (LDG_UNLIKELY(!addr)) { return LDG_ERR_NOT_FOUND; }

        out[idx] = (uintptr_t)addr;
    }

    return LDG_ERR_AOK;
}

static uint32_t lua_mod_bind(void *ctx, const char *name, uint32_t abi)
{
    ldg_runtime_lua_t *lua = ctx;
    ldg_sys_proc_t proc = LDG_STRUCT_ZERO_INIT;
    uintptr_t func[LDG_RUNTIME_LUA_FUNC_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t pid = 0;
    uint32_t res = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!name)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(abi != LDG_RUNTIME_LUA_ABI_51)) { return LDG_ERR_UNSUPPORTED; }

    res = lua_busy_mark(lua);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(lua->state)) { return lua_busy_rst(lua, LDG_ERR_BUSY); }

    res = ldg_sys_pid_get(&pid);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return lua_busy_rst(lua, res); }

    if (LDG_UNLIKELY(pid > UINT32_MAX)) { return lua_busy_rst(lua, LDG_ERR_RANGE); }

    res = ldg_sys_proc_open((uint32_t)pid, &proc);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return lua_busy_rst(lua, res); }

    ret = lua_mod_func_get(&proc, name, func);
    res = ldg_sys_proc_close(&proc);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return lua_busy_rst(lua, res); }

    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return lua_busy_rst(lua, ret); }

    res = ldg_mem_cpy(lua->func, func, sizeof(func));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return lua_busy_rst(lua, res); }

    lua->abi = abi;
    return lua_busy_rst(lua, LDG_ERR_AOK);
}

static uint32_t lua_attach(void *ctx, uint64_t state, uint64_t thread_id)
{
    ldg_runtime_lua_t *lua = ctx;
    uint64_t self = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!state || !thread_id)) { return LDG_ERR_FUNC_ARG_INVALID; }

    res = ldg_thread_id_self_get(&self);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(thread_id != self)) { return LDG_ERR_DENIED; }

    res = lua_busy_mark(lua);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(lua->state)) { return lua_busy_rst(lua, LDG_ERR_EXISTS); }

    res = lua_abi_ck(lua);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return lua_busy_rst(lua, res); }

    lua->state = (void *)(uintptr_t)state;
    lua->thread_id = thread_id;
    return lua_busy_rst(lua, LDG_ERR_AOK);
}

static uint32_t lua_detach(void *ctx)
{
    ldg_runtime_lua_t *lua = ctx;
    uint32_t res = 0;

    res = lua_busy_mark(lua);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    lua->state = 0x0;
    lua->thread_id = 0;
    return lua_busy_rst(lua, LDG_ERR_AOK);
}

static uint32_t lua_state_mark(ldg_runtime_lua_t *lua)
{
    uint64_t self = 0;
    uint32_t res = 0;

    res = lua_busy_mark(lua);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(!lua->state)) { return lua_busy_rst(lua, LDG_ERR_NOT_INIT); }

    res = ldg_thread_id_self_get(&self);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return lua_busy_rst(lua, res); }

    if (LDG_UNLIKELY(lua->thread_id != self)) { return lua_busy_rst(lua, LDG_ERR_DENIED); }

    return LDG_ERR_AOK;
}

#define LDG_RUNTIME_LUA_EMIT_FIRST_IDX 0

static uint32_t lua_val_get(ldg_runtime_lua_t *lua, uint32_t idx, ldg_runtime_lua_val_t *out)
{
    const char *str = 0x0;

    out->type = (uint32_t)((lua_idx_get_cb_t)lua->func[LDG_RUNTIME_LUA_FUNC_TYPE_GET])(lua->state, (int32_t)idx);
    if (out->type == LDG_RUNTIME_LUA_TYPE_STR)
    {
        str = ((lua_str_get_cb_t)lua->func[LDG_RUNTIME_LUA_FUNC_STR_GET])(lua->state, (int32_t)idx, &out->len);
        if (LDG_UNLIKELY(!str)) { return LDG_ERR_INVALID; }

        out->text_len = LDG_RUNTIME_LUA_TEXT_CAP;
        if (out->len < LDG_RUNTIME_LUA_TEXT_CAP) { out->text_len = (uint32_t)out->len; }

        if (!out->text_len) { return LDG_ERR_AOK; }

        return ldg_mem_cpy(out->text, str, out->text_len);
    }

    if (out->type == LDG_RUNTIME_LUA_TYPE_NUMBER)
    {
        out->number = ((lua_number_get_cb_t)lua->func[LDG_RUNTIME_LUA_FUNC_NUMBER_GET])(lua->state, (int32_t)idx);
        return LDG_ERR_AOK;
    }

    if (out->type == LDG_RUNTIME_LUA_TYPE_BOOL)
    {
        if (((lua_idx_get_cb_t)lua->func[LDG_RUNTIME_LUA_FUNC_BOOL_GET])(lua->state, (int32_t)idx) != 0) { out->number = (double)LDG_TRUTH_TRUE; }

        return LDG_ERR_AOK;
    }

    if (out->type >= LDG_RUNTIME_LUA_TYPE_TABLE || out->type == LDG_RUNTIME_LUA_TYPE_LIGHT_PTR) { out->addr = (uint64_t)(uintptr_t)((lua_ptr_get_cb_t)lua->func[LDG_RUNTIME_LUA_FUNC_PTR_GET])(lua->state, (int32_t)idx); }

    return LDG_ERR_AOK;
}

static uint32_t lua_row_get(ldg_runtime_lua_t *lua, uint32_t idx, uint32_t total, ldg_runtime_lua_res_t *out)
{
    uint32_t res = 0;

    out->total = total;
    while (out->cunt < total && out->cunt < LDG_RUNTIME_LUA_ROW_CAP)
    {
        res = lua_val_get(lua, idx + out->cunt + LDG_RUNTIME_LUA_STACK_BASE_IDX, &out->row[out->cunt]);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        if (out->row[out->cunt].len > out->row[out->cunt].text_len) { return LDG_ERR_BOUNDS; }

        out->cunt++;
    }

    if (out->cunt != total) { return LDG_ERR_BOUNDS; }

    return LDG_ERR_AOK;
}

static uint32_t lua_row_emit(ldg_runtime_lua_t *lua, uint32_t idx, uint32_t first, uint32_t total, uint32_t max, ldg_runtime_lua_emit_cb_t emit, void *content, ldg_runtime_lua_res_t *out)
{
    ldg_runtime_lua_val_t val = LDG_STRUCT_ZERO_INIT;
    const char *text = 0x0;
    uint32_t slot = 0;
    uint32_t res = 0;

    out->total = total;
    while (out->cunt < total && out->cunt < max)
    {
        slot = idx + out->cunt + LDG_RUNTIME_LUA_STACK_BASE_IDX;
        res = ldg_mem_zero(&val, sizeof(ldg_runtime_lua_val_t));
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        res = lua_val_get(lua, slot, &val);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        text = 0x0;
        if (val.type == LDG_RUNTIME_LUA_TYPE_STR)
        {
            text = ((lua_str_get_cb_t)lua->func[LDG_RUNTIME_LUA_FUNC_STR_GET])(lua->state, (int32_t)slot, &val.len);
            if (LDG_UNLIKELY(!text)) { return LDG_ERR_INVALID; }
        }

        res = emit(content, first + out->cunt, &val, text, val.len);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        out->cunt++;
    }

    return LDG_ERR_AOK;
}

static uint32_t lua_stack_get(void *ctx, uint32_t idx, ldg_runtime_lua_res_t *out)
{
    ldg_runtime_lua_t *lua = ctx;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    res = ldg_mem_zero(out, sizeof(ldg_runtime_lua_res_t));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = lua_state_mark(lua);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    out->stack_top = (uint32_t)((lua_top_get_cb_t)lua->func[LDG_RUNTIME_LUA_FUNC_TOP_GET])(lua->state);
    if (LDG_UNLIKELY(out->stack_top > INT32_MAX || idx > out->stack_top)) { return lua_busy_rst(lua, LDG_ERR_RANGE); }

    res = lua_row_get(lua, idx, out->stack_top - idx, out);
    return lua_busy_rst(lua, res);
}

static uint32_t lua_stack_stream(void *ctx, uint32_t idx, uint32_t max, ldg_runtime_lua_emit_cb_t emit, void *content, ldg_runtime_lua_res_t *out)
{
    ldg_runtime_lua_t *lua = ctx;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!out || !emit)) { return LDG_ERR_FUNC_ARG_NULL; }

    res = ldg_mem_zero(out, sizeof(ldg_runtime_lua_res_t));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = lua_state_mark(lua);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    out->stack_top = (uint32_t)((lua_top_get_cb_t)lua->func[LDG_RUNTIME_LUA_FUNC_TOP_GET])(lua->state);
    if (LDG_UNLIKELY(out->stack_top > INT32_MAX || idx > out->stack_top)) { return lua_busy_rst(lua, LDG_ERR_RANGE); }

    res = lua_row_emit(lua, idx, idx, out->stack_top - idx, max, emit, content, out);
    return lua_busy_rst(lua, res);
}

static uint32_t lua_src_run(ldg_runtime_lua_t *lua, const char *src, uint64_t len, ldg_runtime_lua_emit_cb_t emit, void *content, ldg_runtime_lua_res_t *out)
{
    uint32_t top = 0;
    uint32_t end = 0;
    uint32_t res = 0;

    res = ldg_mem_zero(out, sizeof(ldg_runtime_lua_res_t));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(len > LDG_RUNTIME_LUA_SRC_CAP)) { return LDG_ERR_BOUNDS; }

    res = lua_state_mark(lua);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    top = (uint32_t)((lua_top_get_cb_t)lua->func[LDG_RUNTIME_LUA_FUNC_TOP_GET])(lua->state);
    out->stack_top = top;
    if (LDG_UNLIKELY(top >= INT32_MAX)) { return lua_busy_rst(lua, LDG_ERR_RANGE); }

    out->code = (uint32_t)((lua_src_run_cb_t)lua->func[LDG_RUNTIME_LUA_FUNC_SRC_RUN])(lua->state, src, len, LDG_RUNTIME_LUA_SRC_NAME);
    if (!out->code) { out->code = (uint32_t)((lua_invoke_cb_t)lua->func[LDG_RUNTIME_LUA_FUNC_INVOKE])(lua->state, LDG_RUNTIME_LUA_INVOKE_PARAM_CUNT, (int32_t)UINT32_MAX, LDG_RUNTIME_LUA_INVOKE_EXC_FUNC_IDX); }

    end = (uint32_t)((lua_top_get_cb_t)lua->func[LDG_RUNTIME_LUA_FUNC_TOP_GET])(lua->state);
    if (end < top || end > INT32_MAX) { res = LDG_ERR_MEM_CORRUPTION; }
    else if (emit) { res = lua_row_emit(lua, top, LDG_RUNTIME_LUA_EMIT_FIRST_IDX, end - top, UINT32_MAX, emit, content, out); }
    else { res = lua_row_get(lua, top, end - top, out); }

    ((lua_top_set_cb_t)lua->func[LDG_RUNTIME_LUA_FUNC_TOP_SET])(lua->state, (int32_t)top);
    if (res == LDG_ERR_AOK && out->code) { res = LDG_ERR_INVALID; }

    return lua_busy_rst(lua, res);
}

static uint32_t lua_eval(void *ctx, const char *src, uint64_t len, ldg_runtime_lua_res_t *out)
{
    if (LDG_UNLIKELY(!src || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    return lua_src_run(ctx, src, len, 0x0, 0x0, out);
}

static uint32_t lua_eval_stream(void *ctx, const char *src, uint64_t len, ldg_runtime_lua_emit_cb_t emit, void *content, ldg_runtime_lua_res_t *out)
{
    if (LDG_UNLIKELY(!src || !out || !emit)) { return LDG_ERR_FUNC_ARG_NULL; }

    return lua_src_run(ctx, src, len, emit, content, out);
}

uint32_t ldg_runtime_lua_init(ldg_runtime_lua_t *ctx, ldg_runtime_lua_ops_t *ops)
{
    uint32_t res = 0;

    if (LDG_UNLIKELY(!ctx || !ops)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(ctx->ready)) { return LDG_ERR_EXISTS; }

    res = ldg_mem_zero(ops, sizeof(ldg_runtime_lua_ops_t));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(sizeof(uintptr_t) != sizeof(uint64_t))) { return LDG_ERR_UNSUPPORTED; }

    res = ldg_mut_init(&ctx->mut, LDG_TRUTH_FALSE);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    ctx->ready = LDG_TRUTH_TRUE;
    ops->ctx = ctx;
    ops->mod_bind = lua_mod_bind;
    ops->func_bind = lua_func_bind;
    ops->status_get = lua_status_get;
    ops->attach = lua_attach;
    ops->detach = lua_detach;
    ops->eval = lua_eval;
    ops->stack_get = lua_stack_get;
    ops->eval_stream = lua_eval_stream;
    ops->stack_stream = lua_stack_stream;

    return LDG_ERR_AOK;
}

uint32_t ldg_runtime_lua_shutdown(ldg_runtime_lua_t *ctx)
{
    uint32_t res = 0;

    if (LDG_UNLIKELY(!ctx)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (!ctx->ready) { return LDG_ERR_AOK; }

    res = lua_detach(ctx);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_mut_destroy(&ctx->mut);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ldg_mem_zero(ctx, sizeof(ldg_runtime_lua_t));
}
