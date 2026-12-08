#include "fscan.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *dup_string(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (p) {
        memcpy(p, s, n);
    }
    return p;
}

int fscan_parse_args(int argc, char **argv, fscan_config_t *cfg) {
    memset(cfg, 0, sizeof(*cfg));
    cfg->threads = 600;
    cfg->timeout_sec = 3;
    cfg->output_path = dup_string("result.txt");
    cfg->scan_mode = dup_string("all");

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (strcmp(a, "-h") == 0) {
            if (i + 1 >= argc) {
                return -1;
            }
            cfg->host_arg = dup_string(argv[++i]);
        } else if (strcmp(a, "-p") == 0) {
            if (i + 1 >= argc) {
                return -1;
            }
            free(cfg->ports_spec);
            cfg->ports_spec = dup_string(argv[++i]);
        } else if (strcmp(a, "-t") == 0) {
            if (i + 1 >= argc) {
                return -1;
            }
            cfg->threads = atoi(argv[++i]);
        } else if (strcmp(a, "-time") == 0) {
            if (i + 1 >= argc) {
                return -1;
            }
            cfg->timeout_sec = atoi(argv[++i]);
        } else if (strcmp(a, "-o") == 0) {
            if (i + 1 >= argc) {
                return -1;
            }
            free(cfg->output_path);
            cfg->output_path = dup_string(argv[++i]);
        } else if (strcmp(a, "-silent") == 0) {
            cfg->silent = true;
        } else if (strcmp(a, "-np") == 0) {
            cfg->no_ping = true;
        } else if (strcmp(a, "-ao") == 0) {
            cfg->alive_only = true;
        } else if (strcmp(a, "-no") == 0) {
            cfg->no_save = true;
        } else if (strcmp(a, "-m") == 0) {
            if (i + 1 >= argc) {
                return -1;
            }
            free(cfg->scan_mode);
            cfg->scan_mode = dup_string(argv[++i]);
        } else if (strcmp(a, "-list-plugins") == 0) {
            cfg->list_plugins = true;
        } else if (a[0] == '-') {
            return -2;
        }
    }

    if (cfg->threads < 1) {
        cfg->threads = 1;
    }
    if (cfg->timeout_sec < 1) {
        cfg->timeout_sec = 1;
    }
    return 0;
}

void fscan_config_free(fscan_config_t *cfg) {
    free(cfg->hosts);
    free(cfg->ports);
    free(cfg->output_path);
    free(cfg->host_arg);
    free(cfg->ports_spec);
    free(cfg->scan_mode);
    memset(cfg, 0, sizeof(*cfg));
}