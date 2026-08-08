#include "work_queue.h"

#include <stdlib.h>

int work_queue_init(work_queue_t *queue, int capacity) {
    if (capacity <= 0) {
        return -1;
    }

    queue->items = calloc((size_t)capacity, sizeof(int));
    if (queue->items == NULL) {
        return -1;
    }

    queue->capacity = capacity;
    queue->size = 0;
    queue->head = 0;
    queue->tail = 0;
    queue->shutting_down = false;
    pthread_mutex_init(&queue->mutex, NULL);
    pthread_cond_init(&queue->not_empty, NULL);
    pthread_cond_init(&queue->not_full, NULL);
    return 0;
}

void work_queue_destroy(work_queue_t *queue) {
    free(queue->items);
    pthread_mutex_destroy(&queue->mutex);
    pthread_cond_destroy(&queue->not_empty);
    pthread_cond_destroy(&queue->not_full);
}

int work_queue_push(work_queue_t *queue, int client_fd) {
    int status = 0;

    pthread_mutex_lock(&queue->mutex);
    if (queue->shutting_down) {
        status = -1;
    } else if (queue->size == queue->capacity) {
        status = 1;
    } else {
        queue->items[queue->tail] = client_fd;
        queue->tail = (queue->tail + 1) % queue->capacity;
        queue->size++;
        pthread_cond_signal(&queue->not_empty);
    }
    pthread_mutex_unlock(&queue->mutex);

    return status;
}

int work_queue_pop(work_queue_t *queue, int *client_fd) {
    pthread_mutex_lock(&queue->mutex);
    while (queue->size == 0 && !queue->shutting_down) {
        pthread_cond_wait(&queue->not_empty, &queue->mutex);
    }

    if (queue->size == 0 && queue->shutting_down) {
        pthread_mutex_unlock(&queue->mutex);
        return -1;
    }

    *client_fd = queue->items[queue->head];
    queue->head = (queue->head + 1) % queue->capacity;
    queue->size--;
    pthread_cond_signal(&queue->not_full);
    pthread_mutex_unlock(&queue->mutex);
    return 0;
}

void work_queue_shutdown(work_queue_t *queue) {
    pthread_mutex_lock(&queue->mutex);
    queue->shutting_down = true;
    pthread_cond_broadcast(&queue->not_empty);
    pthread_cond_broadcast(&queue->not_full);
    pthread_mutex_unlock(&queue->mutex);
}
