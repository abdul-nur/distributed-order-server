#include <arpa/inet.h>
#include <netdb.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

typedef struct {
    const char *host;
    int port;
    int start_order_id;
    int request_count;
    int successes;
} client_task_t;

static int connect_to_server(const char *host, int port) {
    int client_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (client_fd < 0) {
        return -1;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((unsigned short)port);
    if (inet_pton(AF_INET, host, &addr.sin_addr) <= 0) {
        close(client_fd);
        return -1;
    }

    if (connect(client_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(client_fd);
        return -1;
    }

    return client_fd;
}

static void *run_client_task(void *arg) {
    client_task_t *task = arg;

    for (int i = 0; i < task->request_count; i++) {
        int client_fd = connect_to_server(task->host, task->port);
        if (client_fd < 0) {
            continue;
        }

        char request[128];
        snprintf(request,
                 sizeof(request),
                 "ORDER %d %d\n",
                 task->start_order_id + i,
                 (i % 5) + 1);
        send(client_fd, request, strlen(request), 0);

        char response[128];
        ssize_t n = recv(client_fd, response, sizeof(response) - 1, 0);
        if (n > 0) {
            response[n] = '\0';
            if (strstr(response, "ACCEPTED") != NULL) {
                task->successes++;
            }
        }

        close(client_fd);
    }

    return NULL;
}

static void print_usage(const char *program_name) {
    fprintf(stderr,
            "Usage: %s [--host IP] [--port N] [--requests N] [--concurrency N]\n",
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
    const char *host = "127.0.0.1";
    int port = 9090;
    int requests = 20;
    int concurrency = 4;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--host") == 0 && i + 1 < argc) {
            host = argv[++i];
        } else if (strcmp(argv[i], "--port") == 0 && i + 1 < argc) {
            port = parse_int_arg("--port", argv[++i]);
        } else if (strcmp(argv[i], "--requests") == 0 && i + 1 < argc) {
            requests = parse_int_arg("--requests", argv[++i]);
        } else if (strcmp(argv[i], "--concurrency") == 0 && i + 1 < argc) {
            concurrency = parse_int_arg("--concurrency", argv[++i]);
        } else {
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }
    }

    pthread_t *threads = calloc((size_t)concurrency, sizeof(pthread_t));
    client_task_t *tasks = calloc((size_t)concurrency, sizeof(client_task_t));
    if (threads == NULL || tasks == NULL) {
        fprintf(stderr, "Failed to allocate client state\n");
        free(threads);
        free(tasks);
        return EXIT_FAILURE;
    }

    int base_requests = requests / concurrency;
    int extra = requests % concurrency;
    int next_order_id = 1000;

    for (int i = 0; i < concurrency; i++) {
        tasks[i].host = host;
        tasks[i].port = port;
        tasks[i].start_order_id = next_order_id;
        tasks[i].request_count = base_requests + (i < extra ? 1 : 0);
        tasks[i].successes = 0;
        next_order_id += tasks[i].request_count;
        pthread_create(&threads[i], NULL, run_client_task, &tasks[i]);
    }

    int total_successes = 0;
    for (int i = 0; i < concurrency; i++) {
        pthread_join(threads[i], NULL);
        total_successes += tasks[i].successes;
    }

    printf("Completed load test: requested=%d accepted=%d concurrency=%d\n",
           requests,
           total_successes,
           concurrency);

    free(threads);
    free(tasks);
    return 0;
}
