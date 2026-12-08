#include "fscan.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

int fscan_tcp_dialog(const char *ip_str, uint16_t port, int timeout_ms, const void *sendbuf, size_t sendlen,
                     char *recvbuf, size_t recvlen);

static void strip_crlf(char *s) {
    if (!s) {
        return;
    }
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r' || isspace((unsigned char)s[n - 1]))) {
        s[--n] = '\0';
    }
}

int fscan_probe_generic(const char *ip, uint16_t port, int timeout_ms, char *svc, size_t slen, char *banner,
                        size_t blen) {
    snprintf(svc, slen, "tcp");
    return fscan_tcp_dialog(ip, port, timeout_ms, NULL, 0, banner, blen) > 0 ? 1 : 0;
}

int fscan_probe_ssh(const char *ip, uint16_t port, int timeout_ms, char *svc, size_t slen, char *banner,
                    size_t blen) {
    snprintf(svc, slen, "ssh");
    if (fscan_tcp_dialog(ip, port, timeout_ms, NULL, 0, banner, blen) <= 0) {
        return 0;
    }
    return strncmp(banner, "SSH-", 4) == 0 ? 1 : 0;
}

int fscan_probe_redis(const char *ip, uint16_t port, int timeout_ms, char *svc, size_t slen, char *banner,
                      size_t blen) {
    snprintf(svc, slen, "redis");
    static const char ping[] = "*1\r\n$4\r\nPING\r\n";
    if (fscan_tcp_dialog(ip, port, timeout_ms, ping, sizeof(ping) - 1, banner, blen) <= 0) {
        return 0;
    }
    return strstr(banner, "PONG") != NULL || strstr(banner, "+PONG") != NULL ? 1 : 0;
}

int fscan_probe_http(const char *ip, uint16_t port, int timeout_ms, char *svc, size_t slen, char *banner,
                     size_t blen) {
    snprintf(svc, slen, "http");
    static const char req[] = "GET / HTTP/1.0\r\nHost: localhost\r\n\r\n";
    if (fscan_tcp_dialog(ip, port, timeout_ms, req, sizeof(req) - 1, banner, blen) <= 0) {
        return 0;
    }
    return strstr(banner, "HTTP/") != NULL ? 1 : 0;
}

int fscan_probe_ftp(const char *ip, uint16_t port, int timeout_ms, char *svc, size_t slen, char *banner, size_t blen) {
    snprintf(svc, slen, "ftp");
    if (fscan_tcp_dialog(ip, port, timeout_ms, NULL, 0, banner, blen) <= 0) {
        return 0;
    }
    strip_crlf(banner);
    return banner[0] == '2' ? 1 : 0;
}

int fscan_probe_smtp(const char *ip, uint16_t port, int timeout_ms, char *svc, size_t slen, char *banner, size_t blen) {
    snprintf(svc, slen, "smtp");
    if (fscan_tcp_dialog(ip, port, timeout_ms, NULL, 0, banner, blen) <= 0) {
        return 0;
    }
    return banner[0] == '2' ? 1 : 0;
}

int fscan_probe_pop3(const char *ip, uint16_t port, int timeout_ms, char *svc, size_t slen, char *banner, size_t blen) {
    snprintf(svc, slen, "pop3");
    if (fscan_tcp_dialog(ip, port, timeout_ms, NULL, 0, banner, blen) <= 0) {
        return 0;
    }
    return banner[0] == '+' ? 1 : 0;
}

int fscan_probe_imap(const char *ip, uint16_t port, int timeout_ms, char *svc, size_t slen, char *banner, size_t blen) {
    snprintf(svc, slen, "imap");
    if (fscan_tcp_dialog(ip, port, timeout_ms, NULL, 0, banner, blen) <= 0) {
        return 0;
    }
    return strstr(banner, "OK") != NULL ? 1 : 0;
}

int fscan_probe_mysql(const char *ip, uint16_t port, int timeout_ms, char *svc, size_t slen, char *banner,
                      size_t blen) {
    snprintf(svc, slen, "mysql");
    if (fscan_tcp_dialog(ip, port, timeout_ms, NULL, 0, banner, blen) <= 0) {
        return 0;
    }
    return (unsigned char)banner[0] == 0x0a || banner[0] == (char)0xff ? 1 : 0;
}

int fscan_probe_memcached(const char *ip, uint16_t port, int timeout_ms, char *svc, size_t slen, char *banner,
                          size_t blen) {
    snprintf(svc, slen, "memcached");
    static const char st[] = "stats\r\n";
    if (fscan_tcp_dialog(ip, port, timeout_ms, st, sizeof(st) - 1, banner, blen) <= 0) {
        return 0;
    }
    return strstr(banner, "STAT") != NULL ? 1 : 0;
}