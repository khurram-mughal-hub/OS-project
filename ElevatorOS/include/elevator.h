#ifndef ELEVATOROS_ELEVATOR_H
#define ELEVATOROS_ELEVATOR_H

#include <pthread.h>
#include <signal.h>
#include "config.h"
#include "request.h"
#include "request_queue.h"

typedef struct {
    int id;
    int floor;
    int passenger_count;
    ElevatorDirection direction;
    ElevatorState state;
    Request assigned_requests[QUEUE_SIZE];
    int assigned_count;
    Request onboard_requests[QUEUE_SIZE];
    int onboard_count;
    pthread_t thread;
    pthread_mutex_t elevator_lock;
    pthread_cond_t elevator_cond;
    volatile sig_atomic_t *running;
    volatile sig_atomic_t *paused;
    RequestQueue *queue;
    volatile sig_atomic_t *emergency_active;
    int benchmark_mode;
} Elevator;

int elevator_init(Elevator *elevator, int id);
void elevator_set_running(Elevator *elevator, volatile sig_atomic_t *running);
void elevator_set_paused(Elevator *elevator, volatile sig_atomic_t *paused);
void elevator_set_queue(Elevator *elevator, RequestQueue *queue);
void elevator_set_emergency(Elevator *elevator,
                            volatile sig_atomic_t *emergency_active);
void elevator_set_benchmark(Elevator *elevator, int benchmark_mode);
void elevator_destroy(Elevator *elevator);
void elevator_add_request(Elevator *elevator, Request request);
void elevator_wake(Elevator *elevator);
void *elevator_thread(void *arg);

#endif

