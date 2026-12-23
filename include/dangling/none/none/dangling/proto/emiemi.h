#ifndef LDG_PROTO_EMIEMI_H
#define LDG_PROTO_EMIEMI_H

#include <stdint.h>
#include <dangling/core/types.h>
#include <dangling/core/macros.h>

#define LDG_EMIEMI_START_MARKER "<<EMIEMI>"
#define LDG_EMIEMI_END_MARKER "<<EMIEMI>>"
#define LDG_EMIEMI_START_MARKER_LEN 9
#define LDG_EMIEMI_END_MARKER_LEN 10
#define LDG_EMIEMI_SIZE_FIELD_LEN 6
#define LDG_EMIEMI_DELIM '>'
#define LDG_EMIEMI_HDR_LEN 16
#define LDG_EMIEMI_DELIM_OFF (LDG_EMIEMI_HDR_LEN - 1)
#define LDG_EMIEMI_OVERHEAD 26
#define LDG_EMIEMI_MAX_PAYLOAD 0xFFFFFF

#define LDG_EMIEMI_FNV1A_OFFSET 2166136261U
#define LDG_EMIEMI_FNV1A_PRIME 16777619U

#define LDG_EMIEMI_ARCHIVE_HDR_LEN 8
#define LDG_EMIEMI_ARCHIVE_NAME_MAX 255
#define LDG_EMIEMI_ARCHIVE_DATA_MAX (LDG_EMIEMI_MAX_PAYLOAD - LDG_EMIEMI_ARCHIVE_HDR_LEN - LDG_EMIEMI_ARCHIVE_NAME_MAX)

#define LDG_EMIEMI_IDENT_REQ "IDENT"
#define LDG_EMIEMI_IDENT_REQ_LEN 5
#define LDG_EMIEMI_IDENT_REV 1U
#define LDG_EMIEMI_REV_SIZE 4U
#define LDG_EMIEMI_IDENT_MACHINE_SIZE 3856U
#define LDG_EMIEMI_IDENT_SIZE (LDG_EMIEMI_IDENT_REQ_LEN + LDG_EMIEMI_REV_SIZE + LDG_EMIEMI_IDENT_MACHINE_SIZE)

#define LDG_EMIEMI_FBO_REQ "RETFBO"
#define LDG_EMIEMI_FBO_REQ_LEN 6
#define LDG_EMIEMI_FBO_REV 1U
#define LDG_EMIEMI_FBO_FIELD_SIZE 36U
#define LDG_EMIEMI_FBO_HDR_SIZE (LDG_EMIEMI_FBO_REQ_LEN + LDG_EMIEMI_FBO_FIELD_SIZE)
#define LDG_EMIEMI_FBO_CONTENTS_MAX (LDG_EMIEMI_MAX_PAYLOAD - LDG_EMIEMI_FBO_HDR_SIZE)

typedef uint32_t (*ldg_emiemi_rd_byte_cb_t)(void *ctx, uint8_t *out);
typedef uint32_t (*ldg_emiemi_wr_cb_t)(const ldg_byte_t *data, ldg_dword_t len, void *ctx);

typedef struct ldg_emiemi_io_ctx
{
    ldg_emiemi_rd_byte_cb_t rd_byte;
    ldg_emiemi_wr_cb_t wr;
    void *ctx;
} ldg_emiemi_io_ctx_t;

static inline ldg_dword_t ldg_emiemi_encoded_size_get(ldg_dword_t payload_len)
{
    ldg_dword_t total = 0;

    total = LDG_EMIEMI_OVERHEAD + payload_len;
    if (LDG_UNLIKELY(total < payload_len)) { return 0; }

    return total;
}

LDG_EXPORT uint32_t ldg_emiemi_hdr_recv(ldg_emiemi_io_ctx_t *io, ldg_dword_t *payload_len);
LDG_EXPORT uint32_t ldg_emiemi_payload_recv(ldg_emiemi_io_ctx_t *io, ldg_byte_t *buff, ldg_dword_t buff_len, ldg_dword_t payload_len, ldg_dword_t *cksum);
LDG_EXPORT uint32_t ldg_emiemi_recv(ldg_emiemi_io_ctx_t *io, ldg_byte_t *buff, ldg_dword_t buff_len, ldg_dword_t *payload_len, ldg_dword_t *cksum);
LDG_EXPORT uint32_t ldg_emiemi_send(ldg_emiemi_io_ctx_t *io, const ldg_byte_t *payload, ldg_dword_t payload_len, ldg_dword_t *cksum);

LDG_EXPORT uint32_t ldg_emiemi_encode(const ldg_byte_t *payload, ldg_dword_t payload_len, ldg_byte_t *out, ldg_dword_t out_len, ldg_dword_t *cksum);
LDG_EXPORT uint32_t ldg_emiemi_decode(const ldg_byte_t *frame, ldg_dword_t frame_len, const ldg_byte_t **payload, ldg_dword_t *payload_len, ldg_dword_t *cksum);

LDG_EXPORT ldg_dword_t ldg_emiemi_fnv1a_compute(const ldg_byte_t *data, ldg_dword_t len);

typedef struct ldg_emiemi_archive_member
{
    ldg_dword_t data_len;
    ldg_dword_t cksum;
    char name[LDG_EMIEMI_ARCHIVE_NAME_MAX + LDG_STR_TERM_SIZE];
} ldg_emiemi_archive_member_t;

LDG_EXPORT uint32_t ldg_emiemi_archive_member_add(ldg_emiemi_io_ctx_t *io, const char *name, const ldg_byte_t *data, ldg_dword_t len);
LDG_EXPORT uint32_t ldg_emiemi_archive_member_get(ldg_emiemi_io_ctx_t *io, ldg_emiemi_archive_member_t *out, ldg_byte_t *buff, ldg_dword_t buff_cap);

typedef struct ldg_emiemi_ident
{
    uint32_t rev;
    uint32_t pudding;
    void *machine;
} ldg_emiemi_ident_t;

typedef struct ldg_emiemi_fbo
{
    uint64_t addr;
    uint32_t rev;
    uint32_t mode;
    uint32_t width;
    uint32_t height;
    uint32_t depth;
    uint32_t pitch;
    ldg_dword_t size;
    uint8_t pudding[4];
    const ldg_byte_t *contents;
} ldg_emiemi_fbo_t;

LDG_EXPORT uint32_t ldg_emiemi_ident_encode(const ldg_emiemi_ident_t *ident, ldg_byte_t *out, ldg_dword_t cap, ldg_dword_t *out_len);
LDG_EXPORT uint32_t ldg_emiemi_ident_decode(const ldg_byte_t *payload, ldg_dword_t payload_len, ldg_emiemi_ident_t *out);
LDG_EXPORT uint32_t ldg_emiemi_ident_send(ldg_emiemi_io_ctx_t *io, const ldg_emiemi_ident_t *ident);
LDG_EXPORT uint32_t ldg_emiemi_fbo_encode(const ldg_emiemi_fbo_t *fbo, ldg_byte_t *out, ldg_dword_t cap, ldg_dword_t *out_len);
LDG_EXPORT uint32_t ldg_emiemi_fbo_decode(const ldg_byte_t *payload, ldg_dword_t payload_len, ldg_emiemi_fbo_t *out);
LDG_EXPORT uint32_t ldg_emiemi_fbo_send(ldg_emiemi_io_ctx_t *io, const ldg_emiemi_fbo_t *fbo);

#endif
