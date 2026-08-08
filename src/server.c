#include "server.h"

#include "logger.h"
#include "metrics.h"
#include "work_queue.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

typedef struct {
    int worker_id;
    int work_delay_ms;
    work_queue_t *queue;
    server_metrics_t *metrics;
} worker_context_t;

static void trim_newline(char *buffer) {
    size_t len = strlen(buffer);
    while (len > 0 && (buffer[len - 1] == '\n' || buffer[len - 1] == '\r')) {
        buffer[len - 1] = '\0';
        len--;
    }
}

static void write_response(int client_fd, const char *message) {
    size_t length = strlen(message);
    (void)send(client_fd, message, length, 0);
}

static void handle_client(int client_fd, const worker_context_t *ctx) {
    char buffer[256];
    ssize_t bytes_read = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
    if (bytes_read <= 0) {
        close(client_fd);
        return;
    }

    buffer[bytes_read] = '\0';
    trim_newline(buffer);

    int order_id = 0;
    int quantity = 0;
    if (sscanf(buffer, "ORDER %d %d", &order_id, &quantity) != 2 || quantity <= 0) {
        write_response(client_fd, "ERROR invalid request\n");
        log_error("worker=%d invalid_request=\"%s\"", ctx->worker_id, buffer);
        close(client_fd);
        return;
    }

    usleep((useconds_t)ctx->work_delay_ms * 1000U);
    metrics_record_completed(ctx->metrics);

    char response[128];
    snprintf(response,
             sizeof(response),
             "ACCEPTED order=%d quantity=%d worker=%d\n",
             order_id,
             quantity,
             ctx->worker_id);
    write_response(client_fd, response);
    log_info("worker=%d order=%d quantity=%d status=completed",
             ctx->worker_id,
             order_id,
             quantity);
    close(client_fd);
}

static void *worker_main(void *arg) {
    worker_context_t *ctx = arg;
    int client_fd = -1;

    while (work_queue_pop(ctx->queue, &client_fd) == 0) {
        handle_client(client_fd, ctx);
    }

    return NULL;
}

static int create_listener_socket(int port) {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        return -1;
    }

    int reuse = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((unsigned short)port);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(server_fd);
        return -1;
    }

    if (listen(server_fd, 128) < 0) {
        close(server_fd);
        return -1;
    }

    return server_fd;
}

int run_server(const server_config_t *config, volatile sig_atomic_t *stop_flag) {
    int server_fd = create_listener_socket(config->port);
    if (server_fd < 0) {
        perror("create_listener_socket");
        return 1;
    }

    work_queue_t queue;
    if (work_queue_init(&queue, config->queue_size) != 0) {
        log_error("failed to initialize work queue");
        close(server_fd);
        return 1;
    }

    server_metrics_t metrics;
    metrics_init(&metrics);

    pthread_t *workers = calloc((size_t)config->worker_count, sizeof(pthread_t));
    worker_context_t *contexts = calloc((size_t)config->worker_count, sizeof(worker_context_t));
    if (workers == NULL || contexts == NULL) {
        log_error("failed to allocate worker state");
        close(server_fd);
        work_queue_destroy(&queue);
        metrics_destroy(&metrics);
        free(workers);
        free(contexts);
        return 1;
    }

    for (int i = 0; i < config->worker_count; i++) {
        contexts[i].worker_id = i;
        contexts[i].work_delay_ms = config->work_delay_ms;
        contexts[i].queue = &queue;
        contexts[i].metrics = &metrics;
        pthread_create(&workers[i], NULL, worker_main, &contexts[i]);
    }

    log_info("server_started port=%d workers=%d queue_size=%d work_delay_ms=%d",
             config->port,
             config->worker_count,
             config->queue_size,
             config->work_delay_ms);

    while (!(*stop_flag)) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        if (client_fd < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("accept");
            break;
        }

        int status = work_queue_push(&queue, client_fd);
        if (status == 0) {
            metrics_record_accepted(&metrics);
        } else {
            metrics_record_rejected(&metrics);
            write_response(client_fd, "BUSY queue full\n");
            close(client_fd);
        }
    }

    close(server_fd);
    work_queue_shutdown(&queue);
    for (int i = 0; i < config->worker_count; i++) {
        pthread_join(workers[i], NULL);
    }

    unsigned long accepted = 0;
    unsigned long rejected = 0;
    unsigned long completed = 0;
    metrics_snapshot(&metrics, &accepted, &rejected, &completed);
    log_info("server_stopped accepted=%lu rejected=%lu completed=%lu",
             accepted,
             rejected,
             completed);

    metrics_destroy(&metrics);
    work_queue_destroy(&queue);
    free(workers);
    free(contexts);
    return 0;
}
