#ifndef ELEVATOROS_GENERATOR_H
#define ELEVATOROS_GENERATOR_H

#include <signal.h>
#include "request_queue.h"

typedef struct {
    RequestQueue *queue;
    int interval_min_sec;
    int interval_max_sec;
    volatile sig_atomic_t *running;
    volatile sig_atomic_t *paused;
} Generator;

void generator_init(Generator *generator, RequestQueue *queue,
                    int interval_min_sec, int interval_max_sec);
void generator_set_running(Generator *generator, volatile sig_atomic_t *running);
void generator_set_paused(Generator *generator, volatile sig_atomic_t *paused);
void *generator_thread(void *arg);

#endif

