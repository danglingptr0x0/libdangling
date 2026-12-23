#ifndef LDG_RUNTIME_IL2CPP_H
#define LDG_RUNTIME_IL2CPP_H

#include <stdint.h>

#include <dangling/core/macros.h>

#define LDG_RUNTIME_IL2CPP_TYPE_BOOL 0x02U
#define LDG_RUNTIME_IL2CPP_TYPE_INT32 0x08U
#define LDG_RUNTIME_IL2CPP_TYPE_FP32 0x0CU
#define LDG_RUNTIME_IL2CPP_TYPE_STR 0x0EU
#define LDG_RUNTIME_IL2CPP_TYPE_STRUCT 0x11U
#define LDG_RUNTIME_IL2CPP_TYPE_CLASS 0x12U
#define LDG_RUNTIME_IL2CPP_FLAG_STATIC 0x10U
#define LDG_RUNTIME_IL2CPP_OBJ_HDR_SIZE 16U

typedef void *(*ldg_runtime_il2cpp_domain_get_cb_t)(void);
typedef void **(*ldg_runtime_il2cpp_domain_assembly_get_cb_t)(void *domain, uint64_t *out);
typedef void *(*ldg_runtime_il2cpp_assembly_img_get_cb_t)(void *assembly);
typedef void *(*ldg_runtime_il2cpp_img_class_find_cb_t)(void *img, const char *namespace, const char *name);
typedef void *(*ldg_runtime_il2cpp_class_field_next_cb_t)(void *class, void **iter);
typedef const char *(*ldg_runtime_il2cpp_class_name_get_cb_t)(void *class);
typedef void *(*ldg_runtime_il2cpp_class_field_find_cb_t)(void *class, const char *name);
typedef void *(*ldg_runtime_il2cpp_class_type_get_cb_t)(void *class);
typedef void *(*ldg_runtime_il2cpp_class_method_find_cb_t)(void *class, const char *name, uint32_t param_cunt);
typedef const char *(*ldg_runtime_il2cpp_field_name_get_cb_t)(void *field);
typedef uint64_t (*ldg_runtime_il2cpp_field_off_get_cb_t)(void *field);
typedef void *(*ldg_runtime_il2cpp_field_type_get_cb_t)(void *field);
typedef uint32_t (*ldg_runtime_il2cpp_field_flag_get_cb_t)(void *field);
typedef void (*ldg_runtime_il2cpp_field_static_val_get_cb_t)(void *field, void *out);
typedef void *(*ldg_runtime_il2cpp_type_class_get_cb_t)(void *type);
typedef uint32_t (*ldg_runtime_il2cpp_type_kind_get_cb_t)(void *type);
typedef void *(*ldg_runtime_il2cpp_type_obj_get_cb_t)(void *type);
typedef void *(*ldg_runtime_il2cpp_method_invoke_cb_t)(void *method, void *obj, void **param, void **exc);
typedef void *(*ldg_runtime_il2cpp_obj_unbox_cb_t)(void *obj);
typedef uint32_t (*ldg_runtime_il2cpp_arr_len_get_cb_t)(void *arr);
typedef uint32_t (*ldg_runtime_il2cpp_arr_hdr_size_get_cb_t)(void);
typedef uint16_t *(*ldg_runtime_il2cpp_str_char_get_cb_t)(void *str);
typedef uint32_t (*ldg_runtime_il2cpp_str_len_get_cb_t)(void *str);
typedef uint32_t (*ldg_runtime_il2cpp_gc_handle_new_cb_t)(void *obj, uint8_t pin);
typedef void *(*ldg_runtime_il2cpp_gc_handle_tgt_get_cb_t)(uint32_t handle);
typedef void (*ldg_runtime_il2cpp_gc_handle_dealloc_cb_t)(uint32_t handle);

typedef struct ldg_runtime_il2cpp
{
    void *lib;
    ldg_runtime_il2cpp_domain_get_cb_t domain_get;
    ldg_runtime_il2cpp_domain_assembly_get_cb_t domain_assembly_get;
    ldg_runtime_il2cpp_assembly_img_get_cb_t assembly_img_get;
    ldg_runtime_il2cpp_img_class_find_cb_t img_class_find;
    ldg_runtime_il2cpp_class_field_next_cb_t class_field_next;
    ldg_runtime_il2cpp_class_name_get_cb_t class_name_get;
    ldg_runtime_il2cpp_class_field_find_cb_t class_field_find;
    ldg_runtime_il2cpp_class_type_get_cb_t class_type_get;
    ldg_runtime_il2cpp_class_method_find_cb_t class_method_find;
    ldg_runtime_il2cpp_field_name_get_cb_t field_name_get;
    ldg_runtime_il2cpp_field_off_get_cb_t field_off_get;
    ldg_runtime_il2cpp_field_type_get_cb_t field_type_get;
    ldg_runtime_il2cpp_field_flag_get_cb_t field_flag_get;
    ldg_runtime_il2cpp_field_static_val_get_cb_t field_static_val_get;
    ldg_runtime_il2cpp_type_class_get_cb_t type_class_get;
    ldg_runtime_il2cpp_type_kind_get_cb_t type_kind_get;
    ldg_runtime_il2cpp_type_obj_get_cb_t type_obj_get;
    ldg_runtime_il2cpp_method_invoke_cb_t method_invoke;
    ldg_runtime_il2cpp_obj_unbox_cb_t obj_unbox;
    ldg_runtime_il2cpp_arr_len_get_cb_t arr_len_get;
    ldg_runtime_il2cpp_arr_hdr_size_get_cb_t arr_hdr_size_get;
    ldg_runtime_il2cpp_str_char_get_cb_t str_char_get;
    ldg_runtime_il2cpp_str_len_get_cb_t str_len_get;
    ldg_runtime_il2cpp_gc_handle_new_cb_t gc_handle_new;
    ldg_runtime_il2cpp_gc_handle_tgt_get_cb_t gc_handle_tgt_get;
    ldg_runtime_il2cpp_gc_handle_dealloc_cb_t gc_handle_dealloc;
    void *domain;
    uint32_t arr_hdr_size;
    uint8_t ready;
    uint8_t failed;
    uint8_t pudding[2];
} ldg_runtime_il2cpp_t;

LDG_EXPORT uint32_t ldg_runtime_il2cpp_init(ldg_runtime_il2cpp_t *il2cpp, const char *lib_name);
LDG_EXPORT uint32_t ldg_runtime_il2cpp_class_find(const void *ctx, const char *namespace, const char *name, void **out);
LDG_EXPORT uint32_t ldg_runtime_il2cpp_method_find(const void *ctx, void *class, const char *name, uint32_t param_cunt, void **out);
LDG_EXPORT uint32_t ldg_runtime_il2cpp_invoke(const void *ctx, void *method, void *obj, void **param, void **out);
LDG_EXPORT uint32_t ldg_runtime_il2cpp_field_class_find(const void *ctx, void *class, void *field_class, uint64_t *out);
LDG_EXPORT uint32_t ldg_runtime_il2cpp_field_kind_find(const void *ctx, void *class, uint32_t kind, uint32_t idx, uint64_t *out);
LDG_EXPORT uint32_t ldg_runtime_il2cpp_str_ascii_get(const void *ctx, void *str, char *buff, uint32_t cap);
LDG_EXPORT uint32_t ldg_runtime_il2cpp_enum_name_get(const void *ctx, void *enum_class, uint32_t val, const char **out);

#endif
