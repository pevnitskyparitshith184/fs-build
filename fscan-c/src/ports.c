#include "fscan.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

static int cmp_u16(const void *a, const void *b) {
    uint16_t x = *(const uint16_t *)a;
    uint16_t y = *(const uint16_t *)b;
    return (x > y) - (x < y);
}

static int append_port(uint16_t **ports, size_t *count, size_t *cap, uint16_t p) {
    if (p == 0) {
        return -1;
    }
    for (size_t i = 0; i < *count; i++) {
        if ((*ports)[i] == p) {
            return 0;
        }
    }
    if (*count >= *cap) {
        size_t ncap = *cap ? *cap * 2 : 64;
        uint16_t *n = realloc(*ports, ncap * sizeof(uint16_t));
        if (!n) {
            return -1;
        }
        *ports = n;
        *cap = ncap;
    }
    (*ports)[(*count)++] = p;
    return 0;
}

static int parse_port_token(const char *tok, uint16_t **ports, size_t *count, size_t *cap) {
    char *end = NULL;
    long lo = strtol(tok, &end, 10);
    if (end == tok || lo < 1 || lo > 65535) {
        return -1;
    }
    if (*end == '-') {
        const char *hi_start = end + 1;
        long hi = strtol(hi_start, &end, 10);
        if (end == hi_start || *end != '\0' || hi < lo || hi > 65535) {
            return -1;
        }
        for (long p = lo; p <= hi; p++) {
            if (append_port(ports, count, cap, (uint16_t)p) != 0) {
                return -1;
            }
        }
        return 0;
    }
    if (*end != '\0') {
        return -1;
    }
    return append_port(ports, count, cap, (uint16_t)lo);
}

int fscan_parse_ports(const char *spec, uint16_t **out_ports, size_t *out_count) {
    *out_ports = NULL;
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
        if (parse_port_token(tok, out_ports, out_count, &cap) != 0) {
            free(buf);
            free(*out_ports);
            *out_ports = NULL;
            *out_count = 0;
            return -1;
        }
    }
    free(buf);

    if (*out_count == 0) {
        return -1;
    }
    qsort(*out_ports, *out_count, sizeof(uint16_t), cmp_u16);
    return 0;
}