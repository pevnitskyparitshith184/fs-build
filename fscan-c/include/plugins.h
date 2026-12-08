#ifndef FSCAN_PLUGINS_H
#define FSCAN_PLUGINS_H

#include "fscan.h"

#include <arpa/inet.h>
#include <stdio.h>

typedef struct {
    char ip[INET_ADDRSTRLEN];
    uint16_t port;
} fscan_open_port_t;

int fscan_plugins_enabled(void);
int fscan_print_plugin_list(FILE *w);
int fscan_plugins_after_scan(const fscan_config_t *cfg, fscan_output_t *out,
                             const fscan_open_port_t *opens, size_t open_count);

#endif