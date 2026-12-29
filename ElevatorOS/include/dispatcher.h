#ifndef ELEVATOROS_DISPATCHER_H
#define ELEVATOROS_DISPATCHER_H

#include <signal.h>
#include "request_queue.h"
#include "scheduler.h"

typedef struct {
    Scheduler *scheduler;
    RequestQueue *queue;
    volatile sig_atomic_t *running;
    volatile sig_atomic_t *paused;
    volatile sig_atomic_t *emergency_active;
} Dispatcher;

void dispatcher_init(Dispatcher *dispatcher, Scheduler *scheduler,
                     RequestQueue *queue);
void dispatcher_set_running(Dispatcher *dispatcher,
                            volatile sig_atomic_t *running);
void dispatcher_set_paused(Dispatcher *dispatcher,
                           volatile sig_atomic_t *paused);
void dispatcher_set_emergency(Dispatcher *dispatcher,
                              volatile sig_atomic_t *emergency_active);
void *dispatcher_thread(void *arg);

#endif

