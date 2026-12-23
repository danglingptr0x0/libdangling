#include <stdint.h>

#include <dangling/core/arith.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/cpp/cpp.h>
#include <dangling/mem/cpy.h>
#include <dangling/str/str.h>
#include <dangling/sys/info.h>
#include <dangling/sys/mod.h>
#include <dangling/sys/proc.h>
#include <dangling/runtime/java.h>

#define LDG_RUNTIME_JAVA_ARG_CAP 5
#define LDG_RUNTIME_JAVA_SYM_VM_LIST "JNI_GetCreatedJavaVMs"
#define LDG_RUNTIME_JAVA_VM_CAP 1
#define LDG_RUNTIME_JAVA_JNI_REV 0x00010006U
#define LDG_RUNTIME_JAVA_JVMTI_REV 0x30010200U
#define LDG_RUNTIME_JAVA_CODE_DETACHED 0xFFFFFFFEU
#define LDG_RUNTIME_JAVA_VM_SLOT_ENV_GET 6
#define LDG_RUNTIME_JAVA_VM_SLOT_THREAD_ATTACH 7
#define LDG_RUNTIME_JAVA_JNI_SLOT_SUPER_GET 10
#define LDG_RUNTIME_JAVA_JNI_SLOT_EXC_GET 15
#define LDG_RUNTIME_JAVA_JNI_SLOT_EXC_RST 17
#define LDG_RUNTIME_JAVA_JNI_SLOT_GLOBAL_REF_NEW 21
#define LDG_RUNTIME_JAVA_JNI_SLOT_GLOBAL_REF_DEALLOC 22
#define LDG_RUNTIME_JAVA_JNI_SLOT_LOCAL_REF_DEALLOC 23
#define LDG_RUNTIME_JAVA_JNI_SLOT_OBJ_CLASS_GET 31
#define LDG_RUNTIME_JAVA_JNI_SLOT_METHOD_ID_GET 33
#define LDG_RUNTIME_JAVA_JNI_SLOT_INVOKE 36
#define LDG_RUNTIME_JAVA_JNI_SLOT_FIELD_GET 95
#define LDG_RUNTIME_JAVA_JNI_SLOT_FIELD_SET 104
#define LDG_RUNTIME_JAVA_JNI_SLOT_STATIC_INVOKE 116
#define LDG_RUNTIME_JAVA_JNI_SLOT_STATIC_FIELD_GET 145
#define LDG_RUNTIME_JAVA_JNI_SLOT_STATIC_FIELD_SET 154
#define LDG_RUNTIME_JAVA_JNI_SLOT_TEXT_NEW 167
#define LDG_RUNTIME_JAVA_JNI_SLOT_TEXT_GET 169
#define LDG_RUNTIME_JAVA_JNI_SLOT_TEXT_DEALLOC 170
#define LDG_RUNTIME_JAVA_JNI_SLOT_EXC_CK 228
#define LDG_RUNTIME_JAVA_JVMTI_SLOT_DEALLOC 46
#define LDG_RUNTIME_JAVA_JVMTI_SLOT_CLASS_SIG_GET 47
#define LDG_RUNTIME_JAVA_JVMTI_SLOT_CLASS_METHOD_LIST 51
#define LDG_RUNTIME_JAVA_JVMTI_SLOT_CLASS_FIELD_LIST 52
#define LDG_RUNTIME_JAVA_JVMTI_SLOT_FIELD_NAME_GET 59
#define LDG_RUNTIME_JAVA_JVMTI_SLOT_FIELD_FLAG_GET 61
#define LDG_RUNTIME_JAVA_JVMTI_SLOT_METHOD_NAME_GET 63
#define LDG_RUNTIME_JAVA_JVMTI_SLOT_METHOD_FLAG_GET 65
#define LDG_RUNTIME_JAVA_JVMTI_SLOT_CLASS_LIST 77
#define LDG_RUNTIME_JAVA_JVMTI_SLOT_TAG_SET 106
#define LDG_RUNTIME_JAVA_JVMTI_SLOT_TAG_OBJ_LIST 113
#define LDG_RUNTIME_JAVA_JVMTI_SLOT_HEAP_VISIT 115
#define LDG_RUNTIME_JAVA_JVMTI_SLOT_CAPABILITY_ADD 141
#define LDG_RUNTIME_JAVA_INVOKE_SLOT_STEP 3
#define LDG_RUNTIME_JAVA_INT8_BIT_CUNT 8
#define LDG_RUNTIME_JAVA_INT16_BIT_CUNT 16
#define LDG_RUNTIME_JAVA_INT32_BIT_CUNT 32
#define LDG_RUNTIME_JAVA_INT64_BIT_CUNT 64
#define LDG_RUNTIME_JAVA_TAG 0x4C5352504CULL
#define LDG_RUNTIME_JAVA_TAG_NONE 0
#define LDG_RUNTIME_JAVA_TAG_CUNT 1
#define LDG_RUNTIME_JAVA_CAPABILITY_SIZE 16
#define LDG_RUNTIME_JAVA_CAPABILITY_TAG_OBJ 0x01U
#define LDG_RUNTIME_JAVA_VISIT_CB_CUNT 16
#define LDG_RUNTIME_JAVA_VISIT_FLAG_NONE 0
#define LDG_RUNTIME_JAVA_VISIT_STOP 0x8000U
#define LDG_RUNTIME_JAVA_MATCH_CUNT_MAX 1
#define LDG_RUNTIME_JAVA_SIG_PARAM_POS 1
#define LDG_RUNTIME_JAVA_SIG_CLASS 'L'
#define LDG_RUNTIME_JAVA_SIG_ARR '['
#define LDG_RUNTIME_JAVA_SIG_END ';'
#define LDG_RUNTIME_JAVA_SIG_SEP '/'
#define LDG_RUNTIME_JAVA_SIG_PARAM_OPEN '('
#define LDG_RUNTIME_JAVA_SIG_PARAM_CLOSE ')'
#define LDG_RUNTIME_JAVA_SIG_VOID 'V'
#define LDG_RUNTIME_JAVA_SIG_BOOL 'Z'
#define LDG_RUNTIME_JAVA_SIG_INT8 'B'
#define LDG_RUNTIME_JAVA_SIG_UINT16 'C'
#define LDG_RUNTIME_JAVA_SIG_INT16 'S'
#define LDG_RUNTIME_JAVA_SIG_INT32 'I'
#define LDG_RUNTIME_JAVA_SIG_INT64 'J'
#define LDG_RUNTIME_JAVA_SIG_FP32 'F'
#define LDG_RUNTIME_JAVA_SIG_FP64 'D'
#define LDG_RUNTIME_JAVA_NAME_SEP '.'
#define LDG_RUNTIME_JAVA_TEXT_SIG "Ljava/lang/String;"
#define LDG_RUNTIME_JAVA_TEXT_METHOD "toString"
#define LDG_RUNTIME_JAVA_TEXT_METHOD_SIG "()Ljava/lang/String;"
#define LDG_RUNTIME_JAVA_MOD_NAME_NONE "-"

typedef uint32_t (*java_vm_list_cb_t)(void **vm, uint32_t cap, uint32_t *out);

typedef uint32_t (*java_heap_visit_cb_t)(uint64_t class_tag, uint64_t size, uint64_t *tag, uint32_t len, void *content);

typedef struct java_heap_visit
{
    uint64_t size;
    uint64_t class_tag;
    uint32_t cunt;
    uint32_t max;
    uint32_t len;
    uint8_t pudding[4];
} java_heap_visit_t;

static uint8_t java_text_eq_is(const char *lhs, const char *rhs)
{
    uint32_t cmp = 0;

    if (ldg_str_cmp(lhs, rhs, LDG_RUNTIME_JAVA_NAME_CAP, &cmp) != LDG_ERR_AOK) { return LDG_TRUTH_FALSE; }

    if (cmp == LDG_ARITH_ORD_EQ) { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}

static uint8_t java_first_match_is(const char *text, const char *first)
{
    uint32_t idx = 0;

    while (first[idx] != LDG_STR_TERM && text[idx] == first[idx]) { idx++; }

    if (first[idx] == LDG_STR_TERM) { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}

static uint32_t java_text_cpy(char *buff, uint32_t cap, const char *src)
{
    uint32_t idx = 0;

    if (LDG_UNLIKELY(!buff)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!cap)) { return LDG_ERR_FUNC_ARG_INVALID; }

    while (src && src[idx] != LDG_STR_TERM && idx + LDG_STR_TERM_SIZE < cap)
    {
        buff[idx] = src[idx];
        idx++;
    }

    buff[idx] = LDG_STR_TERM;
    return LDG_ERR_AOK;
}

static uint32_t java_word_invoke(void *obj, uint32_t slot, const uint64_t *word, const uint64_t *end, uint64_t *out)
{
    ldg_cpp_argument_t arg[LDG_RUNTIME_JAVA_ARG_CAP] = LDG_ARR_ZERO_INIT;
    uint32_t cunt = (uint32_t)(end - word);
    uint32_t idx = 0;

    *out = 0;
    if (LDG_UNLIKELY(cunt > LDG_RUNTIME_JAVA_ARG_CAP)) { return LDG_ERR_FUNC_ARG_INVALID; }

    for (idx = 0; idx < cunt; idx++)
    {
        arg[idx].kind = LDG_CPP_ARGUMENT_KIND_INT;
        arg[idx].val = word[idx];
    }

    return ldg_cpp_uint64_call(obj, slot, arg, cunt, out);
}

static uint32_t java_jvmti_invoke(ldg_runtime_java_t *java, uint32_t slot, const uint64_t *word, const uint64_t *end)
{
    uint64_t code = 0;
    uint32_t res = 0;

    res = java_word_invoke(java->jvmti, slot, word, end, &code);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if ((uint32_t)code == 0) { return LDG_ERR_AOK; }

    java->jvmti_code = (uint32_t)code;
    return LDG_ERR_INVALID;
}

static uint32_t java_vm_bind(ldg_runtime_java_t *java)
{
    uint64_t word[LDG_RUNTIME_JAVA_ARG_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t *end = word;
    java_vm_list_cb_t list = 0x0;
    void *vm = 0x0;
    void *jvmti = 0x0;
    uint64_t pid = 0;
    uint64_t addr = 0;
    uint64_t code = 0;
    uint32_t cunt = 0;
    uint32_t res = 0;

    if (java->ready) { return LDG_ERR_AOK; }

    if (!java->proc_ready)
    {
        res = ldg_sys_pid_get(&pid);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        if (LDG_UNLIKELY(pid > UINT32_MAX)) { return LDG_ERR_RANGE; }

        res = ldg_sys_proc_open((uint32_t)pid, &java->proc);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        java->proc_ready = LDG_TRUTH_TRUE;
    }

    res = ldg_sys_mod_find(&java->proc, java->mod_name, &java->mod);
    if (res != LDG_ERR_AOK) { return res; }

    res = ldg_sys_mod_sym_get(&java->proc, &java->mod, LDG_RUNTIME_JAVA_SYM_VM_LIST, &addr);
    if (res != LDG_ERR_AOK) { return res; }

    if (!addr) { return LDG_ERR_NOT_FOUND; }

    res = ldg_mem_cpy(&list, &addr, sizeof(list));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (list(&vm, LDG_RUNTIME_JAVA_VM_CAP, &cunt) != 0 || !cunt || !vm) { return LDG_ERR_NOT_INIT; }

    *end++ = (uint64_t)(uintptr_t)&jvmti;
    *end++ = LDG_RUNTIME_JAVA_JVMTI_REV;
    res = java_word_invoke(vm, LDG_RUNTIME_JAVA_VM_SLOT_ENV_GET, word, end, &code);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if ((uint32_t)code != 0 || !jvmti) { return LDG_ERR_UNSUPPORTED; }

    java->vm = vm;
    java->jvmti = jvmti;
    java->ready = LDG_TRUTH_TRUE;
    return LDG_ERR_AOK;
}

static uint32_t java_env_get(ldg_runtime_java_t *java, void **out)
{
    uint64_t word[LDG_RUNTIME_JAVA_ARG_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t *end = word;
    uint64_t code = 0;
    uint32_t res = 0;

    *out = 0x0;
    java->bind_res = java_vm_bind(java);
    if (java->bind_res != LDG_ERR_AOK) { return java->bind_res; }

    *end++ = (uint64_t)(uintptr_t)out;
    *end++ = LDG_RUNTIME_JAVA_JNI_REV;
    res = java_word_invoke(java->vm, LDG_RUNTIME_JAVA_VM_SLOT_ENV_GET, word, end, &code);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if ((uint32_t)code == LDG_RUNTIME_JAVA_CODE_DETACHED)
    {
        word[1] = 0;
        res = java_word_invoke(java->vm, LDG_RUNTIME_JAVA_VM_SLOT_THREAD_ATTACH, word, end, &code);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        if ((uint32_t)code == 0) { java->attached = LDG_TRUTH_TRUE; }
    }

    if ((uint32_t)code != 0 || !*out) { return LDG_ERR_DENIED; }

    return LDG_ERR_AOK;
}

static uint32_t java_ref_invoke(void *env, uint32_t slot, const void *obj, void **out)
{
    uint64_t word[LDG_RUNTIME_JAVA_ARG_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t *end = word;
    uint64_t raw = 0;
    uint32_t res = 0;

    *out = 0x0;
    *end++ = (uint64_t)(uintptr_t)obj;
    res = java_word_invoke(env, slot, word, end, &raw);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    *out = (void *)(uintptr_t)raw;
    return LDG_ERR_AOK;
}

static uint32_t java_ref_dealloc(void *env, uint32_t slot, const void *ref)
{
    uint64_t word[LDG_RUNTIME_JAVA_ARG_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t *end = word;
    uint64_t raw = 0;

    *end++ = (uint64_t)(uintptr_t)ref;
    return java_word_invoke(env, slot, word, end, &raw);
}

static uint32_t java_global_ref_get(void *env, void *local, void **out)
{
    uint32_t res = 0;

    *out = 0x0;
    if (!local) { return LDG_ERR_AOK; }

    res = java_ref_invoke(env, LDG_RUNTIME_JAVA_JNI_SLOT_GLOBAL_REF_NEW, local, out);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = java_ref_dealloc(env, LDG_RUNTIME_JAVA_JNI_SLOT_LOCAL_REF_DEALLOC, local);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(!*out)) { return LDG_ERR_ALLOC_NULL; }

    return LDG_ERR_AOK;
}

static uint32_t java_jvmti_dealloc(ldg_runtime_java_t *java, const void *mem)
{
    uint64_t word[LDG_RUNTIME_JAVA_ARG_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t *end = word;

    *end++ = (uint64_t)(uintptr_t)mem;
    return java_jvmti_invoke(java, LDG_RUNTIME_JAVA_JVMTI_SLOT_DEALLOC, word, end);
}

static uint32_t java_sig_name_get(const char *sig, char *buff, uint32_t cap)
{
    const char *next = 0x0;
    uint32_t pos = 0;
    uint32_t len = 0;
    uint8_t class = LDG_TRUTH_FALSE;

    if (sig[0] == LDG_RUNTIME_JAVA_SIG_CLASS)
    {
        class = LDG_TRUTH_TRUE;
        pos++;
    }

    while (sig[pos] != LDG_STR_TERM && len + LDG_STR_TERM_SIZE < cap)
    {
        next = &sig[pos];
        next++;
        if (class && sig[pos] == LDG_RUNTIME_JAVA_SIG_END && *next == LDG_STR_TERM) { break; }

        buff[len] = sig[pos];
        if (sig[pos] == LDG_RUNTIME_JAVA_SIG_SEP) { buff[len] = LDG_RUNTIME_JAVA_NAME_SEP; }

        len++;
        pos++;
    }

    buff[len] = LDG_STR_TERM;
    return LDG_ERR_AOK;
}

static uint32_t java_class_name_get(ldg_runtime_java_t *java, void *class, char *buff, uint32_t cap)
{
    uint64_t word[LDG_RUNTIME_JAVA_ARG_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t *end = word;
    char *sig = 0x0;
    uint64_t code = 0;
    uint32_t res = 0;
    uint32_t ret = 0;

    *buff = LDG_STR_TERM;
    *end++ = (uint64_t)(uintptr_t)class;
    *end++ = (uint64_t)(uintptr_t)&sig;
    end++;
    res = java_word_invoke(java->jvmti, LDG_RUNTIME_JAVA_JVMTI_SLOT_CLASS_SIG_GET, word, end, &code);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if ((uint32_t)code != 0 || !sig) { return LDG_ERR_NOT_FOUND; }

    ret = java_sig_name_get(sig, buff, cap);
    res = java_jvmti_dealloc(java, sig);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ret;
}

static uint32_t java_class_list_get(ldg_runtime_java_t *java, void ***list_out, uint32_t *cunt_out)
{
    uint64_t word[LDG_RUNTIME_JAVA_ARG_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t *end = word;

    *list_out = 0x0;
    *cunt_out = 0;
    *end++ = (uint64_t)(uintptr_t)cunt_out;
    *end++ = (uint64_t)(uintptr_t)list_out;
    return java_jvmti_invoke(java, LDG_RUNTIME_JAVA_JVMTI_SLOT_CLASS_LIST, word, end);
}

static uint32_t java_class_list_dealloc(ldg_runtime_java_t *java, void *env, void **list, uint32_t cunt)
{
    uint32_t idx = 0;
    uint32_t res = 0;

    if (!list) { return LDG_ERR_AOK; }

    for (idx = 0; idx < cunt; idx++)
    {
        if (!list[idx]) { continue; }

        res = java_ref_dealloc(env, LDG_RUNTIME_JAVA_JNI_SLOT_LOCAL_REF_DEALLOC, list[idx]);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    return java_jvmti_dealloc(java, list);
}

static uint32_t java_kind_get(char sig, uint32_t *kind_out, uint32_t *bit_cunt_out, uint8_t *sign_out)
{
    if (LDG_UNLIKELY(!kind_out || !bit_cunt_out || !sign_out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *kind_out = LDG_RUNTIME_JAVA_KIND_OBJ;
    *bit_cunt_out = LDG_RUNTIME_JAVA_INT64_BIT_CUNT;
    *sign_out = LDG_TRUTH_TRUE;

    switch (sig)
    {
        case LDG_RUNTIME_JAVA_SIG_CLASS: { break;
        }
        case LDG_RUNTIME_JAVA_SIG_ARR: { break;
        }
        case LDG_RUNTIME_JAVA_SIG_BOOL:
        {
            *kind_out = LDG_RUNTIME_JAVA_KIND_BOOL;
            *bit_cunt_out = LDG_RUNTIME_JAVA_INT8_BIT_CUNT;
            *sign_out = LDG_TRUTH_FALSE;
            break;
        }
        case LDG_RUNTIME_JAVA_SIG_INT8:
        {
            *kind_out = LDG_RUNTIME_JAVA_KIND_INT8;
            *bit_cunt_out = LDG_RUNTIME_JAVA_INT8_BIT_CUNT;
            break;
        }
        case LDG_RUNTIME_JAVA_SIG_UINT16:
        {
            *kind_out = LDG_RUNTIME_JAVA_KIND_UINT16;
            *bit_cunt_out = LDG_RUNTIME_JAVA_INT16_BIT_CUNT;
            *sign_out = LDG_TRUTH_FALSE;
            break;
        }
        case LDG_RUNTIME_JAVA_SIG_INT16:
        {
            *kind_out = LDG_RUNTIME_JAVA_KIND_INT16;
            *bit_cunt_out = LDG_RUNTIME_JAVA_INT16_BIT_CUNT;
            break;
        }
        case LDG_RUNTIME_JAVA_SIG_INT32:
        {
            *kind_out = LDG_RUNTIME_JAVA_KIND_INT32;
            *bit_cunt_out = LDG_RUNTIME_JAVA_INT32_BIT_CUNT;
            break;
        }
        case LDG_RUNTIME_JAVA_SIG_INT64:
        {
            *kind_out = LDG_RUNTIME_JAVA_KIND_INT64;
            break;
        }
        case LDG_RUNTIME_JAVA_SIG_FP32:
        {
            *kind_out = LDG_RUNTIME_JAVA_KIND_FP32;
            *bit_cunt_out = LDG_RUNTIME_JAVA_INT32_BIT_CUNT;
            break;
        }
        case LDG_RUNTIME_JAVA_SIG_FP64:
        {
            *kind_out = LDG_RUNTIME_JAVA_KIND_FP64;
            break;
        }
        case LDG_RUNTIME_JAVA_SIG_VOID:
        {
            *kind_out = LDG_RUNTIME_JAVA_KIND_VOID;
            break;
        }
        default: { return LDG_ERR_UNSUPPORTED;
        }
    }

    return LDG_ERR_AOK;
}

static uint32_t java_param_next(const char *sig, uint32_t *pos, uint32_t *kind_out, uint32_t *bit_cunt_out, uint8_t *sign_out, uint8_t *text_out)
{
    uint32_t idx = 0;

    if (LDG_UNLIKELY(!sig || !pos || !kind_out || !bit_cunt_out || !sign_out || !text_out)) { return LDG_ERR_FUNC_ARG_NULL; }

    idx = *pos;
    *text_out = LDG_TRUTH_FALSE;
    if (sig[idx] == LDG_RUNTIME_JAVA_SIG_PARAM_CLOSE || sig[idx] == LDG_STR_TERM) { return LDG_ERR_EOF; }

    if (sig[idx] != LDG_RUNTIME_JAVA_SIG_CLASS && sig[idx] != LDG_RUNTIME_JAVA_SIG_ARR)
    {
        (*pos)++;
        return java_kind_get(sig[idx], kind_out, bit_cunt_out, sign_out);
    }

    *kind_out = LDG_RUNTIME_JAVA_KIND_OBJ;
    *bit_cunt_out = LDG_RUNTIME_JAVA_INT64_BIT_CUNT;
    *sign_out = LDG_TRUTH_FALSE;
    if (java_first_match_is(sig + idx, LDG_RUNTIME_JAVA_TEXT_SIG) == LDG_TRUTH_TRUE) { *text_out = LDG_TRUTH_TRUE; }

    while (sig[idx] == LDG_RUNTIME_JAVA_SIG_ARR) { idx++; }

    if (sig[idx] == LDG_RUNTIME_JAVA_SIG_CLASS) { while (sig[idx] != LDG_STR_TERM && sig[idx] != LDG_RUNTIME_JAVA_SIG_END) { idx++; } }

    if (sig[idx] == LDG_STR_TERM) { return LDG_ERR_STR_INVALID; }

    idx++;
    *pos = idx;
    return LDG_ERR_AOK;
}

static uint32_t java_param_cunt_get(const char *sig, uint32_t *out)
{
    uint32_t pos = LDG_RUNTIME_JAVA_SIG_PARAM_POS;
    uint32_t kind = 0;
    uint32_t bit_cunt = 0;
    uint32_t cunt = 0;
    uint32_t res = 0;
    uint8_t sign = LDG_TRUTH_FALSE;
    uint8_t text = LDG_TRUTH_FALSE;

    *out = UINT32_MAX;
    if (sig[0] != LDG_RUNTIME_JAVA_SIG_PARAM_OPEN) { return LDG_ERR_STR_INVALID; }

    res = java_param_next(sig, &pos, &kind, &bit_cunt, &sign, &text);
    while (res == LDG_ERR_AOK)
    {
        cunt++;
        res = java_param_next(sig, &pos, &kind, &bit_cunt, &sign, &text);
    }

    if (res != LDG_ERR_EOF) { return res; }

    *out = cunt;
    return LDG_ERR_AOK;
}

static uint32_t java_ops_status_get(void *ctx, ldg_runtime_java_status_t *out)
{
    ldg_runtime_java_t *java = ctx;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!java || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    res = ldg_mem_zero(out, sizeof(ldg_runtime_java_status_t));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    java->bind_res = java_vm_bind(java);
    out->vm = (uint64_t)(uintptr_t)java->vm;
    out->bind_res = java->bind_res;
    out->jvmti_code = java->jvmti_code;
    out->ready = java->ready;
    out->attached = java->attached;
    if (java->ready) { return java_text_cpy(out->mod_name, LDG_SYS_MOD_NAME_MAX, java->mod.name); }

    return java_text_cpy(out->mod_name, LDG_SYS_MOD_NAME_MAX, LDG_RUNTIME_JAVA_MOD_NAME_NONE);
}

static uint32_t java_ops_class_visit(void *ctx, ldg_runtime_java_class_cb_t cb, void *content, uint32_t *out)
{
    ldg_runtime_java_t *java = ctx;
    char name[LDG_RUNTIME_JAVA_NAME_CAP] = LDG_ARR_ZERO_INIT;
    void **list = 0x0;
    void *env = 0x0;
    uint32_t cunt = 0;
    uint32_t idx = 0;
    uint32_t res = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!java || !cb || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;
    res = java_env_get(java, &env);
    if (res != LDG_ERR_AOK) { return res; }

    res = java_class_list_get(java, &list, &cunt);
    if (res != LDG_ERR_AOK) { return res; }

    for (idx = 0; ret == LDG_ERR_AOK && idx < cunt; idx++)
    {
        if (java_class_name_get(java, list[idx], name, LDG_RUNTIME_JAVA_NAME_CAP) != LDG_ERR_AOK) { continue; }

        ret = cb(content, name);
    }

    *out = cunt;
    res = java_class_list_dealloc(java, env, list, cunt);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ret;
}

static uint32_t java_ops_class_find(void *ctx, const char *name, void **out)
{
    ldg_runtime_java_t *java = ctx;
    char curr[LDG_RUNTIME_JAVA_NAME_CAP] = LDG_ARR_ZERO_INIT;
    void **list = 0x0;
    void *env = 0x0;
    uint32_t cunt = 0;
    uint32_t idx = 0;
    uint32_t res = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!java || !name || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;
    res = java_env_get(java, &env);
    if (res != LDG_ERR_AOK) { return res; }

    res = java_class_list_get(java, &list, &cunt);
    if (res != LDG_ERR_AOK) { return res; }

    for (idx = 0; ret == LDG_ERR_AOK && idx < cunt && !*out; idx++)
    {
        if (java_class_name_get(java, list[idx], curr, LDG_RUNTIME_JAVA_NAME_CAP) != LDG_ERR_AOK) { continue; }

        if (java_text_eq_is(curr, name) == LDG_TRUTH_TRUE) { ret = java_ref_invoke(env, LDG_RUNTIME_JAVA_JNI_SLOT_GLOBAL_REF_NEW, list[idx], out); }
    }

    res = java_class_list_dealloc(java, env, list, cunt);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (ret != LDG_ERR_AOK) { return ret; }

    if (!*out) { return LDG_ERR_NOT_FOUND; }

    return LDG_ERR_AOK;
}

static uint32_t java_ops_class_name_get(void *ctx, void *class, char *buff, uint32_t cap)
{
    ldg_runtime_java_t *java = ctx;
    void *env = 0x0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!java || !class || !buff)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!cap)) { return LDG_ERR_FUNC_ARG_INVALID; }

    res = java_env_get(java, &env);
    if (res != LDG_ERR_AOK) { return res; }

    return java_class_name_get(java, class, buff, cap);
}

static uint32_t java_ops_obj_class_get(void *ctx, void *obj, void **out)
{
    ldg_runtime_java_t *java = ctx;
    void *env = 0x0;
    void *local = 0x0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!java || !obj || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;
    res = java_env_get(java, &env);
    if (res != LDG_ERR_AOK) { return res; }

    res = java_ref_invoke(env, LDG_RUNTIME_JAVA_JNI_SLOT_OBJ_CLASS_GET, obj, &local);
    if (res != LDG_ERR_AOK) { return res; }

    res = java_global_ref_get(env, local, out);
    if (res != LDG_ERR_AOK) { return res; }

    if (!*out) { return LDG_ERR_INVALID; }

    return LDG_ERR_AOK;
}

static uint32_t java_member_list_get(ldg_runtime_java_t *java, void *class, uint8_t method, void ***list_out, uint32_t *cunt_out)
{
    uint64_t word[LDG_RUNTIME_JAVA_ARG_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t *end = word;
    uint32_t slot = LDG_RUNTIME_JAVA_JVMTI_SLOT_CLASS_FIELD_LIST;

    *list_out = 0x0;
    *cunt_out = 0;
    if (method) { slot = LDG_RUNTIME_JAVA_JVMTI_SLOT_CLASS_METHOD_LIST; }

    *end++ = (uint64_t)(uintptr_t)class;
    *end++ = (uint64_t)(uintptr_t)cunt_out;
    *end++ = (uint64_t)(uintptr_t)list_out;
    return java_jvmti_invoke(java, slot, word, end);
}

static uint32_t java_member_name_get(ldg_runtime_java_t *java, void *class, void *id, uint8_t method, char **name_out, char **sig_out)
{
    uint64_t word[LDG_RUNTIME_JAVA_ARG_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t *end = word;
    uint32_t slot = LDG_RUNTIME_JAVA_JVMTI_SLOT_METHOD_NAME_GET;

    *name_out = 0x0;
    *sig_out = 0x0;
    if (!method)
    {
        slot = LDG_RUNTIME_JAVA_JVMTI_SLOT_FIELD_NAME_GET;
        *end++ = (uint64_t)(uintptr_t)class;
    }

    *end++ = (uint64_t)(uintptr_t)id;
    *end++ = (uint64_t)(uintptr_t)name_out;
    *end++ = (uint64_t)(uintptr_t)sig_out;
    end++;
    return java_jvmti_invoke(java, slot, word, end);
}

static uint32_t java_member_flag_get(ldg_runtime_java_t *java, void *class, void *id, uint8_t method, uint32_t *out)
{
    uint64_t word[LDG_RUNTIME_JAVA_ARG_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t *end = word;
    uint32_t slot = LDG_RUNTIME_JAVA_JVMTI_SLOT_METHOD_FLAG_GET;

    *out = 0;
    if (!method)
    {
        slot = LDG_RUNTIME_JAVA_JVMTI_SLOT_FIELD_FLAG_GET;
        *end++ = (uint64_t)(uintptr_t)class;
    }

    *end++ = (uint64_t)(uintptr_t)id;
    *end++ = (uint64_t)(uintptr_t)out;
    return java_jvmti_invoke(java, slot, word, end);
}

static uint32_t java_member_name_dealloc(ldg_runtime_java_t *java, const char *name, const char *sig)
{
    uint32_t res = 0;

    if (name)
    {
        res = java_jvmti_dealloc(java, name);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    if (sig)
    {
        res = java_jvmti_dealloc(java, sig);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    return LDG_ERR_AOK;
}

static uint32_t java_member_emit(ldg_runtime_java_t *java, void *class, void *id, uint8_t method, uint32_t idx, ldg_runtime_java_member_cb_t cb, void *content)
{
    char *name = 0x0;
    char *sig = 0x0;
    uint32_t flag = 0;
    uint32_t res = 0;
    uint32_t ret = 0;

    ret = java_member_name_get(java, class, id, method, &name, &sig);
    if (ret == LDG_ERR_AOK) { ret = java_member_flag_get(java, class, id, method, &flag); }

    if (ret == LDG_ERR_AOK && name && sig) { ret = cb(content, idx, name, sig, flag); }

    res = java_member_name_dealloc(java, name, sig);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ret;
}

static uint32_t java_ops_member_visit(void *ctx, void *class, uint8_t method, ldg_runtime_java_member_cb_t cb, void *content, uint32_t *out)
{
    ldg_runtime_java_t *java = ctx;
    void **list = 0x0;
    void *env = 0x0;
    uint32_t cunt = 0;
    uint32_t idx = 0;
    uint32_t res = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!java || !class || !cb || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;
    res = java_env_get(java, &env);
    if (res != LDG_ERR_AOK) { return res; }

    res = java_member_list_get(java, class, method, &list, &cunt);
    if (res != LDG_ERR_AOK) { return res; }

    for (idx = 0; ret == LDG_ERR_AOK && idx < cunt; idx++) { ret = java_member_emit(java, class, list[idx], method, idx, cb, content); }

    *out = cunt;
    if (list)
    {
        res = java_jvmti_dealloc(java, list);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    return ret;
}

static uint32_t java_member_ck(const char *name, const char *curr, const char *sig, uint32_t param_cunt, uint8_t method, uint8_t *found_out, uint8_t *match_out)
{
    uint64_t len = 0;
    uint32_t cunt = 0;
    uint32_t res = 0;

    *found_out = LDG_TRUTH_FALSE;
    *match_out = LDG_TRUTH_FALSE;
    if (java_first_match_is(name, curr) != LDG_TRUTH_TRUE) { return LDG_ERR_AOK; }

    res = ldg_str_len_get(curr, LDG_RUNTIME_JAVA_NAME_CAP, &len);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (method && java_text_eq_is(name + len, sig) == LDG_TRUTH_TRUE)
    {
        *found_out = LDG_TRUTH_TRUE;
        return LDG_ERR_AOK;
    }

    if (name[len] != LDG_STR_TERM) { return LDG_ERR_AOK; }

    if (!method)
    {
        *found_out = LDG_TRUTH_TRUE;
        return LDG_ERR_AOK;
    }

    if (java_param_cunt_get(sig, &cunt) == LDG_ERR_AOK && cunt == param_cunt) { *match_out = LDG_TRUTH_TRUE; }

    return LDG_ERR_AOK;
}

static uint32_t java_member_match(ldg_runtime_java_t *java, void *class, void *id, const char *name, uint32_t param_cunt, uint8_t method, uint32_t *cunt_out, uint8_t *found_out, ldg_runtime_java_member_t *member_out)
{
    char *curr = 0x0;
    char *sig = 0x0;
    uint32_t res = 0;
    uint32_t ret = 0;
    uint8_t match = LDG_TRUTH_FALSE;

    if (java_member_name_get(java, class, id, method, &curr, &sig) != LDG_ERR_AOK) { return LDG_ERR_AOK; }

    if (curr && sig) { ret = java_member_ck(name, curr, sig, param_cunt, method, found_out, &match); }

    if (ret == LDG_ERR_AOK && match) { (*cunt_out)++; }

    if (ret == LDG_ERR_AOK && (*found_out || (match && *cunt_out == LDG_RUNTIME_JAVA_MATCH_CUNT_MAX)))
    {
        ret = java_text_cpy(member_out->sig, LDG_RUNTIME_JAVA_NAME_CAP, sig);
        if (ret == LDG_ERR_AOK) { ret = java_member_flag_get(java, class, id, method, &member_out->flag); }

        if (ret == LDG_ERR_AOK) { member_out->id = id; }
    }

    res = java_member_name_dealloc(java, curr, sig);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ret;
}

static uint32_t java_member_scan(ldg_runtime_java_t *java, void *class, const char *name, uint32_t param_cunt, uint8_t method, ldg_runtime_java_member_t *out)
{
    void **list = 0x0;
    uint32_t cunt = 0;
    uint32_t match_cunt = 0;
    uint32_t idx = 0;
    uint32_t res = 0;
    uint32_t ret = 0;
    uint8_t found = LDG_TRUTH_FALSE;

    out->id = 0x0;
    out->flag = 0;
    res = java_member_list_get(java, class, method, &list, &cunt);
    if (res != LDG_ERR_AOK) { return res; }

    for (idx = 0; ret == LDG_ERR_AOK && idx < cunt && !found; idx++) { ret = java_member_match(java, class, list[idx], name, param_cunt, method, &match_cunt, &found, out); }

    if (list)
    {
        res = java_jvmti_dealloc(java, list);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    if (ret != LDG_ERR_AOK) { return ret; }

    if (!found && match_cunt > LDG_RUNTIME_JAVA_MATCH_CUNT_MAX) { return LDG_ERR_BUSY; }

    if (!out->id) { return LDG_ERR_NOT_FOUND; }

    return LDG_ERR_AOK;
}

static uint32_t java_member_find(ldg_runtime_java_t *java, void *class, const char *name, uint32_t param_cunt, uint8_t method, ldg_runtime_java_member_t *out)
{
    void *env = 0x0;
    void *curr = class;
    void *next = 0x0;
    uint32_t res = 0;
    uint32_t ret = LDG_ERR_NOT_FOUND;

    res = ldg_mem_zero(out, sizeof(ldg_runtime_java_member_t));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = java_env_get(java, &env);
    if (res != LDG_ERR_AOK) { return res; }

    while (curr)
    {
        ret = java_member_scan(java, curr, name, param_cunt, method, out);
        if (ret != LDG_ERR_NOT_FOUND) { break; }

        res = java_ref_invoke(env, LDG_RUNTIME_JAVA_JNI_SLOT_SUPER_GET, curr, &next);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        if (curr != class)
        {
            res = java_ref_dealloc(env, LDG_RUNTIME_JAVA_JNI_SLOT_LOCAL_REF_DEALLOC, curr);
            if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
        }

        curr = next;
    }

    if (!curr) { return ret; }

    if (ret == LDG_ERR_AOK)
    {
        res = java_ref_invoke(env, LDG_RUNTIME_JAVA_JNI_SLOT_GLOBAL_REF_NEW, curr, &out->class);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        if (!out->class) { ret = LDG_ERR_ALLOC_NULL; }
    }

    if (curr != class)
    {
        res = java_ref_dealloc(env, LDG_RUNTIME_JAVA_JNI_SLOT_LOCAL_REF_DEALLOC, curr);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    return ret;
}

static uint32_t java_ops_field_find(void *ctx, void *class, const char *name, ldg_runtime_java_member_t *out)
{
    if (LDG_UNLIKELY(!ctx || !class || !name || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    return java_member_find(ctx, class, name, UINT32_MAX, LDG_TRUTH_FALSE, out);
}

static uint32_t java_ops_method_find(void *ctx, void *class, const char *name, uint32_t param_cunt, ldg_runtime_java_member_t *out)
{
    if (LDG_UNLIKELY(!ctx || !class || !name || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    return java_member_find(ctx, class, name, param_cunt, LDG_TRUTH_TRUE, out);
}

#define LDG_RUNTIME_JAVA_FIELD_ARG_CUNT 2
#define LDG_RUNTIME_JAVA_INVOKE_ARG_CUNT 3
#define LDG_RUNTIME_JAVA_VAL_ARG_IDX 2

static uint32_t java_member_tgt_get(const ldg_runtime_java_member_t *member, void *tgt, void **tgt_out, uint8_t *static_out)
{
    *static_out = LDG_TRUTH_FALSE;
    *tgt_out = tgt;
    if (member->flag & LDG_RUNTIME_JAVA_FLAG_STATIC)
    {
        *static_out = LDG_TRUTH_TRUE;
        *tgt_out = member->class;
    }

    if (LDG_UNLIKELY(!*tgt_out || !member->id)) { return LDG_ERR_FUNC_ARG_NULL; }

    return LDG_ERR_AOK;
}

static uint32_t java_member_invoke(void *env, uint32_t slot, uint32_t kind, void *tgt, void *id, const uint64_t *val, uint32_t cunt, uint64_t *out)
{
    ldg_cpp_argument_t arg[LDG_RUNTIME_JAVA_ARG_CAP] = LDG_ARR_ZERO_INIT;
    ldg_cpp_argument_t fp = LDG_STRUCT_ZERO_INIT;
    uint32_t res = 0;

    *out = 0;
    arg[0].kind = LDG_CPP_ARGUMENT_KIND_PTR;
    arg[0].ptr = tgt;
    arg[1].kind = LDG_CPP_ARGUMENT_KIND_PTR;
    arg[1].ptr = id;
    arg[LDG_RUNTIME_JAVA_VAL_ARG_IDX].kind = LDG_CPP_ARGUMENT_KIND_PTR;
    arg[LDG_RUNTIME_JAVA_VAL_ARG_IDX].ptr = val;

    if (kind == LDG_RUNTIME_JAVA_KIND_FP32)
    {
        res = ldg_cpp_fp32_call(env, slot, arg, cunt, &fp.fp32);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        return ldg_mem_cpy(out, &fp.fp32, sizeof(uint32_t));
    }

    if (kind == LDG_RUNTIME_JAVA_KIND_FP64)
    {
        res = ldg_cpp_fp64_call(env, slot, arg, cunt, &fp.fp64);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        return ldg_mem_cpy(out, &fp.fp64, sizeof(uint64_t));
    }

    return ldg_cpp_uint64_call(env, slot, arg, cunt, out);
}

static uint32_t java_field_val_set(void *env, uint32_t slot, uint32_t kind, void *tgt, void *id, uint64_t word)
{
    ldg_cpp_argument_t arg[LDG_RUNTIME_JAVA_ARG_CAP] = LDG_ARR_ZERO_INIT;
    ldg_cpp_argument_t *val = &arg[LDG_RUNTIME_JAVA_VAL_ARG_IDX];
    uint32_t res = 0;

    arg[0].kind = LDG_CPP_ARGUMENT_KIND_PTR;
    arg[0].ptr = tgt;
    arg[1].kind = LDG_CPP_ARGUMENT_KIND_PTR;
    arg[1].ptr = id;
    val->kind = LDG_CPP_ARGUMENT_KIND_INT;
    val->val = word;

    if (kind == LDG_RUNTIME_JAVA_KIND_FP32)
    {
        val->kind = LDG_CPP_ARGUMENT_KIND_FP32;
        res = ldg_mem_cpy(&val->fp32, &word, sizeof(uint32_t));
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    if (kind == LDG_RUNTIME_JAVA_KIND_FP64)
    {
        val->kind = LDG_CPP_ARGUMENT_KIND_FP64;
        res = ldg_mem_cpy(&val->fp64, &word, sizeof(uint64_t));
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    return ldg_cpp_void_call(env, slot, arg, LDG_RUNTIME_JAVA_INVOKE_ARG_CUNT);
}

static uint32_t java_ops_field_get(void *ctx, void *tgt, const ldg_runtime_java_member_t *field, uint64_t *out)
{
    ldg_runtime_java_t *java = ctx;
    void *env = 0x0;
    void *ref = 0x0;
    void *obj = 0x0;
    uint64_t word = 0;
    uint32_t slot = LDG_RUNTIME_JAVA_JNI_SLOT_FIELD_GET;
    uint32_t kind = 0;
    uint32_t bit_cunt = 0;
    uint32_t res = 0;
    uint8_t sign = LDG_TRUTH_FALSE;
    uint8_t static_member = LDG_TRUTH_FALSE;

    if (LDG_UNLIKELY(!java || !field || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;
    res = java_member_tgt_get(field, tgt, &ref, &static_member);
    if (res != LDG_ERR_AOK) { return res; }

    res = java_env_get(java, &env);
    if (res != LDG_ERR_AOK) { return res; }

    res = java_kind_get(field->sig[0], &kind, &bit_cunt, &sign);
    if (res != LDG_ERR_AOK) { return res; }

    if (static_member) { slot = LDG_RUNTIME_JAVA_JNI_SLOT_STATIC_FIELD_GET; }

    res = java_member_invoke(env, slot + kind, kind, ref, field->id, 0x0, LDG_RUNTIME_JAVA_FIELD_ARG_CUNT, &word);
    if (res != LDG_ERR_AOK) { return res; }

    if (kind == LDG_RUNTIME_JAVA_KIND_OBJ)
    {
        res = java_global_ref_get(env, (void *)(uintptr_t)word, &obj);
        if (res != LDG_ERR_AOK) { return res; }

        *out = (uint64_t)(uintptr_t)obj;
        return LDG_ERR_AOK;
    }

    *out = word;
    if (kind != LDG_RUNTIME_JAVA_KIND_FP32 && kind != LDG_RUNTIME_JAVA_KIND_FP64) { *out = word & (UINT64_MAX >> (LDG_RUNTIME_JAVA_INT64_BIT_CUNT - bit_cunt)); }

    return LDG_ERR_AOK;
}

static uint32_t java_ops_field_set(void *ctx, void *tgt, const ldg_runtime_java_member_t *field, uint64_t word)
{
    ldg_runtime_java_t *java = ctx;
    void *env = 0x0;
    void *ref = 0x0;
    uint32_t slot = LDG_RUNTIME_JAVA_JNI_SLOT_FIELD_SET;
    uint32_t kind = 0;
    uint32_t bit_cunt = 0;
    uint32_t res = 0;
    uint8_t sign = LDG_TRUTH_FALSE;
    uint8_t static_member = LDG_TRUTH_FALSE;

    if (LDG_UNLIKELY(!java || !field)) { return LDG_ERR_FUNC_ARG_NULL; }

    res = java_member_tgt_get(field, tgt, &ref, &static_member);
    if (res != LDG_ERR_AOK) { return res; }

    res = java_env_get(java, &env);
    if (res != LDG_ERR_AOK) { return res; }

    res = java_kind_get(field->sig[0], &kind, &bit_cunt, &sign);
    if (res != LDG_ERR_AOK) { return res; }

    if (static_member) { slot = LDG_RUNTIME_JAVA_JNI_SLOT_STATIC_FIELD_SET; }

    return java_field_val_set(env, slot + kind, kind, ref, field->id, word);
}

static uint32_t java_text_str_get(void *env, void *text, const char **out)
{
    uint64_t word[LDG_RUNTIME_JAVA_ARG_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t *end = word;
    uint64_t raw = 0;
    uint32_t res = 0;

    *out = 0x0;
    *end++ = (uint64_t)(uintptr_t)text;
    end++;
    res = java_word_invoke(env, LDG_RUNTIME_JAVA_JNI_SLOT_TEXT_GET, word, end, &raw);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    *out = (const char *)(uintptr_t)raw;
    return LDG_ERR_AOK;
}

static uint32_t java_text_str_dealloc(void *env, void *text, const char *str)
{
    uint64_t word[LDG_RUNTIME_JAVA_ARG_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t *end = word;
    uint64_t raw = 0;

    *end++ = (uint64_t)(uintptr_t)text;
    *end++ = (uint64_t)(uintptr_t)str;
    return java_word_invoke(env, LDG_RUNTIME_JAVA_JNI_SLOT_TEXT_DEALLOC, word, end, &raw);
}

static uint32_t java_exc_ck(void *env, uint8_t *out)
{
    uint64_t word[LDG_RUNTIME_JAVA_ARG_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t raw = 0;
    uint32_t res = 0;

    *out = LDG_TRUTH_FALSE;
    res = java_word_invoke(env, LDG_RUNTIME_JAVA_JNI_SLOT_EXC_CK, word, word, &raw);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if ((uint8_t)raw != 0) { *out = LDG_TRUTH_TRUE; }

    return LDG_ERR_AOK;
}

static uint32_t java_exc_text_get(void *env, void *exc, void *class, void **out)
{
    uint64_t word[LDG_RUNTIME_JAVA_ARG_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t *end = word;
    uint64_t method = 0;
    uint64_t raw = 0;
    uint32_t res = 0;
    uint8_t found = LDG_TRUTH_FALSE;

    *out = 0x0;
    *end++ = (uint64_t)(uintptr_t)class;
    *end++ = (uint64_t)(uintptr_t)LDG_RUNTIME_JAVA_TEXT_METHOD;
    *end++ = (uint64_t)(uintptr_t)LDG_RUNTIME_JAVA_TEXT_METHOD_SIG;
    res = java_word_invoke(env, LDG_RUNTIME_JAVA_JNI_SLOT_METHOD_ID_GET, word, end, &method);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (method)
    {
        end = word;
        *end++ = (uint64_t)(uintptr_t)exc;
        *end++ = method;
        *end++ = 0;
        res = java_word_invoke(env, LDG_RUNTIME_JAVA_JNI_SLOT_INVOKE, word, end, &raw);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    res = java_exc_ck(env, &found);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (found) { return java_word_invoke(env, LDG_RUNTIME_JAVA_JNI_SLOT_EXC_RST, word, word, &method); }

    *out = (void *)(uintptr_t)raw;
    return LDG_ERR_AOK;
}

static uint32_t java_exc_text_cpy(void *env, void *text, const char *name, char *buff, uint32_t cap)
{
    const char *str = 0x0;
    uint32_t res = 0;
    uint32_t ret = 0;

    if (text)
    {
        res = java_text_str_get(env, text, &str);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    if (buff && cap && str) { ret = java_text_cpy(buff, cap, str); }

    if (buff && cap && !str) { ret = java_text_cpy(buff, cap, name); }

    if (str)
    {
        res = java_text_str_dealloc(env, text, str);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    if (text)
    {
        res = java_ref_dealloc(env, LDG_RUNTIME_JAVA_JNI_SLOT_LOCAL_REF_DEALLOC, text);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    return ret;
}

static uint32_t java_exc_rst(ldg_runtime_java_t *java, void *env, char *buff, uint32_t cap, uint8_t *out)
{
    uint64_t word[LDG_RUNTIME_JAVA_ARG_CAP] = LDG_ARR_ZERO_INIT;
    char name[LDG_RUNTIME_JAVA_NAME_CAP] = LDG_ARR_ZERO_INIT;
    void *class = 0x0;
    void *text = 0x0;
    uint64_t exc = 0;
    uint64_t raw = 0;
    uint32_t res = 0;

    res = java_exc_ck(env, out);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (!*out) { return LDG_ERR_AOK; }

    res = java_word_invoke(env, LDG_RUNTIME_JAVA_JNI_SLOT_EXC_GET, word, word, &exc);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = java_word_invoke(env, LDG_RUNTIME_JAVA_JNI_SLOT_EXC_RST, word, word, &raw);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (!exc) { return LDG_ERR_AOK; }

    res = java_ref_invoke(env, LDG_RUNTIME_JAVA_JNI_SLOT_OBJ_CLASS_GET, (void *)(uintptr_t)exc, &class);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (class)
    {
        if (java_class_name_get(java, class, name, LDG_RUNTIME_JAVA_NAME_CAP) != LDG_ERR_AOK) { name[0] = LDG_STR_TERM; }

        res = java_exc_text_get(env, (void *)(uintptr_t)exc, class, &text);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        res = java_ref_dealloc(env, LDG_RUNTIME_JAVA_JNI_SLOT_LOCAL_REF_DEALLOC, class);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    res = java_exc_text_cpy(env, text, name, buff, cap);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return java_ref_dealloc(env, LDG_RUNTIME_JAVA_JNI_SLOT_LOCAL_REF_DEALLOC, (void *)(uintptr_t)exc);
}

static uint32_t java_ops_invoke(void *ctx, void *tgt, const ldg_runtime_java_member_t *method, const uint64_t *val, uint64_t *out, char *exc, uint32_t exc_cap)
{
    ldg_runtime_java_t *java = ctx;
    void *env = 0x0;
    void *ref = 0x0;
    void *obj = 0x0;
    uint64_t word = 0;
    uint32_t slot = LDG_RUNTIME_JAVA_JNI_SLOT_INVOKE;
    uint32_t pos = 0;
    uint32_t kind = 0;
    uint32_t bit_cunt = 0;
    uint32_t res = 0;
    uint8_t sign = LDG_TRUTH_FALSE;
    uint8_t static_member = LDG_TRUTH_FALSE;
    uint8_t found = LDG_TRUTH_FALSE;

    if (LDG_UNLIKELY(!java || !method || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;
    if (exc && exc_cap) { exc[0] = LDG_STR_TERM; }

    res = java_member_tgt_get(method, tgt, &ref, &static_member);
    if (res != LDG_ERR_AOK) { return res; }

    res = java_env_get(java, &env);
    if (res != LDG_ERR_AOK) { return res; }

    while (method->sig[pos] != LDG_STR_TERM && method->sig[pos] != LDG_RUNTIME_JAVA_SIG_PARAM_CLOSE) { pos++; }

    if (method->sig[pos] == LDG_STR_TERM) { return LDG_ERR_STR_INVALID; }

    pos++;
    res = java_kind_get(method->sig[pos], &kind, &bit_cunt, &sign);
    if (res != LDG_ERR_AOK) { return res; }

    if (static_member) { slot = LDG_RUNTIME_JAVA_JNI_SLOT_STATIC_INVOKE; }

    res = java_member_invoke(env, slot + kind * LDG_RUNTIME_JAVA_INVOKE_SLOT_STEP, kind, ref, method->id, val, LDG_RUNTIME_JAVA_INVOKE_ARG_CUNT, &word);
    if (res != LDG_ERR_AOK) { return res; }

    res = java_exc_rst(java, env, exc, exc_cap, &found);
    if (res != LDG_ERR_AOK) { return res; }

    if (found) { return LDG_ERR_CANCELED; }

    if (kind == LDG_RUNTIME_JAVA_KIND_VOID) { return LDG_ERR_AOK; }

    if (kind == LDG_RUNTIME_JAVA_KIND_OBJ)
    {
        res = java_global_ref_get(env, (void *)(uintptr_t)word, &obj);
        if (res != LDG_ERR_AOK) { return res; }

        *out = (uint64_t)(uintptr_t)obj;
        return LDG_ERR_AOK;
    }

    *out = word;
    if (kind != LDG_RUNTIME_JAVA_KIND_FP32 && kind != LDG_RUNTIME_JAVA_KIND_FP64) { *out = word & (UINT64_MAX >> (LDG_RUNTIME_JAVA_INT64_BIT_CUNT - bit_cunt)); }

    return LDG_ERR_AOK;
}

static uint32_t java_heap_visit_cb(uint64_t class_tag, uint64_t size, uint64_t *tag, uint32_t len, void *content)
{
    java_heap_visit_t *visit = content;

    if (LDG_UNLIKELY(!visit || !tag)) { return LDG_RUNTIME_JAVA_VISIT_STOP; }

    if (visit->cunt == visit->max) { return LDG_RUNTIME_JAVA_VISIT_STOP; }

    *tag = LDG_RUNTIME_JAVA_TAG;
    visit->size += size;
    visit->class_tag = class_tag;
    visit->len = len;
    visit->cunt++;
    return LDG_ERR_AOK;
}

static uint32_t java_capability_add(ldg_runtime_java_t *java)
{
    uint64_t word[LDG_RUNTIME_JAVA_ARG_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t *end = word;
    uint8_t capability[LDG_RUNTIME_JAVA_CAPABILITY_SIZE] = LDG_ARR_ZERO_INIT;
    uint32_t res = 0;

    if (java->capability_ready) { return LDG_ERR_AOK; }

    capability[0] = LDG_RUNTIME_JAVA_CAPABILITY_TAG_OBJ;
    *end++ = (uint64_t)(uintptr_t)capability;
    res = java_jvmti_invoke(java, LDG_RUNTIME_JAVA_JVMTI_SLOT_CAPABILITY_ADD, word, end);
    if (res != LDG_ERR_AOK) { return res; }

    java->capability_ready = LDG_TRUTH_TRUE;
    return LDG_ERR_AOK;
}

static uint32_t java_tag_obj_hold(ldg_runtime_java_t *java, void *env, void *obj, void **elem_out, uint32_t cap, uint32_t *cunt_out)
{
    uint64_t word[LDG_RUNTIME_JAVA_ARG_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t *end = word;
    uint32_t res = 0;
    uint32_t ret = 0;

    *end++ = (uint64_t)(uintptr_t)obj;
    *end++ = LDG_RUNTIME_JAVA_TAG_NONE;
    ret = java_jvmti_invoke(java, LDG_RUNTIME_JAVA_JVMTI_SLOT_TAG_SET, word, end);
    if (ret == LDG_ERR_AOK && *cunt_out < cap)
    {
        ret = java_global_ref_get(env, obj, &elem_out[*cunt_out]);
        if (ret == LDG_ERR_AOK) { (*cunt_out)++; }

        return ret;
    }

    res = java_ref_dealloc(env, LDG_RUNTIME_JAVA_JNI_SLOT_LOCAL_REF_DEALLOC, obj);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ret;
}

static uint32_t java_tag_obj_list_get(ldg_runtime_java_t *java, void *class, java_heap_visit_t *visit, void ***list_out, uint32_t *cunt_out)
{
    uint64_t word[LDG_RUNTIME_JAVA_ARG_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t *end = word;
    void *cb[LDG_RUNTIME_JAVA_VISIT_CB_CUNT] = LDG_ARR_ZERO_INIT;
    java_heap_visit_cb_t func = 0x0;
    uint64_t tag = LDG_RUNTIME_JAVA_TAG;
    uint32_t res = 0;

    *list_out = 0x0;
    *cunt_out = 0;
    func = java_heap_visit_cb;
    res = ldg_mem_cpy(&cb[0], &func, sizeof(func));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    *end++ = LDG_RUNTIME_JAVA_VISIT_FLAG_NONE;
    *end++ = (uint64_t)(uintptr_t)class;
    *end++ = (uint64_t)(uintptr_t)cb;
    *end++ = (uint64_t)(uintptr_t)visit;
    res = java_jvmti_invoke(java, LDG_RUNTIME_JAVA_JVMTI_SLOT_HEAP_VISIT, word, end);
    if (res != LDG_ERR_AOK) { return res; }

    end = word;
    *end++ = LDG_RUNTIME_JAVA_TAG_CUNT;
    *end++ = (uint64_t)(uintptr_t)&tag;
    *end++ = (uint64_t)(uintptr_t)cunt_out;
    *end++ = (uint64_t)(uintptr_t)list_out;
    *end++ = 0;
    return java_jvmti_invoke(java, LDG_RUNTIME_JAVA_JVMTI_SLOT_TAG_OBJ_LIST, word, end);
}

static uint32_t java_ops_obj_find(void *ctx, void *class, void **elem_out, uint32_t cap, uint32_t *cunt_out, uint64_t *size_out)
{
    ldg_runtime_java_t *java = ctx;
    java_heap_visit_t visit = LDG_STRUCT_ZERO_INIT;
    void **list = 0x0;
    void *env = 0x0;
    uint32_t cunt = 0;
    uint32_t idx = 0;
    uint32_t res = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!java || !class || !elem_out || !cunt_out || !size_out)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!cap)) { return LDG_ERR_FUNC_ARG_INVALID; }

    *cunt_out = 0;
    *size_out = 0;
    res = java_env_get(java, &env);
    if (res != LDG_ERR_AOK) { return res; }

    res = java_capability_add(java);
    if (res != LDG_ERR_AOK) { return res; }

    visit.max = cap;
    res = java_tag_obj_list_get(java, class, &visit, &list, &cunt);
    if (res != LDG_ERR_AOK) { return res; }

    for (idx = 0; ret == LDG_ERR_AOK && idx < cunt; idx++) { ret = java_tag_obj_hold(java, env, list[idx], elem_out, cap, cunt_out); }

    if (list)
    {
        res = java_jvmti_dealloc(java, list);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    *size_out = visit.size;
    return ret;
}

static uint32_t java_ops_text_new(void *ctx, const char *str, void **out)
{
    ldg_runtime_java_t *java = ctx;
    void *env = 0x0;
    void *local = 0x0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!java || !str || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0x0;
    res = java_env_get(java, &env);
    if (res != LDG_ERR_AOK) { return res; }

    res = java_ref_invoke(env, LDG_RUNTIME_JAVA_JNI_SLOT_TEXT_NEW, str, &local);
    if (res != LDG_ERR_AOK) { return res; }

    res = java_global_ref_get(env, local, out);
    if (res != LDG_ERR_AOK) { return res; }

    if (LDG_UNLIKELY(!*out)) { return LDG_ERR_ALLOC_NULL; }

    return LDG_ERR_AOK;
}

static uint32_t java_ops_text_get(void *ctx, void *text, char *buff, uint32_t cap)
{
    ldg_runtime_java_t *java = ctx;
    const char *str = 0x0;
    void *env = 0x0;
    uint32_t res = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!java || !text || !buff)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!cap)) { return LDG_ERR_FUNC_ARG_INVALID; }

    buff[0] = LDG_STR_TERM;
    res = java_env_get(java, &env);
    if (res != LDG_ERR_AOK) { return res; }

    res = java_text_str_get(env, text, &str);
    if (res != LDG_ERR_AOK) { return res; }

    if (LDG_UNLIKELY(!str)) { return LDG_ERR_ALLOC_NULL; }

    ret = java_text_cpy(buff, cap, str);
    res = java_text_str_dealloc(env, text, str);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return ret;
}

static uint32_t java_ops_ref_dealloc(void *ctx, void *ref)
{
    ldg_runtime_java_t *java = ctx;
    void *env = 0x0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!java)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (!ref) { return LDG_ERR_AOK; }

    res = java_env_get(java, &env);
    if (res != LDG_ERR_AOK) { return res; }

    return java_ref_dealloc(env, LDG_RUNTIME_JAVA_JNI_SLOT_GLOBAL_REF_DEALLOC, ref);
}

uint32_t ldg_runtime_java_init(ldg_runtime_java_t *java, ldg_runtime_java_ops_t *ops, const char *mod_name)
{
    uint32_t res = 0;

    if (LDG_UNLIKELY(!java || !ops || !mod_name)) { return LDG_ERR_FUNC_ARG_NULL; }

    res = ldg_mem_zero(java, sizeof(ldg_runtime_java_t));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_mem_zero(ops, sizeof(ldg_runtime_java_ops_t));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    java->mod_name = mod_name;
    ops->ctx = java;
    ops->status_get = java_ops_status_get;
    ops->class_find = java_ops_class_find;
    ops->class_name_get = java_ops_class_name_get;
    ops->obj_class_get = java_ops_obj_class_get;
    ops->class_visit = java_ops_class_visit;
    ops->member_visit = java_ops_member_visit;
    ops->field_find = java_ops_field_find;
    ops->method_find = java_ops_method_find;
    ops->field_get = java_ops_field_get;
    ops->field_set = java_ops_field_set;
    ops->invoke = java_ops_invoke;
    ops->obj_find = java_ops_obj_find;
    ops->text_new = java_ops_text_new;
    ops->text_get = java_ops_text_get;
    ops->ref_dealloc = java_ops_ref_dealloc;
    ops->kind_get = java_kind_get;
    ops->param_next = java_param_next;

    return LDG_ERR_AOK;
}

uint32_t ldg_runtime_java_shutdown(ldg_runtime_java_t *java)
{
    uint32_t res = 0;

    if (LDG_UNLIKELY(!java)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (java->proc_ready)
    {
        res = ldg_sys_proc_close(&java->proc);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }
    }

    java->proc_ready = LDG_TRUTH_FALSE;
    java->ready = LDG_TRUTH_FALSE;
    return LDG_ERR_AOK;
}
