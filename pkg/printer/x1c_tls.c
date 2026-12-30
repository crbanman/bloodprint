#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <openssl/err.h>
#include <openssl/ssl.h>

typedef struct {
    int fd;
    SSL_CTX *ctx;
    SSL *ssl;
} bp_tls_conn_t;

static _Thread_local char g_last_err[256] = {0};

static void set_err(const char *msg) {
    if (!msg) {
        g_last_err[0] = '\0';
        return;
    }
    snprintf(g_last_err, sizeof(g_last_err), "%s", msg);
}

static void set_ssl_err(const char *prefix) {
    unsigned long e = ERR_get_error();
    if (e != 0) {
        char buf[192];
        ERR_error_string_n(e, buf, sizeof(buf));
        snprintf(g_last_err, sizeof(g_last_err), "%s: %s", prefix, buf);
    } else {
        snprintf(g_last_err, sizeof(g_last_err), "%s (errno=%d)", prefix, errno);
    }
}

static int connect_tcp_timeout(const char *host, uint16_t port, int timeout_ms) {
    char port_str[16];
    snprintf(port_str, sizeof(port_str), "%u", (unsigned)port);

    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    struct addrinfo *res = NULL;
    int gai = getaddrinfo(host, port_str, &hints, &res);
    if (gai != 0 || !res) {
        snprintf(g_last_err, sizeof(g_last_err), "getaddrinfo failed: %s", gai_strerror(gai));
        return -1;
    }

    int fd = -1;
    for (struct addrinfo *p = res; p != NULL; p = p->ai_next) {
        fd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (fd < 0) continue;

        int flags = fcntl(fd, F_GETFL, 0);
        if (flags >= 0) fcntl(fd, F_SETFL, flags | O_NONBLOCK);

        int rc = connect(fd, p->ai_addr, p->ai_addrlen);
        if (rc == 0) {
            if (flags >= 0) fcntl(fd, F_SETFL, flags);
            break;
        }
        if (errno == EINPROGRESS) {
            struct pollfd pfd;
            pfd.fd = fd;
            pfd.events = POLLOUT;
            pfd.revents = 0;
            int prc = poll(&pfd, 1, timeout_ms > 0 ? timeout_ms : 5000);
            if (prc > 0) {
                int so_err = 0;
                socklen_t len = sizeof(so_err);
                if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &so_err, &len) == 0 && so_err == 0) {
                    if (flags >= 0) fcntl(fd, F_SETFL, flags);
                    break;
                }
                errno = so_err ? so_err : ECONNREFUSED;
            } else if (prc == 0) {
                errno = ETIMEDOUT;
            }
        }
        close(fd);
        fd = -1;
    }
    freeaddrinfo(res);
    if (fd < 0) {
        snprintf(g_last_err, sizeof(g_last_err), "TCP connect failed: %s", strerror(errno));
    }
    return fd;
}

uint64_t bp_tls_connect(const char *host, uint16_t port, int32_t timeout_ms, int32_t verify_peer) {
    set_err("");
    if (!host || !host[0]) {
        set_err("empty host");
        return 0;
    }

    int fd = connect_tcp_timeout(host, port, timeout_ms);
    if (fd < 0) {
        return 0;
    }

    SSL_CTX *ctx = SSL_CTX_new(TLS_client_method());
    if (!ctx) {
        set_ssl_err("SSL_CTX_new");
        close(fd);
        return 0;
    }

    SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION);
    SSL_CTX_set_max_proto_version(ctx, TLS1_3_VERSION);
    SSL_CTX_set_verify(ctx, verify_peer ? SSL_VERIFY_PEER : SSL_VERIFY_NONE, NULL);
    if (verify_peer) {
        SSL_CTX_set_default_verify_paths(ctx);
    }

    SSL *ssl = SSL_new(ctx);
    if (!ssl) {
        set_ssl_err("SSL_new");
        SSL_CTX_free(ctx);
        close(fd);
        return 0;
    }

    SSL_set_fd(ssl, fd);
    SSL_set_tlsext_host_name(ssl, host);

    struct timeval tv;
    int tms = timeout_ms > 0 ? timeout_ms : 5000;
    tv.tv_sec = tms / 1000;
    tv.tv_usec = (tms % 1000) * 1000;
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

    if (SSL_connect(ssl) != 1) {
        set_ssl_err("SSL_connect");
        SSL_free(ssl);
        SSL_CTX_free(ctx);
        close(fd);
        return 0;
    }

    bp_tls_conn_t *conn = (bp_tls_conn_t *)calloc(1, sizeof(bp_tls_conn_t));
    if (!conn) {
        set_err("out of memory");
        SSL_shutdown(ssl);
        SSL_free(ssl);
        SSL_CTX_free(ctx);
        close(fd);
        return 0;
    }
    conn->fd = fd;
    conn->ctx = ctx;
    conn->ssl = ssl;
    return (uint64_t)(uintptr_t)conn;
}

int64_t bp_tls_write(uint64_t handle, const uint8_t *buf, size_t len) {
    if (handle == 0) {
        set_err("null handle");
        return -1;
    }
    if (len == 0) return 0;
    bp_tls_conn_t *conn = (bp_tls_conn_t *)(uintptr_t)handle;
    size_t total = 0;
    while (total < len) {
        int n = SSL_write(conn->ssl, buf + total, (int)(len - total));
        if (n <= 0) {
            set_ssl_err("SSL_write");
            return -1;
        }
        total += (size_t)n;
    }
    return (int64_t)total;
}

int64_t bp_tls_read(uint64_t handle, uint8_t *buf, size_t cap, int32_t timeout_ms) {
    if (handle == 0 || cap == 0) {
        set_err("invalid read args");
        return -2;
    }
    bp_tls_conn_t *conn = (bp_tls_conn_t *)(uintptr_t)handle;

    if (SSL_pending(conn->ssl) == 0) {
        struct pollfd pfd;
        pfd.fd = conn->fd;
        pfd.events = POLLIN;
        pfd.revents = 0;
        int prc = poll(&pfd, 1, timeout_ms);
        if (prc == 0) {
            return 0; /* timeout */
        }
        if (prc < 0) {
            if (errno == EINTR) return 0;
            snprintf(g_last_err, sizeof(g_last_err), "poll failed: %s", strerror(errno));
            return -2;
        }
    }

    int n = SSL_read(conn->ssl, buf, (int)cap);
    if (n > 0) {
        return (int64_t)n;
    }
    int ssl_err = SSL_get_error(conn->ssl, n);
    if (ssl_err == SSL_ERROR_WANT_READ || ssl_err == SSL_ERROR_WANT_WRITE) {
        return 0;
    }
    if (ssl_err == SSL_ERROR_ZERO_RETURN || (ssl_err == SSL_ERROR_SYSCALL && errno == 0)) {
        return -1; /* EOF */
    }
    set_ssl_err("SSL_read");
    return -2;
}

void bp_tls_close(uint64_t handle) {
    if (handle == 0) return;
    bp_tls_conn_t *conn = (bp_tls_conn_t *)(uintptr_t)handle;
    if (conn->ssl) {
        SSL_shutdown(conn->ssl);
        SSL_free(conn->ssl);
    }
    if (conn->ctx) {
        SSL_CTX_free(conn->ctx);
    }
    if (conn->fd >= 0) {
        close(conn->fd);
    }
    free(conn);
}

size_t bp_tls_last_error(uint8_t *buf, size_t cap) {
    if (!buf || cap == 0) return 0;
    size_t n = strlen(g_last_err);
    if (n > cap) n = cap;
    memcpy(buf, g_last_err, n);
    return n;
}
