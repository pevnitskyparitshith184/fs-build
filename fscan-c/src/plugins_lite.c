#include "plugins.h"

int fscan_plugins_enabled(void) {
    return 0;
}

int fscan_print_plugin_list(FILE *w) {
    (void)w;
    return -1;
}

int fscan_plugins_after_scan(const fscan_config_t *cfg, fscan_output_t *out,
                             const fscan_open_port_t *opens, size_t open_count) {
    (void)cfg;
    (void)out;
    (void)opens;
    (void)open_count;
    return 0;
}