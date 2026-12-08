#include "fscan.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void fscan_print_banner(void) {
    printf("   ___                              _\n");
    printf("  / _ \\     ___  ___ _ __ __ _  ___| | __\n");
    printf(" / /_\\/____/ __|/ __| '__/ _` |/ __| |/ /\n");
    printf("/ /_\\\\_____\\__ \\ (__| | | (_| | (__|   <\n");
    printf("\\____/     |___/\\___|_|  \\__,_|\\___|_|\\_\\\n");
#ifndef FSCAN_FLAVOR_NAME
#define FSCAN_FLAVOR_NAME "lite"
#endif
    printf("              fscan-%s-c %s (fs-build %s)\n\n", FSCAN_FLAVOR_NAME, FSCAN_VERSION,
           FSCAN_GO_VERSION);
}

void fscan_output_init(fscan_output_t *o, const fscan_config_t *cfg) {
    memset(o, 0, sizeof(*o));
    pthread_mutex_init(&o->mu, NULL);
    o->no_save = cfg->no_save;
    o->silent = cfg->silent;
    if (!cfg->no_save && cfg->output_path) {
        o->out_file = fopen(cfg->output_path, "w");
    }
}

void fscan_output_close(fscan_output_t *o) {
    pthread_mutex_lock(&o->mu);
    if (o->out_file) {
        if (o->open_ports > 0) {
            /* section already written incrementally */
        }
        fclose(o->out_file);
        o->out_file = NULL;
    }
    pthread_mutex_unlock(&o->mu);
    pthread_mutex_destroy(&o->mu);
}

static void vlog(fscan_output_t *o, const char *prefix, const char *fmt, va_list ap) {
    if (o->silent) {
        return;
    }
    pthread_mutex_lock(&o->mu);
    fprintf(stdout, "%s ", prefix);
    vfprintf(stdout, fmt, ap);
    fprintf(stdout, "\n");
    fflush(stdout);
    pthread_mutex_unlock(&o->mu);
}

void fscan_log_info(fscan_output_t *o, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vlog(o, "[*]", fmt, ap);
    va_end(ap);
}

void fscan_log_error(fscan_output_t *o, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vlog(o, "[-]", fmt, ap);
    va_end(ap);
}

void fscan_report_alive(fscan_output_t *o, const char *ip_str, const char *proto) {
    fscan_log_info(o, "%s alive (protocol: %s)", ip_str, proto);
}

void fscan_report_service(fscan_output_t *o, const char *target, const char *service, const char *banner) {
    fscan_log_info(o, "Service identified: %s, Banner: %s", service, banner && banner[0] ? banner : "-");

    pthread_mutex_lock(&o->mu);
    if (o->out_file) {
        fprintf(o->out_file, "%s [%s] %s\n", target, service, banner && banner[0] ? banner : "");
        fflush(o->out_file);
    }
    pthread_mutex_unlock(&o->mu);
}

void fscan_report_port(fscan_output_t *o, const char *ip_str, uint16_t port) {
    char addr[64];
    snprintf(addr, sizeof(addr), "%s:%u", ip_str, port);

    fscan_log_info(o, "Port open %s", addr);

    pthread_mutex_lock(&o->mu);
    if (o->out_file) {
        if (o->open_ports == 0) {
            fprintf(o->out_file, "# Ports\n");
        }
        fprintf(o->out_file, "%s\n", addr);
        fflush(o->out_file);
        o->open_ports++;
    }
    pthread_mutex_unlock(&o->mu);
}