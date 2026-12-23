#include <stdint.h>

#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/mem/cpy.h>
#include <dangling/str/str.h>
#include <dangling/sys/lib.h>
#include <dangling/runtime/il2cpp.h>

#define LDG_RUNTIME_IL2CPP_SYM_DOMAIN_GET "il2cpp_domain_get"
#define LDG_RUNTIME_IL2CPP_SYM_DOMAIN_ASSEMBLY_GET "il2cpp_domain_get_assemblies"
#define LDG_RUNTIME_IL2CPP_SYM_ASSEMBLY_IMG_GET "il2cpp_assembly_get_image"
#define LDG_RUNTIME_IL2CPP_SYM_IMG_CLASS_FIND "il2cpp_class_from_name"
#define LDG_RUNTIME_IL2CPP_SYM_CLASS_FIELD_NEXT "il2cpp_class_get_fields"
#define LDG_RUNTIME_IL2CPP_SYM_CLASS_NAME_GET "il2cpp_class_get_name"
#define LDG_RUNTIME_IL2CPP_SYM_CLASS_FIELD_FIND "il2cpp_class_get_field_from_name"
#define LDG_RUNTIME_IL2CPP_SYM_CLASS_TYPE_GET "il2cpp_class_get_type"
#define LDG_RUNTIME_IL2CPP_SYM_CLASS_METHOD_FIND "il2cpp_class_get_method_from_name"
#define LDG_RUNTIME_IL2CPP_SYM_FIELD_NAME_GET "il2cpp_field_get_name"
#define LDG_RUNTIME_IL2CPP_SYM_FIELD_OFF_GET "il2cpp_field_get_offset"
#define LDG_RUNTIME_IL2CPP_SYM_FIELD_TYPE_GET "il2cpp_field_get_type"
#define LDG_RUNTIME_IL2CPP_SYM_FIELD_FLAG_GET "il2cpp_field_get_flags"
#define LDG_RUNTIME_IL2CPP_SYM_FIELD_STATIC_VAL_GET "il2cpp_field_static_get_value"
#define LDG_RUNTIME_IL2CPP_SYM_TYPE_CLASS_GET "il2cpp_class_from_type"
#define LDG_RUNTIME_IL2CPP_SYM_TYPE_KIND_GET "il2cpp_type_get_type"
#define LDG_RUNTIME_IL2CPP_SYM_TYPE_OBJ_GET "il2cpp_type_get_object"
#define LDG_RUNTIME_IL2CPP_SYM_METHOD_INVOKE "il2cpp_runtime_invoke"
#define LDG_RUNTIME_IL2CPP_SYM_OBJ_UNBOX "il2cpp_object_unbox"
#define LDG_RUNTIME_IL2CPP_SYM_ARR_LEN_GET "il2cpp_array_length"
#define LDG_RUNTIME_IL2CPP_SYM_ARR_HDR_SIZE_GET "il2cpp_array_object_header_size"
#define LDG_RUNTIME_IL2CPP_SYM_STR_CHAR_GET "il2cpp_string_chars"
#define LDG_RUNTIME_IL2CPP_SYM_STR_LEN_GET "il2cpp_string_length"
#define LDG_RUNTIME_IL2CPP_SYM_GC_HANDLE_NEW "il2cpp_gchandle_new"
#define LDG_RUNTIME_IL2CPP_SYM_GC_HANDLE_TGT_GET "il2cpp_gchandle_get_target"
#define LDG_RUNTIME_IL2CPP_SYM_GC_HANDLE_DEALLOC "il2cpp_gchandle_free"
#define LDG_RUNTIME_IL2CPP_ENUM_FIELD "value__"

static uint32_t il2cpp_sym_bind(void *lib, const char *name, void *out)
{
    ldg_sys_lib_func_t func = 0x0;
    uint32_t res = 0;

    res = ldg_sys_lib_sym_get(lib, name, &func);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ldg_mem_cpy(out, &func, sizeof(func));
}

static uint32_t il2cpp_lib_bind(ldg_runtime_il2cpp_t *il2cpp)
{
    void *lib = il2cpp->lib;
    uint32_t res = 0;

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_DOMAIN_GET, &il2cpp->domain_get);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_DOMAIN_ASSEMBLY_GET, &il2cpp->domain_assembly_get);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_ASSEMBLY_IMG_GET, &il2cpp->assembly_img_get);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_IMG_CLASS_FIND, &il2cpp->img_class_find);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_CLASS_FIELD_NEXT, &il2cpp->class_field_next);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_CLASS_NAME_GET, &il2cpp->class_name_get);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_CLASS_FIELD_FIND, &il2cpp->class_field_find);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_CLASS_TYPE_GET, &il2cpp->class_type_get);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_CLASS_METHOD_FIND, &il2cpp->class_method_find);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_FIELD_NAME_GET, &il2cpp->field_name_get);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_FIELD_OFF_GET, &il2cpp->field_off_get);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_FIELD_TYPE_GET, &il2cpp->field_type_get);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_FIELD_FLAG_GET, &il2cpp->field_flag_get);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_FIELD_STATIC_VAL_GET, &il2cpp->field_static_val_get);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_TYPE_CLASS_GET, &il2cpp->type_class_get);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_TYPE_KIND_GET, &il2cpp->type_kind_get);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_TYPE_OBJ_GET, &il2cpp->type_obj_get);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_METHOD_INVOKE, &il2cpp->method_invoke);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_OBJ_UNBOX, &il2cpp->obj_unbox);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_ARR_LEN_GET, &il2cpp->arr_len_get);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_ARR_HDR_SIZE_GET, &il2cpp->arr_hdr_size_get);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_STR_CHAR_GET, &il2cpp->str_char_get);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_STR_LEN_GET, &il2cpp->str_len_get);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_GC_HANDLE_NEW, &il2cpp->gc_handle_new);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_GC_HANDLE_TGT_GET, &il2cpp->gc_handle_tgt_get);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return il2cpp_sym_bind(lib, LDG_RUNTIME_IL2CPP_SYM_GC_HANDLE_DEALLOC, &il2cpp->gc_handle_dealloc);
}

static uint8_t il2cpp_field_static_is(const ldg_runtime_il2cpp_t *il2cpp, void *field)
{
    if ((il2cpp->field_flag_get(field) & LDG_RUNTIME_IL2CPP_FLAG_STATIC) != 0) { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}

uint32_t ldg_runtime_il2cpp_init(ldg_runtime_il2cpp_t *il2cpp, const char *lib_name)
{
    uint32_t res = 0;

    if (LDG_UNLIKELY(!il2cpp || !lib_name)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (il2cpp->ready == LDG_TRUTH_TRUE) { return LDG_ERR_AOK; }

    if (il2cpp->failed == LDG_TRUTH_TRUE) { return LDG_ERR_UNSUPPORTED; }

    if (!il2cpp->lib)
    {
        res = ldg_sys_lib_open(lib_name, &il2cpp->lib);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK))
        {
            il2cpp->failed = LDG_TRUTH_TRUE;
            return res;
        }

        res = il2cpp_lib_bind(il2cpp);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK))
        {
            il2cpp->failed = LDG_TRUTH_TRUE;
            return res;
        }
    }

    il2cpp->domain = il2cpp->domain_get();
    if (!il2cpp->domain) { return LDG_ERR_NOT_INIT; }

    il2cpp->arr_hdr_size = il2cpp->arr_hdr_size_get();
    il2cpp->ready = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

uint32_t ldg_runtime_il2cpp_class_find(const void *ctx, const char *namespace, const char *name, void **out)
{
    const ldg_runtime_il2cpp_t *il2cpp = ctx;
    void **assembly = 0x0;
    void *img = 0x0;
    void *class = 0x0;
    uint64_t cunt = 0;
    uint64_t idx = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;

    if (LDG_UNLIKELY(!il2cpp || !namespace || !name)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!il2cpp->domain)) { return LDG_ERR_NOT_INIT; }

    assembly = il2cpp->domain_assembly_get(il2cpp->domain, &cunt);
    if (!assembly) { return LDG_ERR_NOT_FOUND; }

    for (idx = 0; idx < cunt; idx++)
    {
        img = il2cpp->assembly_img_get(assembly[idx]);
        if (!img) { continue; }

        class = il2cpp->img_class_find(img, namespace, name);
        if (class)
        {
            *out = class;
            return LDG_ERR_AOK;
        }
    }

    return LDG_ERR_NOT_FOUND;
}

uint32_t ldg_runtime_il2cpp_method_find(const void *ctx, void *class, const char *name, uint32_t param_cunt, void **out)
{
    const ldg_runtime_il2cpp_t *il2cpp = ctx;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;

    if (LDG_UNLIKELY(!il2cpp || !class || !name)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!il2cpp->class_method_find)) { return LDG_ERR_NOT_INIT; }

    *out = il2cpp->class_method_find(class, name, param_cunt);
    if (!*out) { return LDG_ERR_NOT_FOUND; }

    return LDG_ERR_AOK;
}

uint32_t ldg_runtime_il2cpp_invoke(const void *ctx, void *method, void *obj, void **param, void **out)
{
    const ldg_runtime_il2cpp_t *il2cpp = ctx;
    void *exc = 0x0;
    void *ret = 0x0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;

    if (LDG_UNLIKELY(!il2cpp || !method)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!il2cpp->ready)) { return LDG_ERR_NOT_INIT; }

    ret = il2cpp->method_invoke(method, obj, param, &exc);
    if (exc) { return LDG_ERR_INVALID; }

    *out = ret;

    return LDG_ERR_AOK;
}

uint32_t ldg_runtime_il2cpp_field_class_find(const void *ctx, void *class, void *field_class, uint64_t *out)
{
    const ldg_runtime_il2cpp_t *il2cpp = ctx;
    void *iter = 0x0;
    void *field = 0x0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = UINT64_MAX;

    if (LDG_UNLIKELY(!il2cpp || !class || !field_class)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!il2cpp->ready)) { return LDG_ERR_NOT_INIT; }

    for (field = il2cpp->class_field_next(class, &iter); field; field = il2cpp->class_field_next(class, &iter))
    {
        if (il2cpp_field_static_is(il2cpp, field) == LDG_TRUTH_TRUE) { continue; }

        if (il2cpp->type_class_get(il2cpp->field_type_get(field)) != field_class) { continue; }

        *out = il2cpp->field_off_get(field);
        return LDG_ERR_AOK;
    }

    return LDG_ERR_NOT_FOUND;
}

uint32_t ldg_runtime_il2cpp_field_kind_find(const void *ctx, void *class, uint32_t kind, uint32_t idx, uint64_t *out)
{
    const ldg_runtime_il2cpp_t *il2cpp = ctx;
    void *iter = 0x0;
    void *field = 0x0;
    uint32_t cunt = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = UINT64_MAX;

    if (LDG_UNLIKELY(!il2cpp || !class)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!il2cpp->ready)) { return LDG_ERR_NOT_INIT; }

    for (field = il2cpp->class_field_next(class, &iter); field; field = il2cpp->class_field_next(class, &iter))
    {
        if (il2cpp_field_static_is(il2cpp, field) == LDG_TRUTH_TRUE) { continue; }

        if (il2cpp->type_kind_get(il2cpp->field_type_get(field)) != kind) { continue; }

        if (cunt != idx)
        {
            cunt++;
            continue;
        }

        *out = il2cpp->field_off_get(field);
        return LDG_ERR_AOK;
    }

    return LDG_ERR_NOT_FOUND;
}

uint32_t ldg_runtime_il2cpp_str_ascii_get(const void *ctx, void *str, char *buff, uint32_t cap)
{
    const ldg_runtime_il2cpp_t *il2cpp = ctx;
    const uint16_t *src = 0x0;
    uint32_t len = 0;
    uint32_t idx = 0;

    if (LDG_UNLIKELY(!buff)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(cap == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    *buff = LDG_STR_TERM;

    if (LDG_UNLIKELY(!il2cpp)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (!str) { return LDG_ERR_NOT_FOUND; }

    if (LDG_UNLIKELY(!il2cpp->ready)) { return LDG_ERR_NOT_INIT; }

    src = il2cpp->str_char_get(str);
    len = il2cpp->str_len_get(str);
    if (!src) { return LDG_ERR_NOT_FOUND; }

    for (idx = 0; idx < len && idx + LDG_STR_TERM_SIZE < cap; idx++) { if (src[idx] > LDG_ASCII_MAX) { buff[idx] = LDG_ASCII_NONPRINTABLE_CHAR; }
        else { buff[idx] = (char)src[idx]; } }

    buff[idx] = LDG_STR_TERM;

    if (idx < len) { return LDG_ERR_STR_TRUNC; }

    return LDG_ERR_AOK;
}

uint32_t ldg_runtime_il2cpp_enum_name_get(const void *ctx, void *enum_class, uint32_t val, const char **out)
{
    const ldg_runtime_il2cpp_t *il2cpp = ctx;
    void *iter = 0x0;
    void *field = 0x0;
    void *type = 0x0;
    uint32_t curr = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;

    if (LDG_UNLIKELY(!il2cpp || !enum_class)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!il2cpp->ready)) { return LDG_ERR_NOT_INIT; }

    field = il2cpp->class_field_find(enum_class, LDG_RUNTIME_IL2CPP_ENUM_FIELD);
    if (LDG_UNLIKELY(!field)) { return LDG_ERR_UNSUPPORTED; }

    type = il2cpp->field_type_get(field);
    if (LDG_UNLIKELY(!type || il2cpp->type_kind_get(type) != LDG_RUNTIME_IL2CPP_TYPE_INT32)) { return LDG_ERR_UNSUPPORTED; }

    for (field = il2cpp->class_field_next(enum_class, &iter); field; field = il2cpp->class_field_next(enum_class, &iter))
    {
        if (il2cpp_field_static_is(il2cpp, field) != LDG_TRUTH_TRUE) { continue; }

        type = il2cpp->field_type_get(field);
        if (!type || il2cpp->type_class_get(type) != enum_class) { continue; }

        curr = UINT32_MAX;
        il2cpp->field_static_val_get(field, &curr);
        if (curr != val) { continue; }

        *out = il2cpp->field_name_get(field);
        return LDG_ERR_AOK;
    }

    return LDG_ERR_NOT_FOUND;
}
