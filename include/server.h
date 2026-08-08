#ifndef SERVER_H
#define SERVER_H

#include <signal.h>

typedef struct {
    int port;
    int worker_count;
    int queue_size;
    int work_delay_ms;
} server_config_t;

int run_server(const server_config_t *config, volatile sig_atomic_t *stop_flag);

#endif
