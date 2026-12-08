#include "plugins.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef FSCAN_PLUGIN_MAX_TIER
#define FSCAN_PLUGIN_MAX_TIER 2
#endif

typedef int (*probe_fn)(const char *ip, uint16_t port, int timeout_ms, char *svc, size_t slen, char *banner,
                        size_t blen);

typedef struct {
    const char *name;
    const char *type;
    const char *ports;
    int tier;
    probe_fn probe;
} plugin_row_t;

int fscan_probe_generic(const char *ip, uint16_t port, int timeout_ms, char *svc, size_t slen, char *banner,
                        size_t blen);
int fscan_probe_ssh(const char *ip, uint16_t port, int timeout_ms, char *svc, size_t slen, char *banner, size_t blen);
int fscan_probe_redis(const char *ip, uint16_t port, int timeout_ms, char *svc, size_t slen, char *banner,
                      size_t blen);
int fscan_probe_http(const char *ip, uint16_t port, int timeout_ms, char *svc, size_t slen, char *banner, size_t blen);
int fscan_probe_ftp(const char *ip, uint16_t port, int timeout_ms, char *svc, size_t slen, char *banner, size_t blen);
int fscan_probe_smtp(const char *ip, uint16_t port, int timeout_ms, char *svc, size_t slen, char *banner, size_t blen);
int fscan_probe_pop3(const char *ip, uint16_t port, int timeout_ms, char *svc, size_t slen, char *banner, size_t blen);
int fscan_probe_imap(const char *ip, uint16_t port, int timeout_ms, char *svc, size_t slen, char *banner, size_t blen);
int fscan_probe_mysql(const char *ip, uint16_t port, int timeout_ms, char *svc, size_t slen, char *banner,
                      size_t blen);
int fscan_probe_memcached(const char *ip, uint16_t port, int timeout_ms, char *svc, size_t slen, char *banner,
                          size_t blen);

#define PG(n, t, p, fn)                                                                                               \
    { n, t, p, 1, fn }
#define P2(n, t, p)                                                                                                     \
    { n, t, p, 2, fscan_probe_generic }

static const plugin_row_t k_plugins[] = {
    PG("ssh", "service", "22,2222,2200", fscan_probe_ssh),
    PG("ftp", "service", "21,2121,990", fscan_probe_ftp),
    PG("redis", "service", "6379,6380,26379", fscan_probe_redis),
    PG("mysql", "service", "3306,3307,33060", fscan_probe_mysql),
    PG("mssql", "service", "1433,1434", fscan_probe_generic),
    PG("postgresql", "service", "5432", fscan_probe_generic),
    PG("mongodb", "service", "27017,27018,27019", fscan_probe_generic),
    PG("memcached", "service", "11211,11212,11213", fscan_probe_memcached),
    PG("ldap", "service", "389,636,3268,3269", fscan_probe_generic),
    PG("smtp", "service", "25,465,587", fscan_probe_smtp),
    PG("pop3", "service", "110,995", fscan_probe_pop3),
    PG("imap", "service", "143,993", fscan_probe_imap),
    PG("telnet", "service", "23,2323", fscan_probe_generic),
    PG("vnc", "service", "5900,5901,5902", fscan_probe_generic),
    PG("smb", "service", "445,139", fscan_probe_generic),
    PG("rdp", "service", "3389", fscan_probe_generic),
    PG("webtitle", "web", "80,443,8080,8443,8000,8888", fscan_probe_http),
    PG("elasticsearch", "service", "9200,9300", fscan_probe_generic),
    PG("kafka", "service", "9092,9093,9094", fscan_probe_generic),
    PG("mqtt", "service", "1883,8883", fscan_probe_generic),
    P2("activemq", "service", "8161,61613,61614,61616"),
    P2("bacnet", "udp", "47808"),
    P2("cassandra", "service", "7000,7001,9042,9160"),
    P2("dns", "udp", "53"),
    P2("dnstcp", "service", "53"),
    P2("findnet", "service", "135"),
    P2("ipmi", "udp", "623"),
    P2("jdwp", "service", "5005,5050,8000,8787"),
    P2("modbus", "service", "502"),
    P2("ms17010", "service", "445"),
    P2("neo4j", "service", "7473,7474,7687"),
    P2("netbios", "service", "137,139"),
    P2("nfs", "service", "2049"),
    P2("oracle", "service", "1521,1522,1525"),
    P2("rabbitmq", "service", "5672,15672,15671"),
    P2("rmi", "service", "1099"),
    P2("rsync", "service", "873"),
    P2("snmp", "udp", "161"),
    P2("tftp", "udp", "69"),
    P2("webpoc", "web", "80,443,8080"),
    P2("zookeeper", "service", "2181"),
};

static const size_t k_plugin_count = sizeof(k_plugins) / sizeof(k_plugins[0]);

int fscan_plugins_enabled(void) {
    return 1;
}

static int port_in_csv(uint16_t port, const char *csv) {
    char buf[256];
    snprintf(buf, sizeof(buf), "%s", csv);
    for (char *tok = strtok(buf, ","); tok; tok = strtok(NULL, ",")) {
        if ((uint16_t)atoi(tok) == port) {
            return 1;
        }
    }
    return 0;
}

static int mode_selects(const char *mode, const char *name) {
    if (!mode || !*mode) {
        return 1;
    }
    if (strcmp(mode, "all") == 0 || strcmp(mode, "icmp") == 0) {
        return strcmp(mode, "icmp") == 0 ? 0 : 1;
    }
    char buf[512];
    snprintf(buf, sizeof(buf), "%s", mode);
    for (char *tok = strtok(buf, ","); tok; tok = strtok(NULL, ",")) {
        while (*tok == ' ') {
            tok++;
        }
        if (strcmp(tok, name) == 0) {
            return 1;
        }
    }
    return 0;
}

int fscan_print_plugin_list(FILE *w) {
    fprintf(w, "Plugin\tType\tDefault ports\tUsage\n");
    for (size_t i = 0; i < k_plugin_count; i++) {
        const plugin_row_t *p = &k_plugins[i];
        if (p->tier > FSCAN_PLUGIN_MAX_TIER) {
            continue;
        }
        fprintf(w, "%s\t%s\t%s\t-m %s\n", p->name, p->type, p->ports, p->name);
    }
    return 0;
}

void fscan_report_service(fscan_output_t *o, const char *target, const char *service, const char *banner);

int fscan_plugins_after_scan(const fscan_config_t *cfg, fscan_output_t *out, const fscan_open_port_t *opens,
                             size_t open_count) {
    if (!cfg->plugins_enabled || open_count == 0) {
        return 0;
    }

    int timeout_ms = cfg->timeout_sec * 1000;
    for (size_t oi = 0; oi < open_count; oi++) {
        const char *ip = opens[oi].ip;
        uint16_t port = opens[oi].port;

        for (size_t pi = 0; pi < k_plugin_count; pi++) {
            const plugin_row_t *p = &k_plugins[pi];
            if (p->tier > FSCAN_PLUGIN_MAX_TIER) {
                continue;
            }
            if (strcmp(p->type, "udp") == 0) {
                continue;
            }
            if (!mode_selects(cfg->scan_mode, p->name)) {
                continue;
            }
            if (!port_in_csv(port, p->ports)) {
                continue;
            }

            char svc[64];
            char banner[512];
            banner[0] = '\0';
            if (p->probe(ip, port, timeout_ms, svc, sizeof(svc), banner, sizeof(banner))) {
                char target[80];
                snprintf(target, sizeof(target), "%s:%u", ip, port);
                fscan_report_service(out, target, svc, banner);
            }
        }
    }
    return 0;
}