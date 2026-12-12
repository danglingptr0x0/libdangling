#ifndef LDG_IO_IPC_H
#define LDG_IO_IPC_H

#include <stdint.h>
#include <dangling/core/macros.h>
#include <dangling/core/types.h>

#define LDG_IO_IPC_NAME_MAX 96
#define LDG_IO_IPC_HANDLE_NONE UINT64_MAX
#define LDG_IO_IPC_TIMEOUT_NONE UINT64_MAX
#define LDG_IO_IPC_POLL_MAX 64

typedef struct ldg_io_ipc_proc_info
{
    uint32_t uid;
    uint32_t gid;
    uint32_t pid;
    uint8_t pudding[4];
} ldg_io_ipc_proc_info_t;

typedef struct ldg_io_ipc
{
    uint64_t handle;
    char name[LDG_IO_IPC_NAME_MAX];
    uint8_t listening;
    uint8_t live;
    uint8_t cancelled;
    uint8_t pudding[5];
} ldg_io_ipc_t;

typedef struct ldg_io_ipc_name
{
    char text[LDG_IO_IPC_NAME_MAX];
} ldg_io_ipc_name_t;

/* Linux binds an abstract AF_UNIX address consisting of a zero byte followed by the name bytes. */
/* The kernel releases the address when the last reference to the bound socket closes. There is no socket file, file mode, or stale path to replace. */
LDG_EXPORT uint32_t ldg_io_ipc_listen(const char *name, ldg_io_ipc_t *out);
LDG_EXPORT uint32_t ldg_io_ipc_accept(ldg_io_ipc_t *listener, ldg_io_ipc_t *out);
LDG_EXPORT uint32_t ldg_io_ipc_connect(const char *name, ldg_io_ipc_t *out);
/* Windows supplies the pipe client or server PID and sets uid and gid to UINT32_MAX. uid_eq_is compares user SIDs there. */
LDG_EXPORT uint32_t ldg_io_ipc_proc_info_get(const ldg_io_ipc_t *ipc, ldg_io_ipc_proc_info_t *out);
LDG_EXPORT uint8_t ldg_io_ipc_uid_eq_is(const ldg_io_ipc_t *ipc);
/* A zero timeout polls once. A pending accept, readable data, or a hangup sets ready for that endpoint. */
LDG_EXPORT uint32_t ldg_io_ipc_poll(const ldg_io_ipc_t *ipc, uint32_t cunt, uint64_t timeout, uint8_t *ready);
LDG_EXPORT uint32_t ldg_io_ipc_peek(ldg_io_ipc_t *ipc, uint64_t *out_avail);
LDG_EXPORT uint32_t ldg_io_ipc_rd(ldg_io_ipc_t *ipc, ldg_byte_t *dst, uint64_t cap, uint64_t *out_got);
LDG_EXPORT uint32_t ldg_io_ipc_wr(ldg_io_ipc_t *ipc, const ldg_byte_t *src, uint64_t len, uint64_t *out_sent);
LDG_EXPORT uint32_t ldg_io_ipc_close(ldg_io_ipc_t *ipc);
LDG_EXPORT uint32_t ldg_io_ipc_accept_timed(ldg_io_ipc_t *listener, uint64_t timeout_ms, ldg_io_ipc_t *out);
LDG_EXPORT uint32_t ldg_io_ipc_accept_cancel(ldg_io_ipc_t *listener);
LDG_EXPORT uint32_t ldg_io_ipc_rd_timed(ldg_io_ipc_t *ipc, ldg_byte_t *dst, uint64_t cap, uint64_t timeout_ms, uint64_t *out_got);
LDG_EXPORT uint32_t ldg_io_ipc_list(const char *prefix, ldg_io_ipc_name_t *out, uint64_t cap, uint64_t *out_cunt);

#endif
