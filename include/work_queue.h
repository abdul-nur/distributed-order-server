#ifndef WORK_QUEUE_H
#define WORK_QUEUE_H

#include <pthread.h>
#include <stdbool.h>

typedef struct {
    int *items;
    int capacity;
    int size;
    int head;
    int tail;
    bool shutting_down;
    pthread_mutex_t mutex;
    pthread_cond_t not_empty;
    pthread_cond_t not_full;
} work_queue_t;

int work_queue_init(work_queue_t *queue, int capacity);
void work_queue_destroy(work_queue_t *queue);
int work_queue_push(work_queue_t *queue, int client_fd);
int work_queue_pop(work_queue_t *queue, int *client_fd);
void work_queue_shutdown(work_queue_t *queue);

#endif
