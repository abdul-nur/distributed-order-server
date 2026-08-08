#include "metrics.h"

void metrics_init(server_metrics_t *metrics) {
    metrics->accepted = 0;
    metrics->rejected = 0;
    metrics->completed = 0;
    pthread_mutex_init(&metrics->mutex, NULL);
}

void metrics_destroy(server_metrics_t *metrics) {
    pthread_mutex_destroy(&metrics->mutex);
}

void metrics_record_accepted(server_metrics_t *metrics) {
    pthread_mutex_lock(&metrics->mutex);
    metrics->accepted++;
    pthread_mutex_unlock(&metrics->mutex);
}

void metrics_record_rejected(server_metrics_t *metrics) {
    pthread_mutex_lock(&metrics->mutex);
    metrics->rejected++;
    pthread_mutex_unlock(&metrics->mutex);
}

void metrics_record_completed(server_metrics_t *metrics) {
    pthread_mutex_lock(&metrics->mutex);
    metrics->completed++;
    pthread_mutex_unlock(&metrics->mutex);
}

void metrics_snapshot(server_metrics_t *metrics,
                      unsigned long *accepted,
                      unsigned long *rejected,
                      unsigned long *completed) {
    pthread_mutex_lock(&metrics->mutex);
    *accepted = metrics->accepted;
    *rejected = metrics->rejected;
    *completed = metrics->completed;
    pthread_mutex_unlock(&metrics->mutex);
}
