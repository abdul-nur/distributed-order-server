#ifndef METRICS_H
#define METRICS_H

#include <pthread.h>

typedef struct {
    unsigned long accepted;
    unsigned long rejected;
    unsigned long completed;
    pthread_mutex_t mutex;
} server_metrics_t;

void metrics_init(server_metrics_t *metrics);
void metrics_destroy(server_metrics_t *metrics);
void metrics_record_accepted(server_metrics_t *metrics);
void metrics_record_rejected(server_metrics_t *metrics);
void metrics_record_completed(server_metrics_t *metrics);
void metrics_snapshot(server_metrics_t *metrics,
                      unsigned long *accepted,
                      unsigned long *rejected,
                      unsigned long *completed);

#endif
