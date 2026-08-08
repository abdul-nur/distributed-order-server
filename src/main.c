#include "server.h"

#include "logger.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static volatile sig_atomic_t g_stop_flag = 0;

static void handle_signal(int signo) {
    (void)signo;
    g_stop_flag = 1;
}

static void print_usage(const char *program_name) {
    fprintf(stderr,
            "Usage: %s [--port N] [--workers N] [--queue-size N] [--work-delay-ms N]\n",
            program_name);
}

static int parse_int_arg(const char *flag, const char *value) {
    char *end = NULL;
    long parsed = strtol(value, &end, 10);
    if (end == value || *end != '\0' || parsed <= 0) {
        fprintf(stderr, "Invalid value for %s: %s\n", flag, value);
        exit(EXIT_FAILURE);
    }
    return (int)parsed;
}

int main(int argc, char **argv) {
    server_config_t config = {
        .port = 9090,
        .worker_count = 4,
        .queue_size = 16,
        .work_delay_ms = 75,
    };

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--port") == 0 && i + 1 < argc) {
            config.port = parse_int_arg("--port", argv[++i]);
        } else if (strcmp(argv[i], "--workers") == 0 && i + 1 < argc) {
            config.worker_count = parse_int_arg("--workers", argv[++i]);
        } else if (strcmp(argv[i], "--queue-size") == 0 && i + 1 < argc) {
            config.queue_size = parse_int_arg("--queue-size", argv[++i]);
        } else if (strcmp(argv[i], "--work-delay-ms") == 0 && i + 1 < argc) {
            config.work_delay_ms = parse_int_arg("--work-delay-ms", argv[++i]);
        } else {
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }
    }

    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    log_info("starting distributed order server");
    return run_server(&config, &g_stop_flag);
}
