#include <stdint.h>

#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/mem/cpy.h>
#include <dangling/runtime/il2cpp.h>
#include <dangling/runtime/unity.h>

#define LDG_RUNTIME_UNITY_NAMESPACE "UnityEngine"
#define LDG_RUNTIME_UNITY_CLASS_OBJ "Object"
#define LDG_RUNTIME_UNITY_CLASS_COMP "Component"
#define LDG_RUNTIME_UNITY_CLASS_TRANSFORM "Transform"
#define LDG_RUNTIME_UNITY_METHOD_OBJ_FIND "FindObjectsOfType"
#define LDG_RUNTIME_UNITY_METHOD_NAME_GET "get_name"
#define LDG_RUNTIME_UNITY_METHOD_TRANSFORM_GET "get_transform"
#define LDG_RUNTIME_UNITY_METHOD_POS_GET "get_position"
#define LDG_RUNTIME_UNITY_FIELD_CACHE_PTR "m_CachedPtr"
#define LDG_RUNTIME_UNITY_NAME_PARAM_CUNT 0
#define LDG_RUNTIME_UNITY_TRANSFORM_PARAM_CUNT 0
#define LDG_RUNTIME_UNITY_POS_PARAM_CUNT 0
#define LDG_RUNTIME_UNITY_OBJ_FIND_PARAM_CUNT 1

static uint32_t unity_obj_arr_get(const ldg_runtime_unity_t *unity, void *class, void **out)
{
    void *param[LDG_RUNTIME_UNITY_OBJ_FIND_PARAM_CUNT] = LDG_ARR_ZERO_INIT;
    const ldg_runtime_il2cpp_t *il2cpp = 0x0;

    *out = 0x0;
    if (LDG_UNLIKELY(!unity || !class)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(unity->ready != LDG_TRUTH_TRUE)) { return LDG_ERR_NOT_INIT; }

    il2cpp = unity->il2cpp;
    param[0] = il2cpp->type_obj_get(il2cpp->class_type_get(class));
    if (!param[0]) { return LDG_ERR_NOT_FOUND; }

    return ldg_runtime_il2cpp_invoke(il2cpp, unity->obj_find_method, 0x0, param, out);
}

uint32_t ldg_runtime_unity_init(ldg_runtime_unity_t *unity, const ldg_runtime_il2cpp_t *il2cpp)
{
    void *obj_class = 0x0;
    void *comp_class = 0x0;
    void *transform_class = 0x0;
    void *field = 0x0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!unity || !il2cpp)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (unity->ready == LDG_TRUTH_TRUE) { return LDG_ERR_AOK; }

    if (LDG_UNLIKELY(il2cpp->ready != LDG_TRUTH_TRUE)) { return LDG_ERR_NOT_INIT; }

    res = ldg_runtime_il2cpp_class_find(il2cpp, LDG_RUNTIME_UNITY_NAMESPACE, LDG_RUNTIME_UNITY_CLASS_OBJ, &obj_class);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    field = il2cpp->class_field_find(obj_class, LDG_RUNTIME_UNITY_FIELD_CACHE_PTR);
    if (LDG_UNLIKELY(!field)) { return LDG_ERR_NOT_FOUND; }

    if (LDG_UNLIKELY((il2cpp->field_flag_get(field) & LDG_RUNTIME_IL2CPP_FLAG_STATIC) != 0)) { return LDG_ERR_INVALID; }

    unity->cache_ptr_off = il2cpp->field_off_get(field);
    if (LDG_UNLIKELY(unity->cache_ptr_off < LDG_RUNTIME_IL2CPP_OBJ_HDR_SIZE || unity->cache_ptr_off == UINT64_MAX)) { return LDG_ERR_BOUNDS; }

    res = ldg_runtime_il2cpp_class_find(il2cpp, LDG_RUNTIME_UNITY_NAMESPACE, LDG_RUNTIME_UNITY_CLASS_COMP, &comp_class);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_runtime_il2cpp_class_find(il2cpp, LDG_RUNTIME_UNITY_NAMESPACE, LDG_RUNTIME_UNITY_CLASS_TRANSFORM, &transform_class);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_runtime_il2cpp_method_find(il2cpp, obj_class, LDG_RUNTIME_UNITY_METHOD_OBJ_FIND, LDG_RUNTIME_UNITY_OBJ_FIND_PARAM_CUNT, &unity->obj_find_method);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_runtime_il2cpp_method_find(il2cpp, obj_class, LDG_RUNTIME_UNITY_METHOD_NAME_GET, LDG_RUNTIME_UNITY_NAME_PARAM_CUNT, &unity->obj_name_method);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_runtime_il2cpp_method_find(il2cpp, comp_class, LDG_RUNTIME_UNITY_METHOD_TRANSFORM_GET, LDG_RUNTIME_UNITY_TRANSFORM_PARAM_CUNT, &unity->comp_transform_method);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_runtime_il2cpp_method_find(il2cpp, transform_class, LDG_RUNTIME_UNITY_METHOD_POS_GET, LDG_RUNTIME_UNITY_POS_PARAM_CUNT, &unity->transform_pos_method);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    unity->il2cpp = il2cpp;
    unity->ready = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

uint32_t ldg_runtime_unity_obj_find(const void *ctx, void *class, void ***elem_out, uint32_t *cunt_out)
{
    const ldg_runtime_unity_t *unity = ctx;
    void *arr = 0x0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!elem_out || !cunt_out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *elem_out = 0x0;
    *cunt_out = 0;
    res = unity_obj_arr_get(unity, class, &arr);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (!arr) { return LDG_ERR_AOK; }

    *cunt_out = unity->il2cpp->arr_len_get(arr);
    *elem_out = (void **)((uintptr_t)arr + (uintptr_t)unity->il2cpp->arr_hdr_size);

    return LDG_ERR_AOK;
}

uint32_t ldg_runtime_unity_obj_hold(const void *ctx, void *class, uint32_t *handle_out, void ***elem_out, uint32_t *cunt_out)
{
    const ldg_runtime_unity_t *unity = ctx;
    void *arr = 0x0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!handle_out || !elem_out || !cunt_out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *handle_out = 0;
    *elem_out = 0x0;
    *cunt_out = 0;
    res = unity_obj_arr_get(unity, class, &arr);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (!arr) { return LDG_ERR_AOK; }

    *handle_out = unity->il2cpp->gc_handle_new(arr, LDG_TRUTH_TRUE);
    if (LDG_UNLIKELY(*handle_out == 0)) { return LDG_ERR_ALLOC_NULL; }

    *cunt_out = unity->il2cpp->arr_len_get(arr);
    *elem_out = (void **)((uintptr_t)arr + (uintptr_t)unity->il2cpp->arr_hdr_size);

    return LDG_ERR_AOK;
}

uint8_t ldg_runtime_unity_obj_alive_is(const void *ctx, void *obj)
{
    const ldg_runtime_unity_t *unity = ctx;
    uintptr_t addr = 0;
    uintptr_t tgt = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!unity || !obj)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!unity->ready)) { return LDG_ERR_NOT_INIT; }

    addr = (uintptr_t)obj;
    if (LDG_UNLIKELY(unity->cache_ptr_off > UINTPTR_MAX - addr)) { return LDG_ERR_BOUNDS; }

    addr += unity->cache_ptr_off;
    if (LDG_UNLIKELY(sizeof(tgt) > UINTPTR_MAX - addr)) { return LDG_ERR_BOUNDS; }

    res = ldg_mem_cpy(&tgt, (const void *)addr, sizeof(tgt));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return (uint8_t)res; }

    if (tgt != 0) { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}

uint32_t ldg_runtime_unity_obj_name_get(const void *ctx, void *obj, char *buff, uint32_t cap)
{
    const ldg_runtime_unity_t *unity = ctx;
    void *str = 0x0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!buff)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(cap == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    *buff = LDG_STR_TERM;

    if (LDG_UNLIKELY(!unity || !obj)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!unity->ready)) { return LDG_ERR_NOT_INIT; }

    res = ldg_runtime_il2cpp_invoke(unity->il2cpp, unity->obj_name_method, obj, 0x0, &str);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ldg_runtime_il2cpp_str_ascii_get(unity->il2cpp, str, buff, cap);
}

uint32_t ldg_runtime_unity_pos_get(const void *ctx, void *comp, uint32_t *out)
{
    const ldg_runtime_unity_t *unity = ctx;
    void *transform = 0x0;
    void *obj = 0x0;
    void *src = 0x0;
    uint32_t idx = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    for (idx = 0; idx < LDG_RUNTIME_UNITY_POS_LEN; idx++) { out[idx] = 0; }

    if (LDG_UNLIKELY(!unity || !comp)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!unity->ready)) { return LDG_ERR_NOT_INIT; }

    res = ldg_runtime_il2cpp_invoke(unity->il2cpp, unity->comp_transform_method, comp, 0x0, &transform);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (!transform) { return LDG_ERR_NOT_FOUND; }

    res = ldg_runtime_il2cpp_invoke(unity->il2cpp, unity->transform_pos_method, transform, 0x0, &obj);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (!obj) { return LDG_ERR_NOT_FOUND; }

    src = unity->il2cpp->obj_unbox(obj);
    if (!src) { return LDG_ERR_NOT_FOUND; }

    return ldg_mem_cpy(out, src, sizeof(uint32_t) * LDG_RUNTIME_UNITY_POS_LEN);
}
