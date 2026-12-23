#include <stdint.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <mswsock.h>

#include <dangling/net/sock.h>
#include <dangling/str/str.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/core/types.h>
#include <dangling/time/time.h>

#define LDG_NET_SOCK_REST_NONE 0
#define LDG_NET_SOCK_LINGER_ON 1
#define LDG_NET_SOCK_LINGER_SPAN_NONE 0
#define LDG_NET_SOCK_DRAIN_CAP 512
#define LDG_NET_SOCK_FLAG_NONE 0
#define LDG_NET_SOCK_STEP 1
#define LDG_NET_SOCK_PORT_DIGIT_MAX 6
#define LDG_NET_SOCK_WSA_MAJOR 2
#define LDG_NET_SOCK_WSA_MINOR 2
#define LDG_NET_SOCK_NON_BLOCKING_ON 1
#define LDG_NET_SOCK_GROUP_NONE 0
#define LDG_NET_SOCK_US_PER_MS 1000
#define LDG_NET_SOCK_OPT_ON 1
#define LDG_NET_SOCK_SPAN_NONE 0
#define LDG_NET_SOCK_PORT_ANY 0
#define LDG_NET_SOCK_DATAGRAM_MAX 65507
#define LDG_NET_SOCK_POLL_NONE 0
#define LDG_NET_SOCK_IOCTL_OUT_CAP_NONE 0
#define LDG_NET_SOCK_IOCTL_NON_BLOCKING ((int32_t)FIONBIO)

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

static uint32_t sock_wsa_map(int32_t code, uint32_t fallback)
{
    if (code == WSAECONNREFUSED) { return LDG_ERR_NET_REFUSED; }

    if (code == WSAENETUNREACH || code == WSAEHOSTUNREACH || code == WSAENETDOWN) { return LDG_ERR_NET_UNREACHABLE; }

    if (code == WSAECONNRESET || code == WSAECONNABORTED || code == WSAESHUTDOWN) { return LDG_ERR_NET_RST; }

    if (code == WSAETIMEDOUT) { return LDG_ERR_NET_TIMEOUT; }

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

static uint32_t sock_fd_drop(SOCKET fd, uint32_t ret)
{
    if (closesocket(fd) != 0 && ret == LDG_ERR_AOK) { return LDG_ERR_IO_CLOSE; }

    return ret;
}

static void sock_peer_set(uint32_t addr, uint16_t port, struct sockaddr_in *out)
{
    out->sin_family = AF_INET;
    out->sin_port = htons(port);
    out->sin_addr.s_addr = htonl(addr);
}

static uint32_t sock_connect_wait(SOCKET fd, uint64_t timeout)
{
    struct timeval span = LDG_STRUCT_ZERO_INIT;
    fd_set writable = LDG_STRUCT_ZERO_INIT;
    fd_set faulted = LDG_STRUCT_ZERO_INIT;
    int32_t whole = 0;
    int32_t frac = 0;
    int32_t ready = 0;
    int32_t pending = 0;
    int32_t opt_len = 0;

    FD_ZERO(&writable);
    FD_SET(fd, &writable);
    FD_ZERO(&faulted);
    FD_SET(fd, &faulted);

    if (timeout / LDG_MS_PER_SEC > INT32_MAX) { timeout = (uint64_t)INT32_MAX * LDG_MS_PER_SEC; }

    whole = (int32_t)(timeout / LDG_MS_PER_SEC);
    frac = (int32_t)((timeout % LDG_MS_PER_SEC) * LDG_NET_SOCK_US_PER_MS);
    span.tv_sec = whole;
    span.tv_usec = frac;

    ready = (int32_t)select(FD_SETSIZE, 0x0, &writable, &faulted, &span);

    if (ready == 0) { return LDG_ERR_NET_TIMEOUT; }

    if (ready < 0) { return LDG_ERR_NET_CONN; }

    opt_len = (int32_t)sizeof(pending);

    if (getsockopt(fd, SOL_SOCKET, SO_ERROR, (char *)&pending, &opt_len) != 0) { return LDG_ERR_NET_CONN; }

    if (pending != 0) { return sock_wsa_map(pending, LDG_ERR_NET_CONN); }

    return LDG_ERR_AOK;
}

static uint32_t sock_node_connect(const struct addrinfo *node, uint64_t timeout, uint64_t *out_handle)
{
    SOCKET fd = INVALID_SOCKET;
    u_long non_blocking = LDG_NET_SOCK_NON_BLOCKING_ON;
    int32_t no_delay = LDG_NET_SOCK_STEP;
    int32_t addr_len = 0;
    uint32_t ret = 0;

    fd = WSASocketW(node->ai_family, node->ai_socktype, node->ai_protocol, 0x0, LDG_NET_SOCK_GROUP_NONE, WSA_FLAG_OVERLAPPED);

    if (fd == INVALID_SOCKET) { return LDG_ERR_NET_CONN; }

    if (ioctlsocket(fd, LDG_NET_SOCK_IOCTL_NON_BLOCKING, &non_blocking) != 0)
    {
        closesocket(fd);
        return LDG_ERR_NET_CONN;
    }

    if (setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, (const char *)&no_delay, (int32_t)sizeof(no_delay)) != 0)
    {
        closesocket(fd);
        return LDG_ERR_NET_CONN;
    }

    addr_len = (int32_t)node->ai_addrlen;

    if (connect(fd, node->ai_addr, addr_len) == 0)
    {
        *out_handle = (uint64_t)fd;
        return LDG_ERR_AOK;
    }

    if (WSAGetLastError() != WSAEWOULDBLOCK)
    {
        ret = sock_wsa_map((int32_t)WSAGetLastError(), LDG_ERR_NET_CONN);
        closesocket(fd);
        return ret;
    }

    ret = sock_connect_wait(fd, timeout);

    if (ret != LDG_ERR_AOK)
    {
        closesocket(fd);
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

static uint32_t sock_ready_wait(SOCKET fd, uint8_t wr_want, uint64_t start, uint64_t timeout, uint32_t fallback)
{
    struct timeval span = LDG_STRUCT_ZERO_INIT;
    fd_set want = LDG_STRUCT_ZERO_INIT;
    fd_set faulted = LDG_STRUCT_ZERO_INIT;
    int32_t whole = 0;
    int32_t frac = 0;
    int32_t rest = 0;
    int32_t ready = 0;
    uint32_t ret = 0;

    ret = sock_rest_get(start, timeout, &rest);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (rest == LDG_NET_SOCK_REST_NONE) { return LDG_ERR_TIMEOUT; }

    FD_ZERO(&want);
    FD_SET(fd, &want);
    FD_ZERO(&faulted);
    FD_SET(fd, &faulted);

    whole = (int32_t)((uint64_t)rest / LDG_MS_PER_SEC);
    frac = (int32_t)(((uint64_t)rest % LDG_MS_PER_SEC) * LDG_NET_SOCK_US_PER_MS);
    span.tv_sec = whole;
    span.tv_usec = frac;

    if (wr_want == LDG_TRUTH_TRUE) { ready = (int32_t)select(FD_SETSIZE, 0x0, &want, &faulted, &span); }
    else { ready = (int32_t)select(FD_SETSIZE, &want, 0x0, &faulted, &span); }

    if (ready > 0) { return LDG_ERR_AOK; }

    if (ready == 0) { return LDG_ERR_TIMEOUT; }

    if (WSAGetLastError() == WSAEINTR) { return LDG_ERR_AOK; }

    return fallback;
}

static uint32_t sock_handle_release(ldg_net_sock_t *sock, uint8_t rst, uint32_t ret)
{
    struct linger hold = LDG_STRUCT_ZERO_INIT;

    if (rst == LDG_TRUTH_TRUE)
    {
        hold.l_onoff = LDG_NET_SOCK_LINGER_ON;
        hold.l_linger = LDG_NET_SOCK_LINGER_SPAN_NONE;
        if (setsockopt((SOCKET)sock->handle, SOL_SOCKET, SO_LINGER, (const char *)&hold, (int32_t)sizeof(hold)) != 0 && ret == LDG_ERR_AOK) { ret = LDG_ERR_NET_CONN; }
    }

    if (closesocket((SOCKET)sock->handle) != 0 && ret == LDG_ERR_AOK) { ret = LDG_ERR_IO_CLOSE; }

    sock->handle = LDG_NET_SOCK_HANDLE_NONE;
    sock->live = LDG_TRUTH_FALSE;
    sock->datagram = LDG_TRUTH_FALSE;
    sock->pending = LDG_TRUTH_FALSE;
    sock->wr_closed = LDG_TRUTH_FALSE;

    return ret;
}

uint32_t ldg_net_sock_init(void)
{
    WSADATA wsa = LDG_STRUCT_ZERO_INIT;

    if (WSAStartup(MAKEWORD(LDG_NET_SOCK_WSA_MAJOR, LDG_NET_SOCK_WSA_MINOR), &wsa) != 0) { return LDG_ERR_NET_INIT; }

    return LDG_ERR_AOK;
}

uint32_t ldg_net_sock_shutdown(void)
{
    if (WSACleanup() != 0) { return LDG_ERR_NET_INIT; }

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
    char drain[LDG_NET_SOCK_DRAIN_CAP] = LDG_ARR_ZERO_INIT;
    uint64_t start = 0;
    int32_t xfer = 0;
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

    if (sock->wr_closed != LDG_TRUTH_TRUE && shutdown((SOCKET)sock->handle, SD_SEND) != 0)
    {
        code = (int32_t)WSAGetLastError();

        if (code == WSAENOTCONN) { return sock_handle_release(sock, LDG_TRUTH_FALSE, LDG_ERR_AOK); }

        return sock_handle_release(sock, LDG_TRUTH_TRUE, sock_wsa_map(code, LDG_ERR_NET_CONN));
    }

    while (ret == LDG_ERR_AOK)
    {
        xfer = recv((SOCKET)sock->handle, drain, (int32_t)sizeof(drain), LDG_NET_SOCK_FLAG_NONE);

        if (xfer == 0) { return sock_handle_release(sock, LDG_TRUTH_FALSE, LDG_ERR_AOK); }

        if (xfer > 0)
        {
            ret = sock_rest_get(start, timeout, &rest);
            if (ret == LDG_ERR_AOK && rest == LDG_NET_SOCK_REST_NONE) { ret = LDG_ERR_TIMEOUT; }

            continue;
        }

        code = (int32_t)WSAGetLastError();

        if (code != WSAEWOULDBLOCK && code != WSAEINTR) { return sock_handle_release(sock, LDG_TRUTH_TRUE, sock_wsa_map(code, LDG_ERR_NET_RECV)); }

        ret = sock_ready_wait((SOCKET)sock->handle, LDG_TRUTH_FALSE, start, timeout, LDG_ERR_NET_RECV);
    }

    return sock_handle_release(sock, LDG_TRUTH_TRUE, ret);
}

uint32_t ldg_net_sock_wr(ldg_net_sock_t *sock, const ldg_byte_t *src, uint64_t len, uint64_t timeout, uint64_t *out)
{
    uint64_t start = 0;
    uint64_t chunk = 0;
    int32_t xfer = 0;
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
        chunk = len - *out;
        if (chunk > INT32_MAX) { chunk = INT32_MAX; }

        xfer = send((SOCKET)sock->handle, (const char *)(src + *out), (int32_t)chunk, LDG_NET_SOCK_FLAG_NONE);

        if (xfer >= 0)
        {
            *out += (uint64_t)xfer;
            sock->wr_total += (uint64_t)xfer;
            continue;
        }

        code = (int32_t)WSAGetLastError();

        if (code == WSAECONNRESET || code == WSAECONNABORTED || code == WSAESHUTDOWN)
        {
            sock->live = LDG_TRUTH_FALSE;
            return LDG_ERR_NET_RST;
        }

        if (code != WSAEWOULDBLOCK && code != WSAEINTR) { return sock_wsa_map(code, LDG_ERR_NET_SEND); }

        ret = sock_ready_wait((SOCKET)sock->handle, LDG_TRUTH_TRUE, start, timeout, LDG_ERR_NET_SEND);

        if (ret == LDG_ERR_TIMEOUT && timeout == LDG_NET_SOCK_SPAN_NONE) { return (*out > 0) ? LDG_ERR_AOK : LDG_ERR_WOULD_BLOCK; }

        if (ret != LDG_ERR_AOK) { return ret; }
    }

    return LDG_ERR_AOK;
}

uint32_t ldg_net_sock_rd(ldg_net_sock_t *sock, ldg_byte_t *dst, uint64_t cap, uint64_t timeout, uint64_t *out)
{
    uint64_t start = 0;
    int32_t xfer = 0;
    int32_t code = 0;
    int32_t span = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!sock || !dst || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;

    if (LDG_UNLIKELY(sock->handle == LDG_NET_SOCK_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(sock->datagram == LDG_TRUTH_TRUE || sock->listening == LDG_TRUTH_TRUE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (sock->pending == LDG_TRUTH_TRUE) { return LDG_ERR_AGAIN; }

    if (cap == 0) { return LDG_ERR_AOK; }

    if (cap > INT32_MAX) { cap = INT32_MAX; }

    span = (int32_t)cap;

    ret = ldg_time_monotonic_get(&start);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    while (ret == LDG_ERR_AOK)
    {
        xfer = recv((SOCKET)sock->handle, (char *)dst, span, LDG_NET_SOCK_FLAG_NONE);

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

        code = (int32_t)WSAGetLastError();

        if (code == WSAECONNRESET || code == WSAECONNABORTED || code == WSAESHUTDOWN)
        {
            sock->live = LDG_TRUTH_FALSE;
            return LDG_ERR_NET_RST;
        }

        if (code != WSAEWOULDBLOCK && code != WSAEINTR) { return sock_wsa_map(code, LDG_ERR_NET_RECV); }

        ret = sock_ready_wait((SOCKET)sock->handle, LDG_TRUTH_FALSE, start, timeout, LDG_ERR_NET_RECV);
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
    SOCKET fd = INVALID_SOCKET;
    u_long non_blocking = LDG_NET_SOCK_NON_BLOCKING_ON;
    int32_t opt_on = LDG_NET_SOCK_OPT_ON;
    int32_t code = 0;

    fd = WSASocketW(node->ai_family, node->ai_socktype, node->ai_protocol, 0x0, LDG_NET_SOCK_GROUP_NONE, WSA_FLAG_OVERLAPPED);

    if (fd == INVALID_SOCKET) { return LDG_ERR_NET_CONN; }

    if (ioctlsocket(fd, LDG_NET_SOCK_IOCTL_NON_BLOCKING, &non_blocking) != 0)
    {
        closesocket(fd);
        return LDG_ERR_NET_CONN;
    }

    if (setsockopt(fd, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char *)&opt_on, (int32_t)sizeof(opt_on)) != 0)
    {
        closesocket(fd);
        return LDG_ERR_NET_CONN;
    }

    if (node->ai_family == AF_INET6 && setsockopt(fd, IPPROTO_IPV6, IPV6_V6ONLY, (const char *)&opt_on, (int32_t)sizeof(opt_on)) != 0)
    {
        closesocket(fd);
        return LDG_ERR_NET_CONN;
    }

    if (bind(fd, node->ai_addr, (int32_t)node->ai_addrlen) != 0 || listen(fd, SOMAXCONN) != 0)
    {
        code = (int32_t)WSAGetLastError();
        closesocket(fd);

        if (code == WSAEADDRINUSE) { return LDG_ERR_BUSY; }

        if (code == WSAEACCES) { return LDG_ERR_DENIED; }

        return sock_wsa_map(code, LDG_ERR_NET_CONN);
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
    SOCKET fd = INVALID_SOCKET;
    u_long non_blocking = LDG_NET_SOCK_NON_BLOCKING_ON;
    uint64_t start = 0;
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
        fd = accept((SOCKET)listener->handle, 0x0, 0x0);

        if (fd != INVALID_SOCKET)
        {
            if (ioctlsocket(fd, LDG_NET_SOCK_IOCTL_NON_BLOCKING, &non_blocking) != 0 || setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, (const char *)&no_delay, (int32_t)sizeof(no_delay)) != 0)
            {
                closesocket(fd);
                return LDG_ERR_NET_CONN;
            }

            out->handle = (uint64_t)fd;
            out->live = LDG_TRUTH_TRUE;

            return LDG_ERR_AOK;
        }

        code = (int32_t)WSAGetLastError();

        if (code != WSAEWOULDBLOCK && code != WSAEINTR && code != WSAECONNRESET) { return sock_wsa_map(code, LDG_ERR_NET_CONN); }

        ret = sock_ready_wait((SOCKET)listener->handle, LDG_TRUTH_FALSE, start, timeout, LDG_ERR_NET_CONN);
    }

    return ret;
}

uint32_t ldg_net_sock_wait(const ldg_net_sock_t *sock, uint32_t cunt, uint64_t timeout, uint8_t *ready)
{
    WSAPOLLFD pfd[LDG_NET_SOCK_WAIT_MAX] = LDG_ARR_ZERO_INIT;
    uint64_t span = timeout;
    int32_t got = 0;
    uint32_t idx = 0;

    if (LDG_UNLIKELY(!sock || !ready)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(cunt == 0 || cunt > LDG_NET_SOCK_WAIT_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    for (idx = 0; idx < cunt; idx++) { ready[idx] = LDG_TRUTH_FALSE; }

    for (idx = 0; idx < cunt; idx++)
    {
        if (LDG_UNLIKELY(sock[idx].handle == LDG_NET_SOCK_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

        pfd[idx].fd = (SOCKET)sock[idx].handle;
        pfd[idx].events = POLLRDNORM;
    }

    if (span > INT32_MAX) { span = INT32_MAX; }

    got = (int32_t)WSAPoll(pfd, (ULONG)cunt, (INT)span);

    if (got == 0) { return LDG_ERR_TIMEOUT; }

    if (got < 0)
    {
        if (WSAGetLastError() == WSAEINTR) { return LDG_ERR_INTERRUPTED; }

        return LDG_ERR_NET_RECV;
    }

    for (idx = 0; idx < cunt; idx++) { if (pfd[idx].revents != 0) { ready[idx] = LDG_TRUTH_TRUE; } }

    return LDG_ERR_AOK;
}

uint32_t ldg_net_sock_conn_open(uint32_t addr, uint16_t port, ldg_net_sock_t *out)
{
    struct sockaddr_in peer = LDG_STRUCT_ZERO_INIT;
    SOCKET fd = INVALID_SOCKET;
    u_long non_blocking = LDG_NET_SOCK_NON_BLOCKING_ON;
    int32_t no_delay = LDG_NET_SOCK_OPT_ON;
    int32_t code = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    sock_out_clear(out);

    if (LDG_UNLIKELY(port == LDG_NET_SOCK_PORT_ANY)) { return LDG_ERR_FUNC_ARG_INVALID; }

    sock_peer_set(addr, port, &peer);

    fd = WSASocketW(AF_INET, SOCK_STREAM, IPPROTO_TCP, 0x0, LDG_NET_SOCK_GROUP_NONE, WSA_FLAG_OVERLAPPED);

    if (fd == INVALID_SOCKET) { return LDG_ERR_NET_CONN; }

    if (ioctlsocket(fd, LDG_NET_SOCK_IOCTL_NON_BLOCKING, &non_blocking) != 0) { return sock_fd_drop(fd, LDG_ERR_NET_CONN); }

    if (setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, (const char *)&no_delay, (int32_t)sizeof(no_delay)) != 0) { return sock_fd_drop(fd, LDG_ERR_NET_CONN); }

    if (connect(fd, (const struct sockaddr *)(const void *)&peer, (int32_t)sizeof(peer)) == 0)
    {
        out->handle = (uint64_t)fd;
        out->live = LDG_TRUTH_TRUE;
        return LDG_ERR_AOK;
    }

    code = (int32_t)WSAGetLastError();

    if (code != WSAEWOULDBLOCK) { return sock_fd_drop(fd, sock_wsa_map(code, LDG_ERR_NET_CONN)); }

    out->handle = (uint64_t)fd;
    out->pending = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

uint32_t ldg_net_sock_conn_ck(ldg_net_sock_t *sock)
{
    struct timeval span = LDG_STRUCT_ZERO_INIT;
    fd_set writable = LDG_STRUCT_ZERO_INIT;
    fd_set faulted = LDG_STRUCT_ZERO_INIT;
    SOCKET fd = INVALID_SOCKET;
    int32_t ready = 0;
    int32_t fault = 0;
    int32_t opt_len = 0;

    if (LDG_UNLIKELY(!sock)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(sock->handle == LDG_NET_SOCK_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(sock->datagram == LDG_TRUTH_TRUE || sock->listening == LDG_TRUTH_TRUE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (sock->pending != LDG_TRUTH_TRUE) { return (sock->live == LDG_TRUTH_TRUE) ? LDG_ERR_AOK : LDG_ERR_CLOSED; }

    fd = (SOCKET)sock->handle;

    FD_ZERO(&writable);
    FD_SET(fd, &writable);
    FD_ZERO(&faulted);
    FD_SET(fd, &faulted);

    ready = (int32_t)select(FD_SETSIZE, 0x0, &writable, &faulted, &span);

    if (ready == 0) { return LDG_ERR_AGAIN; }

    if (ready < 0) { return (WSAGetLastError() == WSAEINTR) ? LDG_ERR_AGAIN : LDG_ERR_NET_CONN; }

    opt_len = (int32_t)sizeof(fault);

    if (getsockopt(fd, SOL_SOCKET, SO_ERROR, (char *)&fault, &opt_len) != 0) { return LDG_ERR_NET_CONN; }

    sock->pending = LDG_TRUTH_FALSE;

    if (fault != 0) { return sock_wsa_map(fault, LDG_ERR_NET_CONN); }

    if (FD_ISSET(fd, &faulted) != 0) { return LDG_ERR_NET_CONN; }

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

    if (shutdown((SOCKET)sock->handle, SD_SEND) != 0)
    {
        code = (int32_t)WSAGetLastError();

        if (code == WSAENOTCONN)
        {
            sock->live = LDG_TRUTH_FALSE;
            return LDG_ERR_CLOSED;
        }

        return sock_wsa_map(code, LDG_ERR_NET_CONN);
    }

    sock->wr_closed = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

uint32_t ldg_net_sock_udp_open(ldg_net_sock_t *out)
{
    struct sockaddr_in local = LDG_STRUCT_ZERO_INIT;
    SOCKET fd = INVALID_SOCKET;
    u_long non_blocking = LDG_NET_SOCK_NON_BLOCKING_ON;
    DWORD ioctl_len = 0;
    int32_t rst_report = LDG_TRUTH_FALSE;
    int32_t code = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    sock_out_clear(out);

    sock_peer_set(INADDR_ANY, LDG_NET_SOCK_PORT_ANY, &local);

    fd = WSASocketW(AF_INET, SOCK_DGRAM, IPPROTO_UDP, 0x0, LDG_NET_SOCK_GROUP_NONE, WSA_FLAG_OVERLAPPED);

    if (fd == INVALID_SOCKET) { return LDG_ERR_NET_CONN; }

    if (ioctlsocket(fd, LDG_NET_SOCK_IOCTL_NON_BLOCKING, &non_blocking) != 0) { return sock_fd_drop(fd, LDG_ERR_NET_CONN); }

    if (WSAIoctl(fd, SIO_UDP_CONNRESET, &rst_report, (DWORD)sizeof(rst_report), 0x0, LDG_NET_SOCK_IOCTL_OUT_CAP_NONE, &ioctl_len, 0x0, 0x0) != 0) { return sock_fd_drop(fd, LDG_ERR_NET_CONN); }

    if (bind(fd, (const struct sockaddr *)(const void *)&local, (int32_t)sizeof(local)) != 0)
    {
        code = (int32_t)WSAGetLastError();

        if (code == WSAEADDRINUSE) { return sock_fd_drop(fd, LDG_ERR_BUSY); }

        if (code == WSAEACCES) { return sock_fd_drop(fd, LDG_ERR_DENIED); }

        return sock_fd_drop(fd, sock_wsa_map(code, LDG_ERR_NET_CONN));
    }

    out->handle = (uint64_t)fd;
    out->live = LDG_TRUTH_TRUE;
    out->datagram = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

uint32_t ldg_net_sock_udp_wr(ldg_net_sock_t *sock, uint32_t addr, uint16_t port, const ldg_byte_t *src, uint64_t len)
{
    struct sockaddr_in peer = LDG_STRUCT_ZERO_INIT;
    int32_t xfer = 0;
    int32_t code = 0;

    if (LDG_UNLIKELY(!sock || !src)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(sock->handle == LDG_NET_SOCK_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(sock->datagram != LDG_TRUTH_TRUE || port == LDG_NET_SOCK_PORT_ANY || len > LDG_NET_SOCK_DATAGRAM_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    sock_peer_set(addr, port, &peer);

    do
    {
        xfer = sendto((SOCKET)sock->handle, (const char *)src, (int32_t)len, LDG_NET_SOCK_FLAG_NONE, (const struct sockaddr *)(const void *)&peer, (int32_t)sizeof(peer));
        if (xfer < 0) { code = (int32_t)WSAGetLastError(); }
    } while (xfer < 0 && code == WSAEINTR);

    if (xfer >= 0)
    {
        sock->wr_total += (uint64_t)xfer;
        return LDG_ERR_AOK;
    }

    if (code == WSAEWOULDBLOCK || code == WSAENOBUFS) { return LDG_ERR_WOULD_BLOCK; }

    if (code == WSAEMSGSIZE) { return LDG_ERR_FUNC_ARG_INVALID; }

    return sock_wsa_map(code, LDG_ERR_NET_SEND);
}

uint32_t ldg_net_sock_udp_rd(ldg_net_sock_t *sock, ldg_byte_t *dst, uint64_t cap, uint64_t *rd_len, uint32_t *src_addr, uint16_t *src_port)
{
    struct sockaddr_in peer = LDG_STRUCT_ZERO_INIT;
    int32_t peer_len = 0;
    int32_t span = 0;
    int32_t xfer = 0;
    int32_t code = 0;

    if (LDG_UNLIKELY(!sock || !dst || !rd_len || !src_addr || !src_port)) { return LDG_ERR_FUNC_ARG_NULL; }

    *rd_len = 0;
    *src_addr = 0;
    *src_port = 0;

    if (LDG_UNLIKELY(sock->handle == LDG_NET_SOCK_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(sock->datagram != LDG_TRUTH_TRUE || cap == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (cap > INT32_MAX) { cap = INT32_MAX; }

    span = (int32_t)cap;

    do
    {
        peer_len = (int32_t)sizeof(peer);
        xfer = recvfrom((SOCKET)sock->handle, (char *)dst, span, LDG_NET_SOCK_FLAG_NONE, (struct sockaddr *)(void *)&peer, &peer_len);
        if (xfer < 0) { code = (int32_t)WSAGetLastError(); }
    } while (xfer < 0 && (code == WSAEINTR || code == WSAECONNRESET));

    if (xfer < 0 && code != WSAEMSGSIZE)
    {
        if (code == WSAEWOULDBLOCK) { return LDG_ERR_WOULD_BLOCK; }

        return sock_wsa_map(code, LDG_ERR_NET_RECV);
    }

    *rd_len = (xfer < 0) ? cap : (uint64_t)xfer;
    sock->rd_total += *rd_len;

    if (peer.sin_family == AF_INET)
    {
        *src_addr = ntohl(peer.sin_addr.s_addr);
        *src_port = ntohs(peer.sin_port);
    }

    if (xfer < 0) { return LDG_ERR_OVERFLOW; }

    return LDG_ERR_AOK;
}

uint32_t ldg_net_sock_poll(const ldg_net_sock_t *sock, const uint8_t *interest, uint32_t cunt, uint64_t timeout, uint8_t *out)
{
    WSAPOLLFD pfd[LDG_NET_SOCK_WAIT_MAX] = LDG_ARR_ZERO_INIT;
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

        pfd[idx].fd = (SOCKET)sock[idx].handle;

        if ((interest[idx] & LDG_NET_SOCK_POLL_RD) != 0) { pfd[idx].events = (int16_t)(pfd[idx].events | POLLRDNORM); }

        if ((interest[idx] & LDG_NET_SOCK_POLL_WR) != 0) { pfd[idx].events = (int16_t)(pfd[idx].events | POLLWRNORM); }
    }

    if (span > INT32_MAX) { span = INT32_MAX; }

    got = (int32_t)WSAPoll(pfd, (ULONG)cunt, (INT)span);

    if (got == 0) { return (timeout == LDG_NET_SOCK_SPAN_NONE) ? LDG_ERR_WOULD_BLOCK : LDG_ERR_TIMEOUT; }

    if (got < 0)
    {
        if (WSAGetLastError() == WSAEINTR) { return LDG_ERR_INTERRUPTED; }

        return LDG_ERR_NET_RECV;
    }

    for (idx = 0; idx < cunt; idx++)
    {
        seen = (uint32_t)(uint16_t)pfd[idx].revents;
        mask = LDG_NET_SOCK_POLL_NONE;

        if ((seen & (uint32_t)POLLRDNORM) != 0 && (interest[idx] & LDG_NET_SOCK_POLL_RD) != 0) { mask |= (uint8_t)LDG_NET_SOCK_POLL_RD; }

        if ((seen & (uint32_t)POLLWRNORM) != 0 && (interest[idx] & LDG_NET_SOCK_POLL_WR) != 0) { mask |= (uint8_t)LDG_NET_SOCK_POLL_WR; }

        if ((seen & (uint32_t)POLLHUP) != 0) { if ((interest[idx] & LDG_NET_SOCK_POLL_RD) != 0) { mask |= (uint8_t)LDG_NET_SOCK_POLL_RD; }
            else { mask |= (uint8_t)LDG_NET_SOCK_POLL_ERR; } }

        if ((seen & ((uint32_t)POLLERR | (uint32_t)POLLNVAL)) != 0) { mask |= (uint8_t)LDG_NET_SOCK_POLL_ERR; }

        out[idx] = mask;
    }

    return LDG_ERR_AOK;
}
