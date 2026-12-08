#ifndef FSCAN_H
#define FSCAN_H

#include <stdio.h>
#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define FSCAN_GO_VERSION "2.2.2"
#ifndef FSCAN_VERSION
#define FSCAN_VERSION "0.1.0-mvp"
#endif

typedef struct {
    uint32_t *hosts;
    size_t host_count;

    uint16_t *ports;
    size_t port_count;

    int threads;
    int timeout_sec;
    char *output_path;
    char *host_arg;
    char *ports_spec;
    char *scan_mode;

    bool silent;
    bool list_plugins;
    bool plugins_enabled;
    bool no_ping;
    bool alive_only;
    bool no_save;
} fscan_config_t;

int fscan_parse_args(int argc, char **argv, fscan_config_t *cfg);
void fscan_config_free(fscan_config_t *cfg);

int fscan_expand_targets(const char *spec, uint32_t **out_hosts, size_t *out_count);
int fscan_parse_ports(const char *spec, uint16_t **out_ports, size_t *out_count);
void fscan_default_ports(uint16_t **out_ports, size_t *out_count);

void fscan_print_banner(void);

int fscan_icmp_alive(uint32_t host, int timeout_ms, char *proto_out, size_t proto_len);
int fscan_tcp_open(const char *ip_str, uint16_t port, int timeout_ms);

typedef struct {
    pthread_mutex_t mu;
    FILE *out_file;
    bool no_save;
    bool silent;
    size_t open_ports;
} fscan_output_t;

void fscan_output_init(fscan_output_t *o, const fscan_config_t *cfg);
void fscan_output_close(fscan_output_t *o);

void fscan_log_info(fscan_output_t *o, const char *fmt, ...)
    __attribute__((format(printf, 2, 3)));
void fscan_log_error(fscan_output_t *o, const char *fmt, ...)
    __attribute__((format(printf, 2, 3)));
void fscan_report_port(fscan_output_t *o, const char *ip_str, uint16_t port);
void fscan_report_alive(fscan_output_t *o, const char *ip_str, const char *proto);
void fscan_report_service(fscan_output_t *o, const char *target, const char *service, const char *banner);

int fscan_run_scan(const fscan_config_t *cfg, fscan_output_t *out);

int fscan_tcp_dialog(const char *ip_str, uint16_t port, int timeout_ms, const void *sendbuf, size_t sendlen,
                     char *recvbuf, size_t recvlen);

void fscan_u32_to_str(uint32_t host, char *buf, size_t len);

#endif