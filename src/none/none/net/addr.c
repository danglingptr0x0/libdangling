#include <stdint.h>

#include <dangling/net/sock.h>
#include <dangling/str/str.h>
#include <dangling/core/bits.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>

#define LDG_NET_SOCK_OCTET_CUNT 4
#define LDG_NET_SOCK_OCTET_MAX 255
#define LDG_NET_SOCK_OCTET_DIGIT_MAX 3
#define LDG_NET_SOCK_OCTET_SEP '.'

uint32_t ldg_net_sock_addr_parse(const char *text, uint32_t *out)
{
    uint64_t pos = 0;
    uint32_t octet = 0;
    uint32_t octet_idx = 0;
    uint32_t digit_cunt = 0;
    uint32_t addr = 0;

    if (LDG_UNLIKELY(!text || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;

    while (octet_idx < LDG_NET_SOCK_OCTET_CUNT)
    {
        octet = 0;
        digit_cunt = 0;

        while (ldg_char_digit_is((uint8_t)text[pos]) == LDG_TRUTH_TRUE)
        {
            octet = (octet * LDG_BASE_DEC) + (uint32_t)(text[pos] - LDG_ASCII_DIGIT_ZERO);
            digit_cunt++;
            pos++;

            if (digit_cunt > LDG_NET_SOCK_OCTET_DIGIT_MAX || octet > LDG_NET_SOCK_OCTET_MAX) { return LDG_ERR_FUNC_ARG_INVALID; }
        }

        if (digit_cunt == 0) { return LDG_ERR_FUNC_ARG_INVALID; }

        addr = (addr << LDG_BYTE_BITS) | octet;
        octet_idx++;

        if (octet_idx == LDG_NET_SOCK_OCTET_CUNT) { break; }

        if (text[pos] != LDG_NET_SOCK_OCTET_SEP) { return LDG_ERR_FUNC_ARG_INVALID; }

        pos++;
    }

    if (text[pos] != LDG_STR_TERM) { return LDG_ERR_FUNC_ARG_INVALID; }

    *out = addr;

    return LDG_ERR_AOK;
}
