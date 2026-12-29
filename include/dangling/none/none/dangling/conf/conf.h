#ifndef LDG_CONF_CONF_H
#define LDG_CONF_CONF_H

#include <stdint.h>
#include <dangling/core/macros.h>

#define LDG_CONF_KEY_MAX 63
#define LDG_CONF_VAL_MAX 4095

typedef struct ldg_conf_entry
{
    uint64_t key_off;
    uint64_t val_off;
    uint32_t key_len;
    uint32_t val_len;
    uint32_t ln;
    uint8_t pudding[4];
} ldg_conf_entry_t;

LDG_EXPORT uint32_t ldg_conf_parse(const char *src, uint64_t src_len, ldg_conf_entry_t *entry, uint64_t entry_cap, uint64_t *cunt_out, uint64_t *ln_out);
LDG_EXPORT uint32_t ldg_conf_entry_find(const char *src, const ldg_conf_entry_t *entry, uint64_t entry_cunt, const char *key, uint64_t at, uint64_t *out);
LDG_EXPORT uint32_t ldg_conf_val_cpy(const char *src, const ldg_conf_entry_t *entry, char *dst, uint64_t dst_cap);
LDG_EXPORT uint32_t ldg_conf_entry_wr(char *dst, uint64_t dst_cap, uint64_t *pos, const char *key, const char *val, uint64_t val_len);

#endif
