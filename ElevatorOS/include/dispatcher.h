#ifndef ELEVATOROS_DISPATCHER_H
#define ELEVATOROS_DISPATCHER_H

#include "request_queue.h"
#include "scheduler.h"

typedef struct {
    Scheduler *scheduler;
    RequestQueue *queue;
} Dispatcher;

void dispatcher_init(Dispatcher *dispatcher, Scheduler *scheduler,
                     RequestQueue *queue);
void *dispatcher_thread(void *arg);

#endif

