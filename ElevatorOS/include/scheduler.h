#ifndef ELEVATOROS_SCHEDULER_H
#define ELEVATOROS_SCHEDULER_H

#include "config.h"
#include "request_queue.h"
#include "elevator.h"

typedef struct {
    SchedulingPolicy policy;
    Elevator *elevators;
    int elevator_count;
} Scheduler;

void scheduler_init(Scheduler *scheduler, SchedulingPolicy policy,
                   Elevator *elevators, int elevator_count);
int scheduler_choose_request(Scheduler *scheduler, RequestQueue *queue);
int scheduler_choose_elevator(Scheduler *scheduler, const Request *request);
int scheduler_effective_priority(const Request *request);

#endif

