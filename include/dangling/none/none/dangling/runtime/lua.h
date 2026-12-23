#ifndef LDG_RUNTIME_LUA_H
#define LDG_RUNTIME_LUA_H

#include <stdint.h>

#include <dangling/core/macros.h>
#include <dangling/thread/sync.h>

#define LDG_RUNTIME_LUA_ABI_51 501U
#define LDG_RUNTIME_LUA_FUNC_CAP 9U
#define LDG_RUNTIME_LUA_ROW_CAP 16U
#define LDG_RUNTIME_LUA_TEXT_CAP 128U
#define LDG_RUNTIME_LUA_SRC_CAP 65536U
#define LDG_RUNTIME_LUA_TYPE_NULL 0U
#define LDG_RUNTIME_LUA_TYPE_BOOL 1U
#define LDG_RUNTIME_LUA_TYPE_LIGHT_PTR 2U
#define LDG_RUNTIME_LUA_TYPE_NUMBER 3U
#define LDG_RUNTIME_LUA_TYPE_STR 4U
#define LDG_RUNTIME_LUA_TYPE_TABLE 5U
#define LDG_RUNTIME_LUA_TYPE_FUNC 6U
#define LDG_RUNTIME_LUA_TYPE_USERDATA 7U
#define LDG_RUNTIME_LUA_TYPE_THREAD 8U

typedef struct ldg_runtime_lua_val
{
    double number;
    uint64_t addr;
    uint64_t len;
    uint32_t type;
    uint32_t text_len;
    char text[LDG_RUNTIME_LUA_TEXT_CAP];
} ldg_runtime_lua_val_t;

typedef struct ldg_runtime_lua_res
{
    ldg_runtime_lua_val_t row[LDG_RUNTIME_LUA_ROW_CAP];
    uint32_t code;
    uint32_t total;
    uint32_t cunt;
    uint32_t stack_top;
} ldg_runtime_lua_res_t;

typedef struct ldg_runtime_lua_status
{
    uint64_t state;
    uint64_t thread_id;
    uint32_t abi;
    uint32_t bind_cunt;
    uint8_t attached;
    uint8_t pudding[7];
} ldg_runtime_lua_status_t;

typedef uint32_t (*ldg_runtime_lua_emit_cb_t)(void *content, uint32_t idx, const ldg_runtime_lua_val_t *val, const char *text, uint64_t len);

typedef struct ldg_runtime_lua_ops
{
    void *ctx;
    uint32_t (*mod_bind)(void *ctx, const char *name, uint32_t abi);
    uint32_t (*func_bind)(void *ctx, const char *name, uint64_t addr, uint32_t abi);
    uint32_t (*status_get)(void *ctx, ldg_runtime_lua_status_t *out);
    uint32_t (*attach)(void *ctx, uint64_t state, uint64_t thread_id);
    uint32_t (*detach)(void *ctx);
    uint32_t (*eval)(void *ctx, const char *src, uint64_t len, ldg_runtime_lua_res_t *out);
    uint32_t (*stack_get)(void *ctx, uint32_t idx, ldg_runtime_lua_res_t *out);
    uint32_t (*eval_stream)(void *ctx, const char *src, uint64_t len, ldg_runtime_lua_emit_cb_t emit, void *content, ldg_runtime_lua_res_t *out);
    uint32_t (*stack_stream)(void *ctx, uint32_t idx, uint32_t max, ldg_runtime_lua_emit_cb_t emit, void *content, ldg_runtime_lua_res_t *out);
} ldg_runtime_lua_ops_t;

typedef struct ldg_runtime_lua
{
    ldg_mut_t mut;
    uintptr_t func[LDG_RUNTIME_LUA_FUNC_CAP];
    void *state;
    uint64_t thread_id;
    uint32_t abi;
    uint8_t ready;
    uint8_t busy;
    uint8_t pudding[2];
} ldg_runtime_lua_t;

LDG_EXPORT uint32_t ldg_runtime_lua_init(ldg_runtime_lua_t *ctx, ldg_runtime_lua_ops_t *ops);
LDG_EXPORT uint32_t ldg_runtime_lua_shutdown(ldg_runtime_lua_t *ctx);

#endif
