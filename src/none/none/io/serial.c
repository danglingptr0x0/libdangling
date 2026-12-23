#include <stdint.h>

#include <dangling/io/serial.h>
#include <dangling/proto/emiemi.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>

static uint32_t serial_emiemi_wr_cb(const ldg_byte_t *data, ldg_dword_t len, void *ctx)
{
    ldg_io_serial_t *port = (ldg_io_serial_t *)ctx;
    uint64_t done = 0;
    uint64_t sent = 0;
    uint32_t ret = 0;

    while (done < len)
    {
        ret = ldg_io_serial_wr(port, data + done, len - done, &sent);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

        if (LDG_UNLIKELY(sent == 0)) { return LDG_ERR_IO_WR; }

        done += sent;
    }

    return LDG_ERR_AOK;
}

static uint32_t serial_emiemi_io_init(ldg_io_serial_t *port, ldg_emiemi_io_ctx_t *out)
{
    if (LDG_UNLIKELY(port->handle == LDG_IO_SERIAL_HANDLE_NONE)) { return LDG_ERR_CLOSED; }

    out->rd_byte = 0x0;
    out->wr = serial_emiemi_wr_cb;
    out->ctx = port;

    return LDG_ERR_AOK;
}

uint32_t ldg_io_serial_emiemi_ident_req(ldg_io_serial_t *port)
{
    ldg_emiemi_io_ctx_t io = LDG_STRUCT_ZERO_INIT;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!port)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = serial_emiemi_io_init(port, &io);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    return ldg_emiemi_send(&io, (const ldg_byte_t *)LDG_EMIEMI_IDENT_REQ, LDG_EMIEMI_IDENT_REQ_LEN, 0x0);
}

uint32_t ldg_io_serial_emiemi_fbo_req(ldg_io_serial_t *port)
{
    ldg_emiemi_io_ctx_t io = LDG_STRUCT_ZERO_INIT;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!port)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = serial_emiemi_io_init(port, &io);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    return ldg_emiemi_send(&io, (const ldg_byte_t *)LDG_EMIEMI_FBO_REQ, LDG_EMIEMI_FBO_REQ_LEN, 0x0);
}

uint32_t ldg_io_serial_emiemi_ident_reply(ldg_io_serial_t *port, const ldg_emiemi_ident_t *ident)
{
    ldg_emiemi_io_ctx_t io = LDG_STRUCT_ZERO_INIT;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!port || !ident)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = serial_emiemi_io_init(port, &io);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    return ldg_emiemi_ident_send(&io, ident);
}

uint32_t ldg_io_serial_emiemi_fbo_reply(ldg_io_serial_t *port, const ldg_emiemi_fbo_t *fbo)
{
    ldg_emiemi_io_ctx_t io = LDG_STRUCT_ZERO_INIT;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!port || !fbo)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = serial_emiemi_io_init(port, &io);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    return ldg_emiemi_fbo_send(&io, fbo);
}
