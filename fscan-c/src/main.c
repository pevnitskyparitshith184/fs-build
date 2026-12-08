#include "fscan.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
    fscan_config_t cfg;
    int prc = fscan_parse_args(argc, argv, &cfg);
    if (prc != 0) {
        fprintf(stderr, "Target input is empty\n");
        fscan_config_free(&cfg);
        return 1;
    }
    if (!cfg.host_arg) {
        fprintf(stderr, "Target input is empty\n");
        fscan_config_free(&cfg);
        return 1;
    }

    if (!cfg.silent) {
        fscan_print_banner();
    }

    fscan_output_t out;
    fscan_output_init(&out, &cfg);

    if (fscan_expand_targets(cfg.host_arg, &cfg.hosts, &cfg.host_count) != 0) {
        fscan_log_error(&out, "No valid target hosts found after parsing");
        fscan_output_close(&out);
        fscan_config_free(&cfg);
        return 1;
    }

    if (cfg.ports_spec) {
        if (fscan_parse_ports(cfg.ports_spec, &cfg.ports, &cfg.port_count) != 0) {
            fscan_log_error(&out, "Failed to parse ports");
            fscan_output_close(&out);
            fscan_config_free(&cfg);
            return 1;
        }
    } else if (!cfg.alive_only) {
        fscan_default_ports(&cfg.ports, &cfg.port_count);
    }

    if (!cfg.alive_only && cfg.port_count == 0) {
        fscan_log_error(&out, "No ports to scan");
        fscan_output_close(&out);
        fscan_config_free(&cfg);
        return 1;
    }

    int rc = fscan_run_scan(&cfg, &out);
    fscan_output_close(&out);
    fscan_config_free(&cfg);
    return rc == 0 ? 0 : 1;
}