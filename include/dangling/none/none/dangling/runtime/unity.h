#ifndef LDG_RUNTIME_UNITY_H
#define LDG_RUNTIME_UNITY_H

#include <stdint.h>

#include <dangling/core/macros.h>
#include <dangling/runtime/il2cpp.h>

#define LDG_RUNTIME_UNITY_POS_LEN 3U

typedef struct ldg_runtime_unity
{
    const ldg_runtime_il2cpp_t *il2cpp;
    void *obj_find_method;
    void *obj_name_method;
    void *comp_transform_method;
    void *transform_pos_method;
    uint64_t cache_ptr_off;
    uint8_t ready;
    uint8_t pudding[7];
} ldg_runtime_unity_t;

LDG_EXPORT uint32_t ldg_runtime_unity_init(ldg_runtime_unity_t *unity, const ldg_runtime_il2cpp_t *il2cpp);
LDG_EXPORT uint32_t ldg_runtime_unity_obj_find(const void *ctx, void *class, void ***elem_out, uint32_t *cunt_out);
LDG_EXPORT uint32_t ldg_runtime_unity_obj_hold(const void *ctx, void *class, uint32_t *handle_out, void ***elem_out, uint32_t *cunt_out);
LDG_EXPORT uint8_t ldg_runtime_unity_obj_alive_is(const void *ctx, void *obj);
LDG_EXPORT uint32_t ldg_runtime_unity_obj_name_get(const void *ctx, void *obj, char *buff, uint32_t cap);
LDG_EXPORT uint32_t ldg_runtime_unity_pos_get(const void *ctx, void *comp, uint32_t *out);

#endif
