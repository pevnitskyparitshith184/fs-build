#include "fscan.h"

#include <arpa/inet.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int append_host(uint32_t **hosts, size_t *count, size_t *cap, uint32_t h) {
    for (size_t i = 0; i < *count; i++) {
        if ((*hosts)[i] == h) {
            return 0;
        }
    }
    if (*count >= *cap) {
        size_t ncap = *cap ? *cap * 2 : 256;
        uint32_t *n = realloc(*hosts, ncap * sizeof(uint32_t));
        if (!n) {
            return -1;
        }
        *hosts = n;
        *cap = ncap;
    }
    (*hosts)[(*count)++] = h;
    return 0;
}

static int parse_ipv4_octets(const char *s, uint8_t o[4]) {
    unsigned parts[4];
    int n = 0;
    const char *p = s;
    while (n < 4) {
        char *end;
        unsigned long v = strtoul(p, &end, 10);
        if (end == p || v > 255) {
            return -1;
        }
        parts[n++] = (unsigned)v;
        if (n == 4) {
            if (*end != '\0') {
                return -1;
            }
            break;
        }
        if (*end != '.') {
            return -1;
        }
        p = end + 1;
    }
    for (int i = 0; i < 4; i++) {
        o[i] = (uint8_t)parts[i];
    }
    return 0;
}

static uint32_t ipv4_to_u32(const uint8_t o[4]) {
    return ((uint32_t)o[0] << 24) | ((uint32_t)o[1] << 16) | ((uint32_t)o[2] << 8) | o[3];
}

static int expand_cidr(const char *cidr, uint32_t **hosts, size_t *count, size_t *cap) {
    char *slash = strchr(cidr, '/');
    if (!slash) {
        return -1;
    }
    *slash = '\0';
    int prefix = atoi(slash + 1);
    if (prefix < 0 || prefix > 32) {
        return -1;
    }

    uint8_t o[4];
    if (parse_ipv4_octets(cidr, o) != 0) {
        return -1;
    }
    uint32_t base = ipv4_to_u32(o);
    uint32_t mask = prefix == 0 ? 0 : (0xffffffffu << (32 - prefix));
    uint32_t start = base & mask;
    uint32_t end = start | (~mask);

    if (prefix <= 30) {
        start++;
        end--;
    }

    for (uint32_t h = start; h <= end; h++) {
        if (append_host(hosts, count, cap, h) != 0) {
            return -1;
        }
    }
    return 0;
}

static int expand_range(const char *spec, uint32_t **hosts, size_t *count, size_t *cap) {
    const char *dash = strchr(spec, '-');
    if (!dash) {
        return -1;
    }
    char start_buf[64], end_buf[64];
    size_t l = (size_t)(dash - spec);
    if (l >= sizeof(start_buf)) {
        return -1;
    }
    memcpy(start_buf, spec, l);
    start_buf[l] = '\0';
    snprintf(end_buf, sizeof(end_buf), "%s", dash + 1);

    uint8_t s[4], e[4];
    if (parse_ipv4_octets(start_buf, s) != 0 || parse_ipv4_octets(end_buf, e) != 0) {
        return -1;
    }
    uint32_t lo = ipv4_to_u32(s);
    uint32_t hi = ipv4_to_u32(e);
    if (lo > hi) {
        return -1;
    }
    for (uint32_t h = lo; h <= hi; h++) {
        if (append_host(hosts, count, cap, h) != 0) {
            return -1;
        }
    }
    return 0;
}

static int expand_single_host(const char *host, uint32_t **hosts, size_t *count, size_t *cap) {
    uint8_t o[4];
    if (parse_ipv4_octets(host, o) != 0) {
        return -1;
    }
    return append_host(hosts, count, cap, ipv4_to_u32(o));
}

static int expand_token(const char *tok, uint32_t **hosts, size_t *count, size_t *cap) {
    if (strchr(tok, '/')) {
        char *buf = strdup(tok);
        if (!buf) {
            return -1;
        }
        int rc = expand_cidr(buf, hosts, count, cap);
        free(buf);
        return rc;
    }
    if (strchr(tok, '-')) {
        return expand_range(tok, hosts, count, cap);
    }
    return expand_single_host(tok, hosts, count, cap);
}

int fscan_expand_targets(const char *spec, uint32_t **out_hosts, size_t *out_count) {
    *out_hosts = NULL;
    *out_count = 0;
    if (!spec || !*spec) {
        return -1;
    }

    char *buf = strdup(spec);
    if (!buf) {
        return -1;
    }

    size_t cap = 0;
    for (char *tok = strtok(buf, ","); tok; tok = strtok(NULL, ",")) {
        while (*tok && isspace((unsigned char)*tok)) {
            tok++;
        }
        char *end = tok + strlen(tok);
        while (end > tok && isspace((unsigned char)end[-1])) {
            end--;
        }
        *end = '\0';
        if (!*tok) {
            continue;
        }
        if (expand_token(tok, out_hosts, out_count, &cap) != 0) {
            free(buf);
            free(*out_hosts);
            *out_hosts = NULL;
            *out_count = 0;
            return -1;
        }
    }
    free(buf);

    if (*out_count == 0) {
        return -1;
    }
    return 0;
}