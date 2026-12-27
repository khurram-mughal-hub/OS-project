#ifndef ELEVATOROS_GENERATOR_H
#define ELEVATOROS_GENERATOR_H

#include "request_queue.h"

typedef struct {
    RequestQueue *queue;
    int interval_min_sec;
    int interval_max_sec;
} Generator;

void generator_init(Generator *generator, RequestQueue *queue,
                    int interval_min_sec, int interval_max_sec);
void *generator_thread(void *arg);

#endif

