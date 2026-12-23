#ifndef LDG_RUNTIME_JAVA_H
#define LDG_RUNTIME_JAVA_H

#include <stdint.h>

#include <dangling/core/macros.h>
#include <dangling/sys/mod.h>
#include <dangling/sys/proc.h>

#define LDG_RUNTIME_JAVA_NAME_CAP 192U
#define LDG_RUNTIME_JAVA_PARAM_CAP 8U
#define LDG_RUNTIME_JAVA_FLAG_STATIC 0x0008U
#define LDG_RUNTIME_JAVA_KIND_OBJ 0U
#define LDG_RUNTIME_JAVA_KIND_BOOL 1U
#define LDG_RUNTIME_JAVA_KIND_INT8 2U
#define LDG_RUNTIME_JAVA_KIND_UINT16 3U
#define LDG_RUNTIME_JAVA_KIND_INT16 4U
#define LDG_RUNTIME_JAVA_KIND_INT32 5U
#define LDG_RUNTIME_JAVA_KIND_INT64 6U
#define LDG_RUNTIME_JAVA_KIND_FP32 7U
#define LDG_RUNTIME_JAVA_KIND_FP64 8U
#define LDG_RUNTIME_JAVA_KIND_VOID 9U

typedef uint32_t (*ldg_runtime_java_class_cb_t)(void *content, const char *name);
typedef uint32_t (*ldg_runtime_java_member_cb_t)(void *content, uint32_t idx, const char *name, const char *sig, uint32_t flag);

typedef struct ldg_runtime_java_status
{
    uint64_t vm;
    uint32_t bind_res;
    uint32_t jvmti_code;
    char mod_name[LDG_SYS_MOD_NAME_MAX];
    uint8_t ready;
    uint8_t attached;
    uint8_t pudding[6];
} ldg_runtime_java_status_t;

typedef struct ldg_runtime_java_member
{
    void *class;
    void *id;
    uint32_t flag;
    char sig[LDG_RUNTIME_JAVA_NAME_CAP];
    uint8_t pudding[4];
} ldg_runtime_java_member_t;

typedef struct ldg_runtime_java_ops
{
    void *ctx;
    uint32_t (*status_get)(void *ctx, ldg_runtime_java_status_t *out);
    uint32_t (*class_find)(void *ctx, const char *name, void **out);
    uint32_t (*class_name_get)(void *ctx, void *class, char *buff, uint32_t cap);
    uint32_t (*obj_class_get)(void *ctx, void *obj, void **out);
    uint32_t (*class_visit)(void *ctx, ldg_runtime_java_class_cb_t cb, void *content, uint32_t *out);
    uint32_t (*member_visit)(void *ctx, void *class, uint8_t method, ldg_runtime_java_member_cb_t cb, void *content, uint32_t *out);
    uint32_t (*field_find)(void *ctx, void *class, const char *name, ldg_runtime_java_member_t *out);
    uint32_t (*method_find)(void *ctx, void *class, const char *name, uint32_t param_cunt, ldg_runtime_java_member_t *out);
    uint32_t (*field_get)(void *ctx, void *tgt, const ldg_runtime_java_member_t *field, uint64_t *out);
    uint32_t (*field_set)(void *ctx, void *tgt, const ldg_runtime_java_member_t *field, uint64_t word);
    uint32_t (*invoke)(void *ctx, void *tgt, const ldg_runtime_java_member_t *method, const uint64_t *val, uint64_t *out, char *exc, uint32_t exc_cap);
    uint32_t (*obj_find)(void *ctx, void *class, void **elem_out, uint32_t cap, uint32_t *cunt_out, uint64_t *size_out);
    uint32_t (*text_new)(void *ctx, const char *str, void **out);
    uint32_t (*text_get)(void *ctx, void *text, char *buff, uint32_t cap);
    uint32_t (*ref_dealloc)(void *ctx, void *ref);
    uint32_t (*kind_get)(char sig, uint32_t *kind_out, uint32_t *bit_cunt_out, uint8_t *sign_out);
    uint32_t (*param_next)(const char *sig, uint32_t *pos, uint32_t *kind_out, uint32_t *bit_cunt_out, uint8_t *sign_out, uint8_t *text_out);
} ldg_runtime_java_ops_t;

typedef struct ldg_runtime_java
{
    ldg_sys_mod_t mod;
    ldg_sys_proc_t proc;
    void *vm;
    void *jvmti;
    const char *mod_name;
    uint32_t bind_res;
    uint32_t jvmti_code;
    uint8_t ready;
    uint8_t attached;
    uint8_t capability_ready;
    uint8_t proc_ready;
    uint8_t pudding[4];
} ldg_runtime_java_t;

LDG_EXPORT uint32_t ldg_runtime_java_init(ldg_runtime_java_t *java, ldg_runtime_java_ops_t *ops, const char *mod_name);
LDG_EXPORT uint32_t ldg_runtime_java_shutdown(ldg_runtime_java_t *java);

#endif
