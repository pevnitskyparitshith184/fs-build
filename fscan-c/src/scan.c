#include "fscan.h"
#include "plugins.h"

#include <arpa/inet.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct {
    uint32_t host;
    uint16_t port;
} scan_task_t;

typedef struct {
    const fscan_config_t *cfg;
    fscan_output_t *out;
    scan_task_t *tasks;
    size_t task_count;
    atomic_size_t next;
    fscan_open_port_t *opens;
    size_t open_count;
    size_t open_cap;
    pthread_mutex_t open_mu;
} scan_ctx_t;

static void record_open(scan_ctx_t *ctx, const char *ip, uint16_t port) {
    pthread_mutex_lock(&ctx->open_mu);
    if (ctx->open_count >= ctx->open_cap) {
        size_t ncap = ctx->open_cap ? ctx->open_cap * 2 : 128;
        fscan_open_port_t *n = realloc(ctx->opens, ncap * sizeof(*n));
        if (!n) {
            pthread_mutex_unlock(&ctx->open_mu);
            return;
        }
        ctx->opens = n;
        ctx->open_cap = ncap;
    }
    snprintf(ctx->opens[ctx->open_count].ip, sizeof(ctx->opens[ctx->open_count].ip), "%s", ip);
    ctx->opens[ctx->open_count].port = port;
    ctx->open_count++;
    pthread_mutex_unlock(&ctx->open_mu);
}

typedef struct {
    scan_ctx_t *ctx;
    bool *alive;
} worker_arg_t;

static void filter_alive(const fscan_config_t *cfg, fscan_output_t *out, bool *alive) {
    int timeout_ms = cfg->timeout_sec * 1000;
    bool icmp_ok = (geteuid() == 0);

    if (!icmp_ok && !cfg->no_ping) {
        fscan_log_info(out, "ICMP ping skipped (need root); scanning all targets");
    }

    for (size_t i = 0; i < cfg->host_count; i++) {
        alive[i] = true;
        if (cfg->no_ping) {
            continue;
        }
        if (!icmp_ok) {
            continue;
        }
        char ip[INET_ADDRSTRLEN];
        fscan_u32_to_str(cfg->hosts[i], ip, sizeof(ip));
        char proto[16] = "icmp";
        if (fscan_icmp_alive(cfg->hosts[i], timeout_ms, proto, sizeof(proto))) {
            alive[i] = true;
            if (cfg->alive_only ||
                (cfg->scan_mode && strcmp(cfg->scan_mode, "icmp") == 0)) {
                fscan_report_alive(out, ip, proto);
            }
        } else {
            alive[i] = false;
        }
    }
}

static void *worker_thread(void *arg) {
    worker_arg_t *wa = arg;
    scan_ctx_t *ctx = wa->ctx;
    int timeout_ms = ctx->cfg->timeout_sec * 1000;

    for (;;) {
        size_t idx = atomic_fetch_add(&ctx->next, 1);
        if (idx >= ctx->task_count) {
            break;
        }
        scan_task_t t = ctx->tasks[idx];
        if (!wa->alive[t.host]) {
            continue;
        }
        char ip[INET_ADDRSTRLEN];
        fscan_u32_to_str(ctx->cfg->hosts[t.host], ip, sizeof(ip));
        if (fscan_tcp_open(ip, t.port, timeout_ms) == 1) {
            fscan_report_port(ctx->out, ip, t.port);
            record_open(ctx, ip, t.port);
        }
    }
    return NULL;
}

int fscan_run_scan(const fscan_config_t *cfg, fscan_output_t *out) {
    if (!cfg->host_count) {
        return -1;
    }

    bool *alive = calloc(cfg->host_count, sizeof(bool));
    if (!alive) {
        return -1;
    }
    filter_alive(cfg, out, alive);

    if (cfg->alive_only || strcmp(cfg->scan_mode, "icmp") == 0) {
        free(alive);
        return 0;
    }

    size_t alive_count = 0;
    for (size_t i = 0; i < cfg->host_count; i++) {
        if (alive[i]) {
            alive_count++;
        }
    }
    if (alive_count == 0) {
        fscan_log_info(out, "No alive hosts found");
        free(alive);
        return 0;
    }

    scan_task_t *tasks = NULL;
    size_t task_count = alive_count * cfg->port_count;
    tasks = malloc(task_count * sizeof(scan_task_t));
    if (!tasks) {
        free(alive);
        return -1;
    }

    size_t k = 0;
    for (size_t hi = 0; hi < cfg->host_count; hi++) {
        if (!alive[hi]) {
            continue;
        }
        for (size_t pi = 0; pi < cfg->port_count; pi++) {
            tasks[k].host = (uint32_t)hi;
            tasks[k].port = cfg->ports[pi];
            k++;
        }
    }

    scan_ctx_t ctx = {
        .cfg = cfg,
        .out = out,
        .tasks = tasks,
        .task_count = task_count,
        .next = 0,
        .opens = NULL,
        .open_count = 0,
        .open_cap = 0,
    };
    pthread_mutex_init(&ctx.open_mu, NULL);

    int nworkers = cfg->threads;
    if ((size_t)nworkers > task_count) {
        nworkers = (int)task_count;
    }
    if (nworkers < 1) {
        nworkers = 1;
    }

    pthread_t *threads = calloc((size_t)nworkers, sizeof(pthread_t));
    worker_arg_t *wargs = calloc((size_t)nworkers, sizeof(worker_arg_t));
    if (!threads || !wargs) {
        free(tasks);
        free(alive);
        free(threads);
        free(wargs);
        return -1;
    }

    fscan_log_info(out, "Starting port scan: %zu hosts, %zu ports, threads=%d", alive_count, cfg->port_count,
                   nworkers);

    for (int i = 0; i < nworkers; i++) {
        wargs[i].ctx = &ctx;
        wargs[i].alive = alive;
        pthread_create(&threads[i], NULL, worker_thread, &wargs[i]);
    }
    for (int i = 0; i < nworkers; i++) {
        pthread_join(threads[i], NULL);
    }

    if (cfg->plugins_enabled && ctx.open_count > 0 && strcmp(cfg->scan_mode, "icmp") != 0) {
        fscan_plugins_after_scan(cfg, out, ctx.opens, ctx.open_count);
    }

    pthread_mutex_destroy(&ctx.open_mu);
    free(ctx.opens);
    free(tasks);
    free(alive);
    free(threads);
    free(wargs);
    return 0;
}