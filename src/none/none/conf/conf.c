#include <stdint.h>

#include <dangling/conf/conf.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/mem/cpy.h>
#include <dangling/str/str.h>

#define LDG_CONF_LN_MARK_CUNT 4

static uint8_t conf_lower_is(uint8_t val)
{
    if (val >= 'a' && val <= 'z') { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}

static uint8_t conf_key_char_is(uint8_t val)
{
    if (conf_lower_is(val) == LDG_TRUTH_TRUE) { return LDG_TRUTH_TRUE; }

    if ((uint8_t)(val - LDG_ASCII_DIGIT_ZERO) < LDG_BASE_DEC) { return LDG_TRUTH_TRUE; }

    if (val == '_') { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}

static uint32_t conf_ln_end_find(const char *src, uint64_t src_len, uint64_t at, uint64_t *out)
{
    uint64_t idx = 0;
    uint8_t val = 0;

    for (idx = at; idx < src_len; idx++)
    {
        val = (uint8_t)src[idx];
        if (val == LDG_ASCII_LF)
        {
            *out = idx;
            return LDG_ERR_AOK;
        }

        if (LDG_UNLIKELY(val < LDG_ASCII_PRINTABLE_MIN || val > LDG_ASCII_PRINTABLE_MAX)) { return LDG_ERR_STR_INVALID; }
    }

    return LDG_ERR_EOF;
}

static uint32_t conf_ln_parse(const char *src, uint64_t at, uint64_t end, ldg_conf_entry_t *out)
{
    uint64_t pos = at;
    uint64_t quote = end;

    if (LDG_UNLIKELY(conf_lower_is((uint8_t)src[pos]) != LDG_TRUTH_TRUE)) { return LDG_ERR_STR_FMT; }

    while (pos < end && conf_key_char_is((uint8_t)src[pos]) == LDG_TRUTH_TRUE) { pos++; }

    if (LDG_UNLIKELY(pos - at > LDG_CONF_KEY_MAX)) { return LDG_ERR_OVERFLOW; }

    out->key_off = at;
    out->key_len = (uint32_t)(pos - at);

    if (LDG_UNLIKELY(pos >= end || src[pos] != '=')) { return LDG_ERR_STR_FMT; }

    pos++;
    if (LDG_UNLIKELY(pos >= end || src[pos] != LDG_ASCII_QUOTE)) { return LDG_ERR_STR_FMT; }

    pos++;
    quote--;
    if (LDG_UNLIKELY(quote < pos || src[quote] != LDG_ASCII_QUOTE)) { return LDG_ERR_STR_FMT; }

    if (LDG_UNLIKELY(quote - pos > LDG_CONF_VAL_MAX)) { return LDG_ERR_OVERFLOW; }

    out->val_off = pos;
    out->val_len = (uint32_t)(quote - pos);

    return LDG_ERR_AOK;
}

uint32_t ldg_conf_parse(const char *src, uint64_t src_len, ldg_conf_entry_t *entry, uint64_t entry_cap, uint64_t *cunt_out, uint64_t *ln_out)
{
    uint64_t at = 0;
    uint64_t end = 0;
    uint64_t cunt = 0;
    uint64_t ln = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!cunt_out || !ln_out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *cunt_out = 0;
    *ln_out = 0;

    if (LDG_UNLIKELY((!src && src_len > 0) || (!entry && entry_cap > 0))) { return LDG_ERR_FUNC_ARG_NULL; }

    while (at < src_len)
    {
        *ln_out = ln;

        ret = conf_ln_end_find(src, src_len, at, &end);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

        if (end > at)
        {
            if (LDG_UNLIKELY(cunt >= entry_cap)) { return LDG_ERR_FULL; }

            if (LDG_UNLIKELY(ln > UINT32_MAX)) { return LDG_ERR_OVERFLOW; }

            ret = conf_ln_parse(src, at, end, &entry[cunt]);
            if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

            entry[cunt].ln = (uint32_t)ln;
            cunt++;
        }

        at = end;
        at++;
        ln++;
    }

    *cunt_out = cunt;
    *ln_out = ln;

    return LDG_ERR_AOK;
}

uint32_t ldg_conf_entry_find(const char *src, const ldg_conf_entry_t *entry, uint64_t entry_cunt, const char *key, uint64_t at, uint64_t *out)
{
    uint64_t idx = 0;
    uint64_t key_len = 0;
    uint32_t cmp = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = UINT64_MAX;

    if (LDG_UNLIKELY(!src || !entry || !key)) { return LDG_ERR_FUNC_ARG_NULL; }

    while (key_len <= LDG_CONF_KEY_MAX && key[key_len] != LDG_STR_TERM) { key_len++; }

    if (LDG_UNLIKELY(key_len == 0 || key_len > LDG_CONF_KEY_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    for (idx = at; idx < entry_cunt; idx++)
    {
        if ((uint64_t)entry[idx].key_len != key_len) { continue; }

        ret = ldg_mem_cmp(src + entry[idx].key_off, key, key_len, &cmp);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

        if (cmp == LDG_MEM_ORD_EQ)
        {
            *out = idx;
            return LDG_ERR_AOK;
        }
    }

    return LDG_ERR_NOT_FOUND;
}

uint32_t ldg_conf_val_cpy(const char *src, const ldg_conf_entry_t *entry, char *dst, uint64_t dst_cap)
{
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!src || !entry || !dst)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(dst_cap <= (uint64_t)entry->val_len)) { return LDG_ERR_OVERFLOW; }

    if (entry->val_len > 0)
    {
        ret = ldg_mem_cpy(dst, src + entry->val_off, (uint64_t)entry->val_len);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
    }

    dst[entry->val_len] = LDG_STR_TERM;

    return LDG_ERR_AOK;
}

uint32_t ldg_conf_entry_wr(char *dst, uint64_t dst_cap, uint64_t *pos, const char *key, const char *val, uint64_t val_len)
{
    uint64_t key_len = 0;
    uint64_t idx = 0;
    uint64_t at = 0;
    uint64_t total = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!dst || !pos || !key || (!val && val_len > 0))) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(conf_lower_is((uint8_t)key[0]) != LDG_TRUTH_TRUE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    while (key_len <= LDG_CONF_KEY_MAX && conf_key_char_is((uint8_t)key[key_len]) == LDG_TRUTH_TRUE) { key_len++; }

    if (LDG_UNLIKELY(key_len > LDG_CONF_KEY_MAX || key[key_len] != LDG_STR_TERM)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(val_len > LDG_CONF_VAL_MAX)) { return LDG_ERR_OVERFLOW; }

    for (idx = 0; idx < val_len; idx++) { if (LDG_UNLIKELY((uint8_t)val[idx] < LDG_ASCII_PRINTABLE_MIN || (uint8_t)val[idx] > LDG_ASCII_PRINTABLE_MAX)) { return LDG_ERR_STR_INVALID; } }

    at = *pos;
    total = key_len + val_len + LDG_CONF_LN_MARK_CUNT;
    if (LDG_UNLIKELY(at > dst_cap || dst_cap - at < total)) { return LDG_ERR_FULL; }

    ret = ldg_mem_cpy(dst + at, key, key_len);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    at += key_len;
    dst[at] = '=';
    at++;
    dst[at] = LDG_ASCII_QUOTE;
    at++;

    if (val_len > 0)
    {
        ret = ldg_mem_cpy(dst + at, val, val_len);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

        at += val_len;
    }

    dst[at] = LDG_ASCII_QUOTE;
    at++;
    dst[at] = LDG_ASCII_LF;
    at++;
    *pos = at;

    return LDG_ERR_AOK;
}
