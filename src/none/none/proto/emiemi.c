#include <dangling/proto/emiemi.h>
#include <dangling/core/bits.h>
#include <dangling/core/err.h>
#include <dangling/mem/alloc.h>
#include <dangling/mem/cpy.h>
#include <dangling/mem/secure.h>
#include <dangling/sys/machine.h>

#define LDG_EMIEMI_RESYNC_STEP 1
#define LDG_EMIEMI_MARKER_UNMATCHED 0
#define LDG_EMIEMI_ARCHIVE_NAME_LEN_OFF 0
#define LDG_EMIEMI_ARCHIVE_CKSUM_OFF 2
#define LDG_EMIEMI_ARCHIVE_SHIFT_MID 2
#define LDG_EMIEMI_ARCHIVE_SHIFT_HIGH 3
#define EMIEMI_WIRE_STAGE_LEN 64U

typedef struct emiemi_wire
{
    ldg_emiemi_io_ctx_t *io;
    ldg_byte_t *dst;
    const ldg_byte_t *src;
    ldg_dword_t cap;
    ldg_dword_t pos;
    ldg_dword_t stage_len;
    uint32_t ret;
    ldg_byte_t stage[EMIEMI_WIRE_STAGE_LEN];
    uint8_t rd;
    uint8_t pudding[7];
} emiemi_wire_t;

static void emiemi_size_to_hex_convert(ldg_dword_t val, ldg_byte_t *out)
{
    ldg_dword_t idx = 0;
    ldg_dword_t nibble = 0;

    for (idx = 0; idx < LDG_EMIEMI_SIZE_FIELD_LEN; idx++)
    {
        nibble = (val >> (4 * (LDG_EMIEMI_SIZE_FIELD_LEN - 1 - idx))) & 0x0F;
        out[idx] = (ldg_byte_t)((nibble < 10) ? ('0' + nibble) : ('A' + nibble - 10));
    }
}

static uint32_t emiemi_hex_to_size_convert(const ldg_byte_t *hex, ldg_dword_t *out)
{
    ldg_dword_t val = 0;
    ldg_dword_t idx = 0;
    ldg_byte_t ch = 0;

    for (idx = 0; idx < LDG_EMIEMI_SIZE_FIELD_LEN; idx++)
    {
        ch = hex[idx];
        val <<= 4;
        if (ch >= '0' && ch <= '9') { val |= (uint32_t)(ch - '0'); }
        else if (ch >= 'A' && ch <= 'F') { val |= (uint32_t)(ch - 'A' + 10); }
        else { return LDG_ERR_PROTO_EMIEMI_BAD_SIZE; }
    }

    *out = val;
    return LDG_ERR_AOK;
}

static ldg_dword_t emiemi_marker_resync(const ldg_byte_t *marker, ldg_dword_t matched, uint8_t ch)
{
    ldg_dword_t cand = 0;
    ldg_dword_t pos = 0;

    for (cand = matched; cand > 0; cand--)
    {
        if (marker[cand - LDG_EMIEMI_RESYNC_STEP] != ch) { continue; }

        for (pos = 0; pos + LDG_EMIEMI_RESYNC_STEP < cand; pos++) { if (marker[pos] != marker[matched - cand + LDG_EMIEMI_RESYNC_STEP + pos]) { break; } }

        if (pos + LDG_EMIEMI_RESYNC_STEP >= cand) { return cand; }
    }

    return LDG_EMIEMI_MARKER_UNMATCHED;
}

LDG_EXPORT ldg_dword_t ldg_emiemi_fnv1a_compute(const ldg_byte_t *data, ldg_dword_t len)
{
    ldg_dword_t hash = LDG_EMIEMI_FNV1A_OFFSET;
    ldg_dword_t idx = 0;

    if (!data) { return 0; }

    for (idx = 0; idx < len; idx++)
    {
        hash ^= data[idx];
        hash *= LDG_EMIEMI_FNV1A_PRIME;
    }

    return hash;
}

LDG_EXPORT uint32_t ldg_emiemi_hdr_recv(ldg_emiemi_io_ctx_t *io, ldg_dword_t *payload_len)
{
    const ldg_byte_t *marker = (const ldg_byte_t *)LDG_EMIEMI_START_MARKER;
    ldg_byte_t hex[LDG_EMIEMI_SIZE_FIELD_LEN] = LDG_ARR_ZERO_INIT;
    ldg_dword_t idx = 0;
    ldg_dword_t iter = 0;
    ldg_dword_t consumed = 0;
    uint8_t ch = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!io)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!io->rd_byte)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!payload_len)) { return LDG_ERR_FUNC_ARG_NULL; }

    while (idx < LDG_EMIEMI_START_MARKER_LEN)
    {
        ret = io->rd_byte(io->ctx, &ch);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
        {
            if (ret == LDG_ERR_EOF && consumed == 0) { return LDG_ERR_EOF; }

            return LDG_ERR_PROTO_EMIEMI_IO_RD;
        }

        consumed++;

        if (ch == marker[idx]) { idx++; }
        else { idx = emiemi_marker_resync(marker, idx, ch); }
    }

    for (iter = 0; iter < LDG_EMIEMI_SIZE_FIELD_LEN; iter++)
    {
        ret = io->rd_byte(io->ctx, &ch);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_PROTO_EMIEMI_IO_RD; }

        hex[iter] = ch;
    }

    ret = emiemi_hex_to_size_convert(hex, payload_len);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(*payload_len > LDG_EMIEMI_MAX_PAYLOAD)) { return LDG_ERR_PROTO_EMIEMI_BAD_SIZE; }

    ret = io->rd_byte(io->ctx, &ch);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_PROTO_EMIEMI_IO_RD; }

    if (LDG_UNLIKELY(ch != LDG_EMIEMI_DELIM)) { return LDG_ERR_PROTO_EMIEMI_BAD_DELIM; }

    return LDG_ERR_AOK;
}

LDG_EXPORT uint32_t ldg_emiemi_payload_recv(ldg_emiemi_io_ctx_t *io, ldg_byte_t *buff, ldg_dword_t buff_len, ldg_dword_t payload_len, ldg_dword_t *cksum)
{
    const ldg_byte_t *end = (const ldg_byte_t *)LDG_EMIEMI_END_MARKER;
    ldg_dword_t hash = LDG_EMIEMI_FNV1A_OFFSET;
    ldg_dword_t idx = 0;
    uint8_t ch = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!io)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!io->rd_byte)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!buff)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(payload_len > LDG_EMIEMI_MAX_PAYLOAD)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(buff_len < payload_len)) { return LDG_ERR_PROTO_EMIEMI_BUFF_TOO_SMALL; }

    for (idx = 0; idx < payload_len; idx++)
    {
        ret = io->rd_byte(io->ctx, &ch);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_PROTO_EMIEMI_IO_RD; }

        buff[idx] = ch;
        hash ^= ch;
        hash *= LDG_EMIEMI_FNV1A_PRIME;
    }

    for (idx = 0; idx < LDG_EMIEMI_END_MARKER_LEN; idx++)
    {
        ret = io->rd_byte(io->ctx, &ch);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_PROTO_EMIEMI_IO_RD; }

        if (LDG_UNLIKELY(ch != end[idx])) { return LDG_ERR_PROTO_EMIEMI_BAD_MARKER; }
    }

    if (cksum) { *cksum = hash; }

    return LDG_ERR_AOK;
}

LDG_EXPORT uint32_t ldg_emiemi_recv(ldg_emiemi_io_ctx_t *io, ldg_byte_t *buff, ldg_dword_t buff_len, ldg_dword_t *payload_len, ldg_dword_t *cksum)
{
    ldg_dword_t len = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!buff)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!payload_len)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_emiemi_hdr_recv(io, &len);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(buff_len < len)) { return LDG_ERR_PROTO_EMIEMI_BUFF_TOO_SMALL; }

    ret = ldg_emiemi_payload_recv(io, buff, buff_len, len, cksum);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    *payload_len = len;
    return LDG_ERR_AOK;
}

LDG_EXPORT uint32_t ldg_emiemi_send(ldg_emiemi_io_ctx_t *io, const ldg_byte_t *payload, ldg_dword_t payload_len, ldg_dword_t *cksum)
{
    ldg_byte_t hdr[LDG_EMIEMI_HDR_LEN] = LDG_ARR_ZERO_INIT;
    const ldg_byte_t *end = (const ldg_byte_t *)LDG_EMIEMI_END_MARKER;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!io)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!io->wr)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!payload)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(payload_len > LDG_EMIEMI_MAX_PAYLOAD)) { return LDG_ERR_PROTO_EMIEMI_BAD_SIZE; }

    if (LDG_UNLIKELY(ldg_mem_secure_cpy(hdr, LDG_EMIEMI_START_MARKER, LDG_EMIEMI_START_MARKER_LEN) != LDG_ERR_AOK)) { return LDG_ERR_MEM_BAD; }

    emiemi_size_to_hex_convert(payload_len, hdr + LDG_EMIEMI_START_MARKER_LEN);
    hdr[LDG_EMIEMI_HDR_LEN - 1] = LDG_EMIEMI_DELIM;

    ret = io->wr(hdr, LDG_EMIEMI_HDR_LEN, io->ctx);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_PROTO_EMIEMI_IO_WR; }

    ret = io->wr(payload, payload_len, io->ctx);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_PROTO_EMIEMI_IO_WR; }

    ret = io->wr(end, LDG_EMIEMI_END_MARKER_LEN, io->ctx);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_PROTO_EMIEMI_IO_WR; }

    if (cksum) { *cksum = ldg_emiemi_fnv1a_compute(payload, payload_len); }

    return LDG_ERR_AOK;
}

LDG_EXPORT uint32_t ldg_emiemi_encode(const ldg_byte_t *payload, ldg_dword_t payload_len, ldg_byte_t *out, ldg_dword_t out_len, ldg_dword_t *cksum)
{
    ldg_dword_t required = 0;
    ldg_dword_t offset = 0;

    if (LDG_UNLIKELY(!payload)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(payload_len > LDG_EMIEMI_MAX_PAYLOAD)) { return LDG_ERR_PROTO_EMIEMI_BAD_SIZE; }

    required = ldg_emiemi_encoded_size_get(payload_len);
    if (LDG_UNLIKELY(required == 0)) { return LDG_ERR_OVERFLOW; }

    if (LDG_UNLIKELY(out_len < required)) { return LDG_ERR_PROTO_EMIEMI_BUFF_TOO_SMALL; }

    if (LDG_UNLIKELY(ldg_mem_secure_cpy(out, LDG_EMIEMI_START_MARKER, LDG_EMIEMI_START_MARKER_LEN) != LDG_ERR_AOK)) { return LDG_ERR_MEM_BAD; }

    offset = LDG_EMIEMI_START_MARKER_LEN;

    emiemi_size_to_hex_convert(payload_len, out + offset);
    offset += LDG_EMIEMI_SIZE_FIELD_LEN;

    out[offset] = LDG_EMIEMI_DELIM;
    offset++;

    if (LDG_UNLIKELY(ldg_mem_secure_cpy(out + offset, payload, payload_len) != LDG_ERR_AOK)) { return LDG_ERR_MEM_BAD; }

    offset += payload_len;

    if (LDG_UNLIKELY(ldg_mem_secure_cpy(out + offset, LDG_EMIEMI_END_MARKER, LDG_EMIEMI_END_MARKER_LEN) != LDG_ERR_AOK)) { return LDG_ERR_MEM_BAD; }

    if (cksum) { *cksum = ldg_emiemi_fnv1a_compute(payload, payload_len); }

    return LDG_ERR_AOK;
}

LDG_EXPORT uint32_t ldg_emiemi_decode(const ldg_byte_t *frame, ldg_dword_t frame_len, const ldg_byte_t **payload, ldg_dword_t *payload_len, ldg_dword_t *cksum)
{
    const ldg_byte_t *start = (const ldg_byte_t *)LDG_EMIEMI_START_MARKER;
    const ldg_byte_t *end = (const ldg_byte_t *)LDG_EMIEMI_END_MARKER;
    ldg_dword_t len = 0;
    ldg_dword_t expected_len = 0;
    ldg_dword_t end_offset = 0;
    ldg_dword_t idx = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!frame)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!payload)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!payload_len)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(frame_len < LDG_EMIEMI_OVERHEAD)) { return LDG_ERR_PROTO_EMIEMI_TRUNC; }

    for (idx = 0; idx < LDG_EMIEMI_START_MARKER_LEN; idx++) { if (LDG_UNLIKELY(frame[idx] != start[idx])) { return LDG_ERR_PROTO_EMIEMI_BAD_MARKER; } }

    ret = emiemi_hex_to_size_convert(frame + LDG_EMIEMI_START_MARKER_LEN, &len);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(len > LDG_EMIEMI_MAX_PAYLOAD)) { return LDG_ERR_PROTO_EMIEMI_BAD_SIZE; }

    if (LDG_UNLIKELY(frame[LDG_EMIEMI_HDR_LEN - 1] != LDG_EMIEMI_DELIM)) { return LDG_ERR_PROTO_EMIEMI_BAD_DELIM; }

    expected_len = LDG_EMIEMI_OVERHEAD + len;
    if (LDG_UNLIKELY(expected_len < len)) { return LDG_ERR_OVERFLOW; }

    if (LDG_UNLIKELY(frame_len < expected_len)) { return LDG_ERR_PROTO_EMIEMI_TRUNC; }

    end_offset = LDG_EMIEMI_HDR_LEN + len;
    for (idx = 0; idx < LDG_EMIEMI_END_MARKER_LEN; idx++) { if (LDG_UNLIKELY(frame[end_offset + idx] != end[idx])) { return LDG_ERR_PROTO_EMIEMI_BAD_MARKER; } }

    *payload = frame + LDG_EMIEMI_HDR_LEN;
    *payload_len = len;

    if (cksum) { *cksum = ldg_emiemi_fnv1a_compute(frame + LDG_EMIEMI_HDR_LEN, len); }

    return LDG_ERR_AOK;
}

static void emiemi_archive_word_put(ldg_byte_t *out, ldg_dword_t val)
{
    out[0] = (ldg_byte_t)(val & LDG_BYTE_MASK);
    out[1] = (ldg_byte_t)((val >> LDG_BYTE_BITS) & LDG_BYTE_MASK);
}

static ldg_dword_t emiemi_archive_word_get(const ldg_byte_t *in)
{
    return (ldg_dword_t)in[0] | ((ldg_dword_t)in[1] << LDG_BYTE_BITS);
}

static void emiemi_archive_dword_put(ldg_byte_t *out, ldg_dword_t val)
{
    out[0] = (ldg_byte_t)(val & LDG_BYTE_MASK);
    out[1] = (ldg_byte_t)((val >> LDG_BYTE_BITS) & LDG_BYTE_MASK);
    out[2] = (ldg_byte_t)((val >> (LDG_BYTE_BITS * LDG_EMIEMI_ARCHIVE_SHIFT_MID)) & LDG_BYTE_MASK);
    out[3] = (ldg_byte_t)((val >> (LDG_BYTE_BITS * LDG_EMIEMI_ARCHIVE_SHIFT_HIGH)) & LDG_BYTE_MASK);
}

static ldg_dword_t emiemi_archive_dword_get(const ldg_byte_t *in)
{
    return (ldg_dword_t)in[0] | ((ldg_dword_t)in[1] << LDG_BYTE_BITS) | ((ldg_dword_t)in[2] << (LDG_BYTE_BITS * LDG_EMIEMI_ARCHIVE_SHIFT_MID)) | ((ldg_dword_t)in[3] << (LDG_BYTE_BITS * LDG_EMIEMI_ARCHIVE_SHIFT_HIGH));
}

static uint32_t emiemi_bytes_rd(ldg_emiemi_io_ctx_t *io, ldg_byte_t *dst, ldg_dword_t len)
{
    ldg_dword_t idx = 0;
    uint8_t ch = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!io || !dst)) { return LDG_ERR_FUNC_ARG_NULL; }

    for (idx = 0; idx < len; idx++)
    {
        ret = io->rd_byte(io->ctx, &ch);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_PROTO_EMIEMI_IO_RD; }

        dst[idx] = ch;
    }

    return LDG_ERR_AOK;
}

static uint32_t emiemi_bytes_discard(ldg_emiemi_io_ctx_t *io, ldg_dword_t len)
{
    ldg_dword_t idx = 0;
    uint8_t ch = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!io)) { return LDG_ERR_FUNC_ARG_NULL; }

    for (idx = 0; idx < len; idx++)
    {
        ret = io->rd_byte(io->ctx, &ch);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_PROTO_EMIEMI_IO_RD; }
    }

    return LDG_ERR_AOK;
}

LDG_EXPORT uint32_t ldg_emiemi_archive_member_add(ldg_emiemi_io_ctx_t *io, const char *name, const ldg_byte_t *data, ldg_dword_t len)
{
    ldg_byte_t frame_hdr[LDG_EMIEMI_HDR_LEN] = LDG_ARR_ZERO_INIT;
    ldg_byte_t arch_hdr[LDG_EMIEMI_ARCHIVE_HDR_LEN] = LDG_ARR_ZERO_INIT;
    const ldg_byte_t *end = (const ldg_byte_t *)LDG_EMIEMI_END_MARKER;
    ldg_dword_t name_len = 0;
    ldg_dword_t payload_len = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!io || !name)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!io->wr)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!data && len > 0)) { return LDG_ERR_FUNC_ARG_NULL; }

    while (name[name_len] != LDG_STR_TERM && name_len <= LDG_EMIEMI_ARCHIVE_NAME_MAX) { name_len++; }

    if (LDG_UNLIKELY(name_len == 0 || name_len > LDG_EMIEMI_ARCHIVE_NAME_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(len > LDG_EMIEMI_MAX_PAYLOAD - LDG_EMIEMI_ARCHIVE_HDR_LEN - name_len)) { return LDG_ERR_OVERFLOW; }

    payload_len = LDG_EMIEMI_ARCHIVE_HDR_LEN + name_len + len;

    emiemi_archive_word_put(arch_hdr + LDG_EMIEMI_ARCHIVE_NAME_LEN_OFF, name_len);
    emiemi_archive_dword_put(arch_hdr + LDG_EMIEMI_ARCHIVE_CKSUM_OFF, ldg_emiemi_fnv1a_compute(data, len));

    if (LDG_UNLIKELY(ldg_mem_secure_cpy(frame_hdr, LDG_EMIEMI_START_MARKER, LDG_EMIEMI_START_MARKER_LEN) != LDG_ERR_AOK)) { return LDG_ERR_MEM_BAD; }

    emiemi_size_to_hex_convert(payload_len, frame_hdr + LDG_EMIEMI_START_MARKER_LEN);
    frame_hdr[LDG_EMIEMI_DELIM_OFF] = LDG_EMIEMI_DELIM;

    ret = io->wr(frame_hdr, LDG_EMIEMI_HDR_LEN, io->ctx);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_PROTO_EMIEMI_IO_WR; }

    ret = io->wr(arch_hdr, LDG_EMIEMI_ARCHIVE_HDR_LEN, io->ctx);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_PROTO_EMIEMI_IO_WR; }

    ret = io->wr((const ldg_byte_t *)name, name_len, io->ctx);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_PROTO_EMIEMI_IO_WR; }

    if (len > 0)
    {
        ret = io->wr(data, len, io->ctx);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_PROTO_EMIEMI_IO_WR; }
    }

    ret = io->wr(end, LDG_EMIEMI_END_MARKER_LEN, io->ctx);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_PROTO_EMIEMI_IO_WR; }

    return LDG_ERR_AOK;
}

LDG_EXPORT uint32_t ldg_emiemi_archive_member_get(ldg_emiemi_io_ctx_t *io, ldg_emiemi_archive_member_t *out, ldg_byte_t *buff, ldg_dword_t buff_cap)
{
    ldg_byte_t arch_hdr[LDG_EMIEMI_ARCHIVE_HDR_LEN] = LDG_ARR_ZERO_INIT;
    const ldg_byte_t *end = (const ldg_byte_t *)LDG_EMIEMI_END_MARKER;
    ldg_dword_t payload_len = 0;
    ldg_dword_t name_len = 0;
    ldg_dword_t data_len = 0;
    ldg_dword_t cksum_rd = 0;
    ldg_dword_t idx = 0;
    uint8_t ch = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!io || !out || !buff)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!io->rd_byte)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_emiemi_hdr_recv(io, &payload_len);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(payload_len < LDG_EMIEMI_ARCHIVE_HDR_LEN)) { return LDG_ERR_PROTO_EMIEMI_TRUNC; }

    ret = emiemi_bytes_rd(io, arch_hdr, LDG_EMIEMI_ARCHIVE_HDR_LEN);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    name_len = emiemi_archive_word_get(arch_hdr + LDG_EMIEMI_ARCHIVE_NAME_LEN_OFF);
    cksum_rd = emiemi_archive_dword_get(arch_hdr + LDG_EMIEMI_ARCHIVE_CKSUM_OFF);

    if (LDG_UNLIKELY(name_len == 0 || name_len > LDG_EMIEMI_ARCHIVE_NAME_MAX)) { return LDG_ERR_PROTO_EMIEMI_TRUNC; }

    if (LDG_UNLIKELY(payload_len < LDG_EMIEMI_ARCHIVE_HDR_LEN + name_len)) { return LDG_ERR_PROTO_EMIEMI_TRUNC; }

    data_len = payload_len - LDG_EMIEMI_ARCHIVE_HDR_LEN - name_len;

    if (LDG_UNLIKELY(buff_cap < data_len))
    {
        ret = emiemi_bytes_discard(io, name_len + data_len + LDG_EMIEMI_END_MARKER_LEN);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

        return LDG_ERR_PROTO_EMIEMI_BUFF_TOO_SMALL;
    }

    ret = emiemi_bytes_rd(io, (ldg_byte_t *)out->name, name_len);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    out->name[name_len] = LDG_STR_TERM;

    if (data_len > 0)
    {
        ret = emiemi_bytes_rd(io, buff, data_len);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
    }

    for (idx = 0; idx < LDG_EMIEMI_END_MARKER_LEN; idx++)
    {
        ret = io->rd_byte(io->ctx, &ch);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_PROTO_EMIEMI_IO_RD; }

        if (LDG_UNLIKELY(ch != end[idx])) { return LDG_ERR_PROTO_EMIEMI_BAD_MARKER; }
    }

    if (LDG_UNLIKELY(ldg_emiemi_fnv1a_compute(buff, data_len) != cksum_rd)) { return LDG_ERR_PROTO_EMIEMI_BAD_CKSUM; }

    out->data_len = data_len;
    out->cksum = cksum_rd;

    return LDG_ERR_AOK;
}

static void emiemi_wire_flush(emiemi_wire_t *wire)
{
    uint32_t ret = 0;

    if (wire->ret != LDG_ERR_AOK || !wire->io || wire->stage_len == 0) { return; }

    ret = wire->io->wr(wire->stage, wire->stage_len, wire->io->ctx);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { wire->ret = ret; }

    wire->stage_len = 0;
}

static void emiemi_wire_byte_xfer(emiemi_wire_t *wire, ldg_byte_t *val)
{
    if (wire->ret != LDG_ERR_AOK) { return; }

    if (wire->rd)
    {
        if (LDG_UNLIKELY(wire->pos >= wire->cap))
        {
            wire->ret = LDG_ERR_PROTO_EMIEMI_TRUNC;
            return;
        }

        *val = wire->src[wire->pos];
        wire->pos++;
        return;
    }

    if (wire->io)
    {
        wire->stage[wire->stage_len] = *val;
        wire->stage_len++;
        wire->pos++;
        if (wire->stage_len == EMIEMI_WIRE_STAGE_LEN) { emiemi_wire_flush(wire); }

        return;
    }

    if (LDG_UNLIKELY(wire->pos >= wire->cap))
    {
        wire->ret = LDG_ERR_PROTO_EMIEMI_BUFF_TOO_SMALL;
        return;
    }

    wire->dst[wire->pos] = *val;
    wire->pos++;
}

static void emiemi_wire_uint_xfer(emiemi_wire_t *wire, uint64_t *val, uint32_t width)
{
    uint64_t cum = 0;
    uint32_t idx = 0;
    ldg_byte_t byte = 0;

    for (idx = 0; idx < width; idx++)
    {
        byte = (ldg_byte_t)((*val >> (idx * LDG_BYTE_BITS)) & LDG_BYTE_MASK);
        emiemi_wire_byte_xfer(wire, &byte);
        cum |= (uint64_t)byte << (idx * LDG_BYTE_BITS);
    }

    if (wire->rd) { *val = cum; }
}

static void emiemi_wire_dword_xfer(emiemi_wire_t *wire, uint32_t *val)
{
    uint64_t qword = 0;

    qword = *val;
    emiemi_wire_uint_xfer(wire, &qword, sizeof(uint32_t));

    if (wire->rd) { *val = (uint32_t)qword; }
}

static void emiemi_wire_pudding_xfer(emiemi_wire_t *wire, uint32_t len)
{
    uint32_t idx = 0;

    for (idx = 0; idx < len; idx++)
    {
        ldg_byte_t byte = 0;

        emiemi_wire_byte_xfer(wire, &byte);
    }
}

static void emiemi_wire_txt_xfer(emiemi_wire_t *wire, char *txt, uint32_t len)
{
    uint32_t idx = 0;
    uint8_t ended = LDG_TRUTH_FALSE;

    for (idx = 0; idx < len; idx++)
    {
        ldg_byte_t blank = 0;

        if (!wire->rd && (ended || idx + LDG_STR_TERM_SIZE == len)) { emiemi_wire_byte_xfer(wire, &blank); }
        else { emiemi_wire_byte_xfer(wire, (ldg_byte_t *)&txt[idx]); }

        if (txt[idx] == LDG_STR_TERM) { ended = LDG_TRUTH_TRUE; }
    }

    if (wire->rd) { txt[len - LDG_STR_TERM_SIZE] = LDG_STR_TERM; }
}

static void emiemi_wire_tok_xfer(emiemi_wire_t *wire, const char *tok, uint32_t len)
{
    uint32_t idx = 0;
    ldg_byte_t byte = 0;

    for (idx = 0; idx < len; idx++)
    {
        byte = (ldg_byte_t)tok[idx];
        emiemi_wire_byte_xfer(wire, &byte);

        if (wire->rd && wire->ret == LDG_ERR_AOK && byte != (ldg_byte_t)tok[idx]) { wire->ret = LDG_ERR_INVALID; }
    }
}

static void emiemi_wire_rev_xfer(emiemi_wire_t *wire, uint32_t rev_supported, uint32_t *out)
{
    uint32_t rev = 0;

    rev = rev_supported;
    emiemi_wire_dword_xfer(wire, &rev);

    if (!wire->rd) { return; }

    *out = rev;

    if (wire->ret == LDG_ERR_AOK && rev != rev_supported) { wire->ret = LDG_ERR_UNSUPPORTED; }
}

static void emiemi_wire_cpu_xfer(emiemi_wire_t *wire, ldg_sys_machine_cpu_t *cpu)
{
    emiemi_wire_uint_xfer(wire, &cpu->feature, sizeof(uint64_t));
    emiemi_wire_uint_xfer(wire, &cpu->tsc_freq, sizeof(uint64_t));
    emiemi_wire_uint_xfer(wire, &cpu->cache_l1_width, sizeof(uint64_t));
    emiemi_wire_uint_xfer(wire, &cpu->cache_l2_width, sizeof(uint64_t));
    emiemi_wire_uint_xfer(wire, &cpu->cache_l3_width, sizeof(uint64_t));
    emiemi_wire_uint_xfer(wire, &cpu->cache_ln_width, sizeof(uint64_t));
    emiemi_wire_dword_xfer(wire, &cpu->logical_cunt);
    emiemi_wire_dword_xfer(wire, &cpu->core_cunt);
    emiemi_wire_dword_xfer(wire, &cpu->lineage);
    emiemi_wire_dword_xfer(wire, &cpu->model);
    emiemi_wire_dword_xfer(wire, &cpu->stepping);
    emiemi_wire_dword_xfer(wire, &cpu->arch);
    emiemi_wire_byte_xfer(wire, &cpu->tsc_invariant);
    emiemi_wire_byte_xfer(wire, &cpu->hypervisor);
    emiemi_wire_pudding_xfer(wire, sizeof(cpu->pudding));
    emiemi_wire_txt_xfer(wire, cpu->vendor, sizeof(cpu->vendor));
    emiemi_wire_txt_xfer(wire, cpu->brand, sizeof(cpu->brand));
    emiemi_wire_txt_xfer(wire, cpu->hypervisor_vendor, sizeof(cpu->hypervisor_vendor));
}

static void emiemi_wire_board_xfer(emiemi_wire_t *wire, ldg_sys_machine_board_t *board)
{
    emiemi_wire_dword_xfer(wire, &board->firmware_date);
    emiemi_wire_byte_xfer(wire, &board->pform_class);
    emiemi_wire_pudding_xfer(wire, sizeof(board->pudding));
    emiemi_wire_txt_xfer(wire, board->maker, sizeof(board->maker));
    emiemi_wire_txt_xfer(wire, board->model, sizeof(board->model));
    emiemi_wire_txt_xfer(wire, board->firmware_rev, sizeof(board->firmware_rev));
}

static void emiemi_wire_video_xfer(emiemi_wire_t *wire, ldg_sys_machine_video_t *video)
{
    emiemi_wire_uint_xfer(wire, &video->mem_size, sizeof(uint64_t));
    emiemi_wire_uint_xfer(wire, &video->fbo_addr, sizeof(uint64_t));
    emiemi_wire_dword_xfer(wire, &video->maker_id);
    emiemi_wire_dword_xfer(wire, &video->dev_id);
    emiemi_wire_dword_xfer(wire, &video->display_cunt);
    emiemi_wire_dword_xfer(wire, &video->display_width);
    emiemi_wire_dword_xfer(wire, &video->display_height);
    emiemi_wire_dword_xfer(wire, &video->mode);
    emiemi_wire_dword_xfer(wire, &video->mode_width);
    emiemi_wire_dword_xfer(wire, &video->mode_height);
    emiemi_wire_dword_xfer(wire, &video->mode_depth);
    emiemi_wire_dword_xfer(wire, &video->mode_pitch);
    emiemi_wire_txt_xfer(wire, video->maker, sizeof(video->maker));
    emiemi_wire_txt_xfer(wire, video->model, sizeof(video->model));
    emiemi_wire_txt_xfer(wire, video->driver, sizeof(video->driver));
    emiemi_wire_txt_xfer(wire, video->firmware_rev, sizeof(video->firmware_rev));
}

static void emiemi_wire_machine_xfer(emiemi_wire_t *wire, ldg_sys_machine_t *machine)
{
    emiemi_wire_dword_xfer(wire, &machine->rev);
    emiemi_wire_dword_xfer(wire, &machine->ptr_width);
    emiemi_wire_cpu_xfer(wire, &machine->cpu);
    emiemi_wire_uint_xfer(wire, &machine->mem.total, sizeof(uint64_t));
    emiemi_wire_uint_xfer(wire, &machine->mem.avail, sizeof(uint64_t));
    emiemi_wire_uint_xfer(wire, &machine->mem.page_size, sizeof(uint64_t));
    emiemi_wire_uint_xfer(wire, &machine->mem.page_huge_size, sizeof(uint64_t));
    emiemi_wire_dword_xfer(wire, &machine->layer.kind);
    emiemi_wire_byte_xfer(wire, &machine->layer.container);
    emiemi_wire_pudding_xfer(wire, sizeof(machine->layer.pudding));
    emiemi_wire_txt_xfer(wire, machine->layer.os_name, sizeof(machine->layer.os_name));
    emiemi_wire_txt_xfer(wire, machine->layer.kernel_release, sizeof(machine->layer.kernel_release));
    emiemi_wire_dword_xfer(wire, &machine->io.serial_cunt);
    emiemi_wire_dword_xfer(wire, &machine->io.hid_cunt);
    emiemi_wire_dword_xfer(wire, &machine->io.midi_in_cunt);
    emiemi_wire_dword_xfer(wire, &machine->io.midi_out_cunt);
    emiemi_wire_dword_xfer(wire, &machine->io.kb_cunt);
    emiemi_wire_dword_xfer(wire, &machine->io.net_interface_cunt);
    emiemi_wire_uint_xfer(wire, &machine->time.epoch, sizeof(uint64_t));
    emiemi_wire_uint_xfer(wire, &machine->time.monotonic, sizeof(uint64_t));
    emiemi_wire_uint_xfer(wire, &machine->time.uptime, sizeof(uint64_t));
    emiemi_wire_uint_xfer(wire, &machine->time.boot_epoch, sizeof(uint64_t));
    emiemi_wire_uint_xfer(wire, &machine->time.utc_offset, sizeof(uint64_t));
    emiemi_wire_board_xfer(wire, &machine->board);
    emiemi_wire_video_xfer(wire, &machine->video);
    emiemi_wire_dword_xfer(wire, &machine->firmware);
    emiemi_wire_dword_xfer(wire, &machine->pwr_src);
    emiemi_wire_dword_xfer(wire, &machine->byte_order);
    emiemi_wire_byte_xfer(wire, &machine->battery_lvl);
    emiemi_wire_byte_xfer(wire, &machine->elevated);
    emiemi_wire_pudding_xfer(wire, sizeof(machine->pudding));
    emiemi_wire_txt_xfer(wire, machine->hostname, sizeof(machine->hostname));
    emiemi_wire_txt_xfer(wire, machine->machine_id, sizeof(machine->machine_id));
}

static void emiemi_wire_ident_xfer(emiemi_wire_t *wire, ldg_emiemi_ident_t *ident)
{
    emiemi_wire_tok_xfer(wire, LDG_EMIEMI_IDENT_REQ, LDG_EMIEMI_IDENT_REQ_LEN);
    emiemi_wire_rev_xfer(wire, LDG_EMIEMI_IDENT_REV, &ident->rev);
    emiemi_wire_machine_xfer(wire, (ldg_sys_machine_t *)ident->machine);
}

static void emiemi_wire_fbo_xfer(emiemi_wire_t *wire, ldg_emiemi_fbo_t *fbo)
{
    emiemi_wire_tok_xfer(wire, LDG_EMIEMI_FBO_REQ, LDG_EMIEMI_FBO_REQ_LEN);
    emiemi_wire_rev_xfer(wire, LDG_EMIEMI_FBO_REV, &fbo->rev);
    emiemi_wire_dword_xfer(wire, &fbo->mode);
    emiemi_wire_dword_xfer(wire, &fbo->width);
    emiemi_wire_dword_xfer(wire, &fbo->height);
    emiemi_wire_dword_xfer(wire, &fbo->depth);
    emiemi_wire_dword_xfer(wire, &fbo->pitch);
    emiemi_wire_dword_xfer(wire, &fbo->size);
    emiemi_wire_uint_xfer(wire, &fbo->addr, sizeof(uint64_t));
}

static uint32_t emiemi_frame_open(ldg_emiemi_io_ctx_t *io, ldg_dword_t payload_len)
{
    ldg_byte_t hdr[LDG_EMIEMI_HDR_LEN] = LDG_ARR_ZERO_INIT;
    uint32_t ret = 0;

    ret = ldg_mem_cpy(hdr, LDG_EMIEMI_START_MARKER, LDG_EMIEMI_START_MARKER_LEN);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    emiemi_size_to_hex_convert(payload_len, hdr + LDG_EMIEMI_START_MARKER_LEN);
    hdr[LDG_EMIEMI_DELIM_OFF] = LDG_EMIEMI_DELIM;

    return io->wr(hdr, LDG_EMIEMI_HDR_LEN, io->ctx);
}

static uint32_t emiemi_frame_close(ldg_emiemi_io_ctx_t *io)
{
    const ldg_byte_t *end = 0x0;

    end = (const ldg_byte_t *)LDG_EMIEMI_END_MARKER;

    return io->wr(end, LDG_EMIEMI_END_MARKER_LEN, io->ctx);
}

LDG_EXPORT uint32_t ldg_emiemi_ident_encode(const ldg_emiemi_ident_t *ident, ldg_byte_t *out, ldg_dword_t cap, ldg_dword_t *out_len)
{
    emiemi_wire_t wire = LDG_STRUCT_ZERO_INIT;
    ldg_emiemi_ident_t cpy = LDG_STRUCT_ZERO_INIT;

    if (LDG_UNLIKELY(!ident || !out || !out_len)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_len = 0;

    if (LDG_UNLIKELY(!ident->machine)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(cap < LDG_EMIEMI_IDENT_SIZE)) { return LDG_ERR_PROTO_EMIEMI_BUFF_TOO_SMALL; }

    wire.dst = out;
    wire.cap = cap;
    cpy = *ident;

    emiemi_wire_ident_xfer(&wire, &cpy);
    if (LDG_UNLIKELY(wire.ret != LDG_ERR_AOK)) { return wire.ret; }

    if (LDG_UNLIKELY(wire.pos != LDG_EMIEMI_IDENT_SIZE)) { return LDG_ERR_INVALID; }

    *out_len = wire.pos;

    return LDG_ERR_AOK;
}

LDG_EXPORT uint32_t ldg_emiemi_ident_decode(const ldg_byte_t *payload, ldg_dword_t payload_len, ldg_emiemi_ident_t *out)
{
    emiemi_wire_t wire = LDG_STRUCT_ZERO_INIT;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!payload || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!out->machine)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_mem_zero(out->machine, sizeof(ldg_sys_machine_t));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(payload_len != LDG_EMIEMI_IDENT_SIZE)) { return LDG_ERR_PROTO_EMIEMI_BAD_SIZE; }

    wire.src = payload;
    wire.cap = payload_len;
    wire.rd = LDG_TRUTH_TRUE;

    emiemi_wire_ident_xfer(&wire, out);
    if (LDG_UNLIKELY(wire.ret != LDG_ERR_AOK)) { return wire.ret; }

    if (LDG_UNLIKELY(wire.pos != LDG_EMIEMI_IDENT_SIZE)) { return LDG_ERR_INVALID; }

    return LDG_ERR_AOK;
}

LDG_EXPORT uint32_t ldg_emiemi_ident_send(ldg_emiemi_io_ctx_t *io, const ldg_emiemi_ident_t *ident)
{
    emiemi_wire_t wire = LDG_STRUCT_ZERO_INIT;
    ldg_emiemi_ident_t cpy = LDG_STRUCT_ZERO_INIT;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!io || !ident)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!io->wr || !ident->machine)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = emiemi_frame_open(io, LDG_EMIEMI_IDENT_SIZE);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    wire.io = io;
    cpy = *ident;

    emiemi_wire_ident_xfer(&wire, &cpy);
    emiemi_wire_flush(&wire);
    if (LDG_UNLIKELY(wire.ret != LDG_ERR_AOK)) { return wire.ret; }

    if (LDG_UNLIKELY(wire.pos != LDG_EMIEMI_IDENT_SIZE)) { return LDG_ERR_INVALID; }

    return emiemi_frame_close(io);
}

LDG_EXPORT uint32_t ldg_emiemi_fbo_encode(const ldg_emiemi_fbo_t *fbo, ldg_byte_t *out, ldg_dword_t cap, ldg_dword_t *out_len)
{
    emiemi_wire_t wire = LDG_STRUCT_ZERO_INIT;
    ldg_emiemi_fbo_t cpy = LDG_STRUCT_ZERO_INIT;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!fbo || !out || !out_len)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_len = 0;

    if (LDG_UNLIKELY(!fbo->contents && fbo->size > 0)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(fbo->size > LDG_EMIEMI_FBO_CONTENTS_MAX)) { return LDG_ERR_PROTO_EMIEMI_BAD_SIZE; }

    if (LDG_UNLIKELY(cap < LDG_EMIEMI_FBO_HDR_SIZE + fbo->size)) { return LDG_ERR_PROTO_EMIEMI_BUFF_TOO_SMALL; }

    wire.dst = out;
    wire.cap = cap;
    cpy = *fbo;

    emiemi_wire_fbo_xfer(&wire, &cpy);
    if (LDG_UNLIKELY(wire.ret != LDG_ERR_AOK)) { return wire.ret; }

    if (fbo->size > 0)
    {
        ret = ldg_mem_cpy(out + wire.pos, fbo->contents, fbo->size);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
    }

    *out_len = wire.pos + fbo->size;

    return LDG_ERR_AOK;
}

LDG_EXPORT uint32_t ldg_emiemi_fbo_decode(const ldg_byte_t *payload, ldg_dword_t payload_len, ldg_emiemi_fbo_t *out)
{
    emiemi_wire_t wire = LDG_STRUCT_ZERO_INIT;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!payload || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_mem_zero(out, sizeof(ldg_emiemi_fbo_t));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(payload_len < LDG_EMIEMI_FBO_HDR_SIZE)) { return LDG_ERR_PROTO_EMIEMI_TRUNC; }

    wire.src = payload;
    wire.cap = LDG_EMIEMI_FBO_HDR_SIZE;
    wire.rd = LDG_TRUTH_TRUE;

    emiemi_wire_fbo_xfer(&wire, out);
    if (LDG_UNLIKELY(wire.ret != LDG_ERR_AOK)) { return wire.ret; }

    if (LDG_UNLIKELY(out->size != payload_len - LDG_EMIEMI_FBO_HDR_SIZE)) { return LDG_ERR_PROTO_EMIEMI_BAD_SIZE; }

    out->contents = payload + LDG_EMIEMI_FBO_HDR_SIZE;

    return LDG_ERR_AOK;
}

LDG_EXPORT uint32_t ldg_emiemi_fbo_send(ldg_emiemi_io_ctx_t *io, const ldg_emiemi_fbo_t *fbo)
{
    emiemi_wire_t wire = LDG_STRUCT_ZERO_INIT;
    ldg_emiemi_fbo_t cpy = LDG_STRUCT_ZERO_INIT;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!io || !fbo)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!io->wr)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!fbo->contents && fbo->size > 0)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(fbo->size > LDG_EMIEMI_FBO_CONTENTS_MAX)) { return LDG_ERR_PROTO_EMIEMI_BAD_SIZE; }

    ret = emiemi_frame_open(io, LDG_EMIEMI_FBO_HDR_SIZE + fbo->size);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    wire.io = io;
    cpy = *fbo;

    emiemi_wire_fbo_xfer(&wire, &cpy);
    emiemi_wire_flush(&wire);
    if (LDG_UNLIKELY(wire.ret != LDG_ERR_AOK)) { return wire.ret; }

    if (fbo->size > 0)
    {
        ret = io->wr(fbo->contents, fbo->size, io->ctx);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
    }

    return emiemi_frame_close(io);
}
