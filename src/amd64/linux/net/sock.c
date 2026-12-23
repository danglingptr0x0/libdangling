#include <stdint.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/uio.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <errno.h>

#include <dangling/net/sock.h>
#include <dangling/str/str.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/core/types.h>
#include <dangling/time/time.h>

#define LDG_NET_SOCK_FD_INVALID (-1)
#define LDG_NET_SOCK_FLAG_NONE 0
#define LDG_NET_SOCK_STEP 1
#define LDG_NET_SOCK_PORT_DIGIT_MAX 6
#define LDG_NET_SOCK_POLL_FD_CUNT 1
#define LDG_NET_SOCK_REST_NONE 0
#define LDG_NET_SOCK_LINGER_ON 1
#define LDG_NET_SOCK_LINGER_SPAN_NONE 0
#define LDG_NET_SOCK_DRAIN_CAP 512
#define LDG_NET_SOCK_OPT_ON 1
#define LDG_NET_SOCK_SPAN_NONE 0
#define LDG_NET_SOCK_PORT_ANY 0
#define LDG_NET_SOCK_IOV_CUNT 1
#define LDG_NET_SOCK_DATAGRAM_MAX 65507
#define LDG_NET_SOCK_POLL_NONE 0

static void sock_port_str_set(uint16_t port, char *out)
{
    char digit[LDG_NET_SOCK_PORT_DIGIT_MAX] = LDG_ARR_ZERO_INIT;
    uint32_t cunt = 0;
    uint32_t pos = 0;
    uint32_t val = port;

    if (val == 0)
    {
        out[0] = LDG_ASCII_DIGIT_ZERO;
        out[LDG_NET_SOCK_STEP] = LDG_STR_TERM;
        return;
    }

    while (val > 0)
    {
        digit[cunt] = (char)(LDG_ASCII_DIGIT_ZERO + (val % LDG_BASE_DEC));
        val /= LDG_BASE_DEC;
        cunt++;
    }

    while (cunt > 0)
    {
        cunt--;
        out[pos] = digit[cunt];
        pos++;
    }

    out[pos] = LDG_STR_TERM;
}

static uint32_t sock_errno_map(int32_t code, uint32_t fallback)
{
    if (code == ECONNREFUSED) { return LDG_ERR_NET_REFUSED; }

    if (code == ENETUNREACH || code == EHOSTUNREACH || code == ENETDOWN) { return LDG_ERR_NET_UNREACHABLE; }

    if (code == ECONNRESET || code == EPIPE || code == ECONNABORTED) { return LDG_ERR_NET_RST; }

    if (code == ETIMEDOUT) { return LDG_ERR_NET_TIMEOUT; }

    return fallback;
}

static void sock_out_clear(ldg_net_sock_t *out)
{
    out->handle = LDG_NET_SOCK_HANDLE_NONE;
    out->wr_total = 0;
    out->rd_total = 0;
    out->live = LDG_TRUTH_FALSE;
    out->listening = LDG_TRUTH_FALSE;
    out->datagram = LDG_TRUTH_FALSE;
    out->pending = LDG_TRUTH_FALSE;
    out->wr_closed = LDG_TRUTH_FALSE;
}

static uint32_t sock_fd_drop(int32_t fd, uint32_t ret)
{
    if (close(fd) != 0 && ret == LDG_ERR_AOK) { return LDG_ERR_IO_CLOSE; }

    return ret;
}

static void sock_peer_set(uint32_t addr, uint16_t port, struct sockaddr_in *out)
{
    out->sin_family = AF_INET;
    out->sin_port = htons(port);
    out->sin_addr.s_addr = htonl(addr);
}

static uint8_t sock_non_blocking_set(int32_t fd)
{
    int32_t flags = 0;

    flags = (int32_t)fcntl(fd, F_GETFL);

    if (flags < 0) { return LDG_TRUTH_FALSE; }

    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) { return LDG_TRUTH_FALSE; }

    return LDG_TRUTH_TRUE;
}

static uint32_t sock_connect_wait(int32_t fd, uint64_t timeout)
{
    struct pollfd pfd = LDG_STRUCT_ZERO_INIT;
    socklen_t opt_len = 0;
    int32_t ready = 0;
    int32_t pending = 0;
    int32_t span = 0;

    pfd.fd = fd;
    pfd.events = POLLOUT;

    if (timeout > INT32_MAX) { timeout = INT32_MAX; }

    span = (int32_t)timeout;
    ready = (int32_t)poll(&pfd, LDG_NET_SOCK_POLL_FD_CUNT, span);

    if (ready == 0) { return LDG_ERR_NET_TIMEOUT; }

    if (ready < 0) { return LDG_ERR_NET_CONN; }

    opt_len = (socklen_t)sizeof(pending);

    if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &pending, &opt_len) < 0) { return LDG_ERR_NET_CONN; }

    if (pending != 0) { return sock_errno_map(pending, LDG_ERR_NET_CONN); }

    return LDG_ERR_AOK;
}

static uint32_t sock_node_connect(const struct addrinfo *node, uint64_t timeout, uint64_t *out_handle)
{
    int32_t fd = LDG_NET_SOCK_FD_INVALID;
    int32_t no_delay = LDG_NET_SOCK_STEP;
    uint32_t ret = 0;

    fd = (int32_t)socket(node->ai_family, node->ai_socktype, node->ai_protocol);

    if (fd < 0) { return LDG_ERR_NET_CONN; }

    if (sock_non_blocking_set(fd) != LDG_TRUTH_TRUE)
    {
        close(fd);
        return LDG_ERR_NET_CONN;
    }

    if (setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &no_delay, (socklen_t)sizeof(no_delay)) < 0)
    {
        close(fd);
        return LDG_ERR_NET_CONN;
    }

    if (connect(fd, node->ai_addr, node->ai_addrlen) == 0)
    {
        *out_handle = (uint64_t)fd;
        return LDG_ERR_AOK;
    }

    if (errno != EINPROGRESS)
    {
        ret = sock_errno_map((int32_t)errno, LDG_ERR_NET_CONN);
        close(fd);
        return ret;
    }

    ret = sock_connect_wait(fd, timeout);

    if (ret != LDG_ERR_AOK)
    {
        close(fd);
        return ret;
    }

    *out_handle = (uint64_t)fd;

    return LDG_ERR_AOK;
}

static uint32_t sock_rest_get(uint64_t start, uint64_t timeout, int32_t *out)
{
    uint64_t now = 0;
    uint64_t spent = 0;
    uint64_t rest = 0;
    uint32_t ret = 0;

    *out = LDG_NET_SOCK_REST_NONE;

    ret = ldg_time_monotonic_get(&now);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (now > start) { spent = now - start; }

    if (spent >= timeout) { return LDG_ERR_AOK; }

    rest = timeout - spent;
    if (rest > INT32_MAX) { rest = INT32_MAX; }

    *out = (int32_t)rest;

    return LDG_ERR_AOK;
}

static uint32_t sock_ready_wait(int32_t fd, int16_t events, uint64_t start, uint64_t timeout, uint32_t fallback)
{
    struct pollfd pfd = LDG_STRUCT_ZERO_INIT;
    int32_t rest = 0;
    int32_t ready = 0;
    uint32_t ret = 0;

    ret = sock_rest_get(start, timeout, &rest);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (rest == LDG_NET_SOCK_REST_NONE) { return LDG_ERR_TIMEOUT; }

    pfd.fd = fd;
    pfd.events = events;

    ready = (int32_t)poll(&pfd, LDG_NET_SOCK_POLL_FD_CUNT, rest);

    if (ready > 0) { return LDG_ERR_AOK; }

    if (ready == 0) { return LDG_ERR_TIMEOUT; }

    if (errno == EINTR) { return LDG_ERR_AOK; }

    return fallback;
}

static uint32_t sock_handle_release(ldg_net_sock_t *sock, uint8_t rst, uint32_t ret)
{
    struct linger hold = LDG_STRUCT_ZERO_INIT;

    if (rst == LDG_TRUTH_TRUE)
    {
        hold.l_onoff = LDG_NET_SOCK_LINGER_ON;
        hold.l_linger = LDG_NET_SOCK_LINGER_SPAN_NONE;
        if (setsockopt((int32_t)sock->handle, SOL_SOCKET, SO_LINGER, &hold, (socklen_t)sizeof(hold)) != 0 && ret == LDG_ERR_AOK) { ret = LDG_ERR_NET_CONN; }
    }

    if (close((int32_t)sock->handle) != 0 && ret == LDG_ERR_AOK) { ret = LDG_ERR_IO_CLOSE; }

    sock->handle = LDG_NET_SOCK_HANDLE_NONE;
    sock->live = LDG_TRUTH_FALSE;
    sock->datagram = LDG_TRUTH_FALSE;
    sock->pending = LDG_TRUTH_FALSE;
    sock->wr_closed = LDG_TRUTH_FALSE;

    return ret;
}

uint32_t ldg_net_sock_init(void)
{
    return LDG_ERR_AOK;
}

uint32_t ldg_net_sock_shutdown(void)
{
    return LDG_ERR_AOK;
}

uint32_t ldg_net_sock_open(const char *host, uint16_t port, uint64_t timeout, ldg_net_sock_t *out)
{
    struct addrinfo hint = LDG_STRUCT_ZERO_INIT;
    struct addrinfo *list = 0x0;
    struct addrinfo *node = 0x0;
    char port_str[LDG_NET_SOCK_PORT_STR_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t handle = LDG_NET_SOCK_HANDLE_NONE;
    uint32_t ret = LDG_ERR_NET_CONN;

    if (LDG_UNLIKELY(!host || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    sock_out_clear(out);

    sock_port_str_set(port, port_str);

    hint.ai_family = AF_UNSPEC;
    hint.ai_socktype = SOCK_STREAM;
    hint.ai_protocol = IPPROTO_TCP;

    if (getaddrinfo(host, port_str, &hint, &list) != 0) { return LDG_ERR_NET_DNS; }

    if (LDG_UNLIKELY(!list)) { return LDG_ERR_NET_DNS; }

    for (node = list; node != 0x0; node = node->ai_next)
    {
        ret = sock_node_connect(node, timeout, &handle);

        if (ret == LDG_ERR_AOK) { break; }
    }

    freeaddrinfo(list);

    if (ret != LDG_ERR_AOK) { return ret; }

    out->handle = handle;
    out->live = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

uint32_t ldg_net_sock_close(ldg_net_sock_t *sock, uint64_t timeout)
{
    ldg_byte_t drain[LDG_NET_SOCK_DRAIN_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t start = 0;
    int64_t xfer = 0;
    int32_t rest = 0;
    int32_t code = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!sock)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (sock->handle == LDG_NET_SOCK_HANDLE_NONE) { return LDG_ERR_NOT_INIT; }

    if (sock->listening == LDG_TRUTH_TRUE || sock->datagram == LDG_TRUTH_TRUE || sock->pending == LDG_TRUTH_TRUE)
    {
        sock->listening = LDG_TRUTH_FALSE;
        return sock_handle_release(sock, LDG_TRUTH_FALSE, LDG_ERR_AOK);
    }

    ret = ldg_time_monotonic_get(&start);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return sock_handle_release(sock, LDG_TRUTH_TRUE, ret); }

    if (sock->wr_closed != LDG_TRUTH_TRUE && shutdown((int32_t)sock->handle, SHUT_WR) != 0)
    {
        code = (int32_t)errno;

        if (code == ENOTCONN) { return sock_handle_release(sock, LDG_TRUTH_FALSE, LDG_ERR_AOK); }

        return sock_handle_release(sock, LDG_TRUTH_TRUE, sock_errno_map(code, LDG_ERR_NET_CONN));
    }

    while (ret == LDG_ERR_AOK)
    {
        xfer = (int64_t)recv((int32_t)sock->handle, drain, sizeof(drain), LDG_NET_SOCK_FLAG_NONE);

        if (xfer == 0) { return sock_handle_release(sock, LDG_TRUTH_FALSE, LDG_ERR_AOK); }

        if (xfer > 0)
        {
            ret = sock_rest_get(start, timeout, &rest);
            if (ret == LDG_ERR_AOK && rest == LDG_NET_SOCK_REST_NONE) { ret = LDG_ERR_TIMEOUT; }

            continue;
        }

        code = (int32_t)errno;

        if (code != EAGAIN && code != EWOULDBLOCK && code != EINTR) { return sock_handle_release(sock, LDG_TRUTH_TRUE, sock_errno_map(code, LDG_ERR_NET_RECV)); }

        ret = sock_ready_wait((int32_t)sock->handle, (int16_t)POLLIN, start, timeout, LDG_ERR_NET_RECV);
    }

    return sock_handle_release(sock, LDG_TRUTH_TRUE, ret);
}

uint32_t ldg_net_sock_wr(ldg_net_sock_t *sock, const ldg_byte_t *src, uint64_t len, uint64_t timeout, uint64_t *out)
{
    uint64_t start = 0;
    int64_t xfer = 0;
    int32_t code = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!sock || !src || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;

    if (LDG_UNLIKELY(sock->handle == LDG_NET_SOCK_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(sock->datagram == LDG_TRUTH_TRUE || sock->listening == LDG_TRUTH_TRUE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (sock->pending == LDG_TRUTH_TRUE) { return LDG_ERR_AGAIN; }

    if (sock->wr_closed == LDG_TRUTH_TRUE) { return LDG_ERR_CLOSED; }

    ret = ldg_time_monotonic_get(&start);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    while (*out < len)
    {
        xfer = (int64_t)send((int32_t)sock->handle, src + *out, len - *out, MSG_NOSIGNAL);

        if (xfer >= 0)
        {
            *out += (uint64_t)xfer;
            sock->wr_total += (uint64_t)xfer;
            continue;
        }

        code = (int32_t)errno;

        if (code == ECONNRESET || code == EPIPE || code == ECONNABORTED)
        {
            sock->live = LDG_TRUTH_FALSE;
            return LDG_ERR_NET_RST;
        }

        if (code != EAGAIN && code != EWOULDBLOCK && code != EINTR) { return sock_errno_map(code, LDG_ERR_NET_SEND); }

        ret = sock_ready_wait((int32_t)sock->handle, (int16_t)POLLOUT, start, timeout, LDG_ERR_NET_SEND);

        if (ret == LDG_ERR_TIMEOUT && timeout == LDG_NET_SOCK_SPAN_NONE) { return (*out > 0) ? LDG_ERR_AOK : LDG_ERR_WOULD_BLOCK; }

        if (ret != LDG_ERR_AOK) { return ret; }
    }

    return LDG_ERR_AOK;
}

uint32_t ldg_net_sock_rd(ldg_net_sock_t *sock, ldg_byte_t *dst, uint64_t cap, uint64_t timeout, uint64_t *out)
{
    uint64_t start = 0;
    int64_t xfer = 0;
    int32_t code = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!sock || !dst || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;

    if (LDG_UNLIKELY(sock->handle == LDG_NET_SOCK_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(sock->datagram == LDG_TRUTH_TRUE || sock->listening == LDG_TRUTH_TRUE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (sock->pending == LDG_TRUTH_TRUE) { return LDG_ERR_AGAIN; }

    if (cap == 0) { return LDG_ERR_AOK; }

    ret = ldg_time_monotonic_get(&start);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    while (ret == LDG_ERR_AOK)
    {
        xfer = (int64_t)recv((int32_t)sock->handle, dst, cap, LDG_NET_SOCK_FLAG_NONE);

        if (xfer > 0)
        {
            *out = (uint64_t)xfer;
            sock->rd_total += (uint64_t)xfer;
            return LDG_ERR_AOK;
        }

        if (xfer == 0)
        {
            sock->live = LDG_TRUTH_FALSE;
            return LDG_ERR_CLOSED;
        }

        code = (int32_t)errno;

        if (code == ECONNRESET || code == ECONNABORTED)
        {
            sock->live = LDG_TRUTH_FALSE;
            return LDG_ERR_NET_RST;
        }

        if (code != EAGAIN && code != EWOULDBLOCK && code != EINTR) { return sock_errno_map(code, LDG_ERR_NET_RECV); }

        ret = sock_ready_wait((int32_t)sock->handle, (int16_t)POLLIN, start, timeout, LDG_ERR_NET_RECV);
    }

    if (ret == LDG_ERR_TIMEOUT && timeout == LDG_NET_SOCK_SPAN_NONE) { return LDG_ERR_WOULD_BLOCK; }

    return ret;
}

uint8_t ldg_net_sock_live_is(const ldg_net_sock_t *sock)
{
    if (LDG_UNLIKELY(!sock)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (sock->handle == LDG_NET_SOCK_HANDLE_NONE) { return LDG_TRUTH_FALSE; }

    return (sock->live == LDG_TRUTH_TRUE) ? LDG_TRUTH_TRUE : LDG_TRUTH_FALSE;
}

static uint32_t sock_node_listen(const struct addrinfo *node, uint64_t *out_handle)
{
    int32_t fd = LDG_NET_SOCK_FD_INVALID;
    int32_t opt_on = LDG_NET_SOCK_OPT_ON;
    int32_t code = 0;

    fd = (int32_t)socket(node->ai_family, node->ai_socktype, node->ai_protocol);

    if (fd < 0) { return LDG_ERR_NET_CONN; }

    if (sock_non_blocking_set(fd) != LDG_TRUTH_TRUE)
    {
        close(fd);
        return LDG_ERR_NET_CONN;
    }

    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt_on, (socklen_t)sizeof(opt_on)) < 0)
    {
        close(fd);
        return LDG_ERR_NET_CONN;
    }

    if (node->ai_family == AF_INET6 && setsockopt(fd, IPPROTO_IPV6, IPV6_V6ONLY, &opt_on, (socklen_t)sizeof(opt_on)) < 0)
    {
        close(fd);
        return LDG_ERR_NET_CONN;
    }

    if (bind(fd, node->ai_addr, node->ai_addrlen) != 0 || listen(fd, SOMAXCONN) != 0)
    {
        code = (int32_t)errno;
        close(fd);

        if (code == EADDRINUSE) { return LDG_ERR_BUSY; }

        if (code == EACCES) { return LDG_ERR_DENIED; }

        return sock_errno_map(code, LDG_ERR_NET_CONN);
    }

    *out_handle = (uint64_t)fd;

    return LDG_ERR_AOK;
}

uint32_t ldg_net_sock_listen(const char *addr, uint16_t port, ldg_net_sock_t *out)
{
    struct addrinfo hint = LDG_STRUCT_ZERO_INIT;
    struct addrinfo *list = 0x0;
    struct addrinfo *node = 0x0;
    char port_str[LDG_NET_SOCK_PORT_STR_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t handle = LDG_NET_SOCK_HANDLE_NONE;
    uint32_t ret = LDG_ERR_NET_CONN;

    if (LDG_UNLIKELY(!addr || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    sock_out_clear(out);

    sock_port_str_set(port, port_str);

    hint.ai_family = AF_UNSPEC;
    hint.ai_socktype = SOCK_STREAM;
    hint.ai_protocol = IPPROTO_TCP;
    hint.ai_flags = AI_PASSIVE;

    if (getaddrinfo(addr, port_str, &hint, &list) != 0) { return LDG_ERR_NET_DNS; }

    if (LDG_UNLIKELY(!list)) { return LDG_ERR_NET_DNS; }

    for (node = list; node != 0x0; node = node->ai_next)
    {
        ret = sock_node_listen(node, &handle);

        if (ret == LDG_ERR_AOK) { break; }
    }

    freeaddrinfo(list);

    if (ret != LDG_ERR_AOK) { return ret; }

    out->handle = handle;
    out->live = LDG_TRUTH_TRUE;
    out->listening = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

uint32_t ldg_net_sock_accept(ldg_net_sock_t *listener, uint64_t timeout, ldg_net_sock_t *out)
{
    uint64_t start = 0;
    int32_t fd = LDG_NET_SOCK_FD_INVALID;
    int32_t no_delay = LDG_NET_SOCK_OPT_ON;
    int32_t code = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!listener || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    sock_out_clear(out);

    if (LDG_UNLIKELY(listener->handle == LDG_NET_SOCK_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(listener->listening != LDG_TRUTH_TRUE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    ret = ldg_time_monotonic_get(&start);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    while (ret == LDG_ERR_AOK)
    {
        fd = (int32_t)accept((int32_t)listener->handle, 0x0, 0x0);

        if (fd >= 0)
        {
            if (sock_non_blocking_set(fd) != LDG_TRUTH_TRUE || setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &no_delay, (socklen_t)sizeof(no_delay)) < 0)
            {
                close(fd);
                return LDG_ERR_NET_CONN;
            }

            out->handle = (uint64_t)fd;
            out->live = LDG_TRUTH_TRUE;

            return LDG_ERR_AOK;
        }

        code = (int32_t)errno;

        if (code != EAGAIN && code != EWOULDBLOCK && code != EINTR && code != ECONNABORTED) { return sock_errno_map(code, LDG_ERR_NET_CONN); }

        ret = sock_ready_wait((int32_t)listener->handle, (int16_t)POLLIN, start, timeout, LDG_ERR_NET_CONN);
    }

    return ret;
}

uint32_t ldg_net_sock_wait(const ldg_net_sock_t *sock, uint32_t cunt, uint64_t timeout, uint8_t *ready)
{
    struct pollfd pfd[LDG_NET_SOCK_WAIT_MAX] = LDG_ARR_ZERO_INIT;
    uint64_t span = timeout;
    int32_t got = 0;
    uint32_t idx = 0;

    if (LDG_UNLIKELY(!sock || !ready)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(cunt == 0 || cunt > LDG_NET_SOCK_WAIT_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    for (idx = 0; idx < cunt; idx++) { ready[idx] = LDG_TRUTH_FALSE; }

    for (idx = 0; idx < cunt; idx++)
    {
        if (LDG_UNLIKELY(sock[idx].handle == LDG_NET_SOCK_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

        pfd[idx].fd = (int32_t)sock[idx].handle;
        pfd[idx].events = POLLIN;
    }

    if (span > INT32_MAX) { span = INT32_MAX; }

    got = (int32_t)poll(pfd, (nfds_t)cunt, (int32_t)span);

    if (got == 0) { return LDG_ERR_TIMEOUT; }

    if (got < 0)
    {
        if (errno == EINTR) { return LDG_ERR_INTERRUPTED; }

        return LDG_ERR_NET_RECV;
    }

    for (idx = 0; idx < cunt; idx++) { if (pfd[idx].revents != 0) { ready[idx] = LDG_TRUTH_TRUE; } }

    return LDG_ERR_AOK;
}

uint32_t ldg_net_sock_conn_open(uint32_t addr, uint16_t port, ldg_net_sock_t *out)
{
    struct sockaddr_in peer = LDG_STRUCT_ZERO_INIT;
    int32_t fd = LDG_NET_SOCK_FD_INVALID;
    int32_t no_delay = LDG_NET_SOCK_OPT_ON;
    int32_t code = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    sock_out_clear(out);

    if (LDG_UNLIKELY(port == LDG_NET_SOCK_PORT_ANY)) { return LDG_ERR_FUNC_ARG_INVALID; }

    sock_peer_set(addr, port, &peer);

    fd = (int32_t)socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, IPPROTO_TCP);

    if (fd < 0) { return LDG_ERR_NET_CONN; }

    if (setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &no_delay, (socklen_t)sizeof(no_delay)) < 0) { return sock_fd_drop(fd, LDG_ERR_NET_CONN); }

    if (connect(fd, (const struct sockaddr *)(const void *)&peer, (socklen_t)sizeof(peer)) == 0)
    {
        out->handle = (uint64_t)fd;
        out->live = LDG_TRUTH_TRUE;
        return LDG_ERR_AOK;
    }

    code = (int32_t)errno;

    if (code != EINPROGRESS) { return sock_fd_drop(fd, sock_errno_map(code, LDG_ERR_NET_CONN)); }

    out->handle = (uint64_t)fd;
    out->pending = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

uint32_t ldg_net_sock_conn_ck(ldg_net_sock_t *sock)
{
    struct pollfd pfd = LDG_STRUCT_ZERO_INIT;
    socklen_t opt_len = 0;
    int32_t ready = 0;
    int32_t fault = 0;

    if (LDG_UNLIKELY(!sock)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(sock->handle == LDG_NET_SOCK_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(sock->datagram == LDG_TRUTH_TRUE || sock->listening == LDG_TRUTH_TRUE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (sock->pending != LDG_TRUTH_TRUE) { return (sock->live == LDG_TRUTH_TRUE) ? LDG_ERR_AOK : LDG_ERR_CLOSED; }

    pfd.fd = (int32_t)sock->handle;
    pfd.events = POLLOUT;

    ready = (int32_t)poll(&pfd, LDG_NET_SOCK_POLL_FD_CUNT, LDG_NET_SOCK_SPAN_NONE);

    if (ready == 0) { return LDG_ERR_AGAIN; }

    if (ready < 0) { return (errno == EINTR) ? LDG_ERR_AGAIN : LDG_ERR_NET_CONN; }

    opt_len = (socklen_t)sizeof(fault);

    if (getsockopt((int32_t)sock->handle, SOL_SOCKET, SO_ERROR, &fault, &opt_len) < 0) { return LDG_ERR_NET_CONN; }

    sock->pending = LDG_TRUTH_FALSE;

    if (fault != 0) { return sock_errno_map(fault, LDG_ERR_NET_CONN); }

    sock->live = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

uint32_t ldg_net_sock_wr_shutdown(ldg_net_sock_t *sock)
{
    int32_t code = 0;

    if (LDG_UNLIKELY(!sock)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(sock->handle == LDG_NET_SOCK_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(sock->datagram == LDG_TRUTH_TRUE || sock->listening == LDG_TRUTH_TRUE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (sock->pending == LDG_TRUTH_TRUE) { return LDG_ERR_AGAIN; }

    if (sock->wr_closed == LDG_TRUTH_TRUE) { return LDG_ERR_AOK; }

    if (shutdown((int32_t)sock->handle, SHUT_WR) != 0)
    {
        code = (int32_t)errno;

        if (code == ENOTCONN)
        {
            sock->live = LDG_TRUTH_FALSE;
            return LDG_ERR_CLOSED;
        }

        return sock_errno_map(code, LDG_ERR_NET_CONN);
    }

    sock->wr_closed = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

uint32_t ldg_net_sock_udp_open(ldg_net_sock_t *out)
{
    struct sockaddr_in local = LDG_STRUCT_ZERO_INIT;
    int32_t fd = LDG_NET_SOCK_FD_INVALID;
    int32_t code = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    sock_out_clear(out);

    sock_peer_set(INADDR_ANY, LDG_NET_SOCK_PORT_ANY, &local);

    fd = (int32_t)socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, IPPROTO_UDP);

    if (fd < 0) { return LDG_ERR_NET_CONN; }

    if (bind(fd, (const struct sockaddr *)(const void *)&local, (socklen_t)sizeof(local)) != 0)
    {
        code = (int32_t)errno;

        if (code == EADDRINUSE) { return sock_fd_drop(fd, LDG_ERR_BUSY); }

        if (code == EACCES) { return sock_fd_drop(fd, LDG_ERR_DENIED); }

        return sock_fd_drop(fd, sock_errno_map(code, LDG_ERR_NET_CONN));
    }

    out->handle = (uint64_t)fd;
    out->live = LDG_TRUTH_TRUE;
    out->datagram = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

uint32_t ldg_net_sock_udp_wr(ldg_net_sock_t *sock, uint32_t addr, uint16_t port, const ldg_byte_t *src, uint64_t len)
{
    struct sockaddr_in peer = LDG_STRUCT_ZERO_INIT;
    int64_t xfer = 0;
    int32_t code = 0;

    if (LDG_UNLIKELY(!sock || !src)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(sock->handle == LDG_NET_SOCK_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(sock->datagram != LDG_TRUTH_TRUE || port == LDG_NET_SOCK_PORT_ANY || len > LDG_NET_SOCK_DATAGRAM_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    sock_peer_set(addr, port, &peer);

    do
    {
        xfer = (int64_t)sendto((int32_t)sock->handle, src, len, LDG_NET_SOCK_FLAG_NONE, (const struct sockaddr *)(const void *)&peer, (socklen_t)sizeof(peer));
        if (xfer < 0) { code = (int32_t)errno; }
    } while (xfer < 0 && code == EINTR);

    if (xfer >= 0)
    {
        sock->wr_total += (uint64_t)xfer;
        return LDG_ERR_AOK;
    }

    if (code == EAGAIN || code == EWOULDBLOCK || code == ENOBUFS) { return LDG_ERR_WOULD_BLOCK; }

    if (code == EMSGSIZE) { return LDG_ERR_FUNC_ARG_INVALID; }

    return sock_errno_map(code, LDG_ERR_NET_SEND);
}

uint32_t ldg_net_sock_udp_rd(ldg_net_sock_t *sock, ldg_byte_t *dst, uint64_t cap, uint64_t *rd_len, uint32_t *src_addr, uint16_t *src_port)
{
    struct sockaddr_in peer = LDG_STRUCT_ZERO_INIT;
    struct iovec vec = LDG_STRUCT_ZERO_INIT;
    struct msghdr hdr = LDG_STRUCT_ZERO_INIT;
    int64_t xfer = 0;
    int32_t code = 0;

    if (LDG_UNLIKELY(!sock || !dst || !rd_len || !src_addr || !src_port)) { return LDG_ERR_FUNC_ARG_NULL; }

    *rd_len = 0;
    *src_addr = 0;
    *src_port = 0;

    if (LDG_UNLIKELY(sock->handle == LDG_NET_SOCK_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(sock->datagram != LDG_TRUTH_TRUE || cap == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    vec.iov_base = dst;
    vec.iov_len = cap;
    hdr.msg_name = &peer;
    hdr.msg_namelen = (socklen_t)sizeof(peer);
    hdr.msg_iov = &vec;
    hdr.msg_iovlen = LDG_NET_SOCK_IOV_CUNT;

    do
    {
        xfer = (int64_t)recvmsg((int32_t)sock->handle, &hdr, LDG_NET_SOCK_FLAG_NONE);
        if (xfer < 0) { code = (int32_t)errno; }
    } while (xfer < 0 && code == EINTR);

    if (xfer < 0)
    {
        if (code == EAGAIN || code == EWOULDBLOCK || code == ECONNREFUSED) { return LDG_ERR_WOULD_BLOCK; }

        return sock_errno_map(code, LDG_ERR_NET_RECV);
    }

    *rd_len = (uint64_t)xfer;
    sock->rd_total += (uint64_t)xfer;

    if (peer.sin_family == AF_INET)
    {
        *src_addr = ntohl(peer.sin_addr.s_addr);
        *src_port = ntohs(peer.sin_port);
    }

    if (((uint32_t)hdr.msg_flags & (uint32_t)MSG_TRUNC) != 0) { return LDG_ERR_OVERFLOW; }

    return LDG_ERR_AOK;
}

uint32_t ldg_net_sock_poll(const ldg_net_sock_t *sock, const uint8_t *interest, uint32_t cunt, uint64_t timeout, uint8_t *out)
{
    struct pollfd pfd[LDG_NET_SOCK_WAIT_MAX] = LDG_ARR_ZERO_INIT;
    uint64_t span = timeout;
    uint32_t seen = 0;
    int32_t got = 0;
    uint32_t idx = 0;
    uint8_t mask = 0;

    if (LDG_UNLIKELY(!sock || !interest || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(cunt == 0 || cunt > LDG_NET_SOCK_WAIT_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    for (idx = 0; idx < cunt; idx++) { out[idx] = LDG_NET_SOCK_POLL_NONE; }

    for (idx = 0; idx < cunt; idx++)
    {
        if (LDG_UNLIKELY(sock[idx].handle == LDG_NET_SOCK_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

        pfd[idx].fd = (int32_t)sock[idx].handle;

        if ((interest[idx] & LDG_NET_SOCK_POLL_RD) != 0) { pfd[idx].events = (int16_t)(pfd[idx].events | POLLIN); }

        if ((interest[idx] & LDG_NET_SOCK_POLL_WR) != 0) { pfd[idx].events = (int16_t)(pfd[idx].events | POLLOUT); }
    }

    if (span > INT32_MAX) { span = INT32_MAX; }

    got = (int32_t)poll(pfd, (nfds_t)cunt, (int32_t)span);

    if (got == 0) { return (timeout == LDG_NET_SOCK_SPAN_NONE) ? LDG_ERR_WOULD_BLOCK : LDG_ERR_TIMEOUT; }

    if (got < 0)
    {
        if (errno == EINTR) { return LDG_ERR_INTERRUPTED; }

        return LDG_ERR_NET_RECV;
    }

    for (idx = 0; idx < cunt; idx++)
    {
        seen = (uint32_t)(uint16_t)pfd[idx].revents;
        mask = LDG_NET_SOCK_POLL_NONE;

        if ((seen & (uint32_t)POLLIN) != 0 && (interest[idx] & LDG_NET_SOCK_POLL_RD) != 0) { mask |= (uint8_t)LDG_NET_SOCK_POLL_RD; }

        if ((seen & (uint32_t)POLLOUT) != 0 && (interest[idx] & LDG_NET_SOCK_POLL_WR) != 0) { mask |= (uint8_t)LDG_NET_SOCK_POLL_WR; }

        if ((seen & (uint32_t)POLLHUP) != 0) { if ((interest[idx] & LDG_NET_SOCK_POLL_RD) != 0) { mask |= (uint8_t)LDG_NET_SOCK_POLL_RD; }
            else { mask |= (uint8_t)LDG_NET_SOCK_POLL_ERR; } }

        if ((seen & ((uint32_t)POLLERR | (uint32_t)POLLNVAL)) != 0) { mask |= (uint8_t)LDG_NET_SOCK_POLL_ERR; }

        out[idx] = mask;
    }

    return LDG_ERR_AOK;
}
