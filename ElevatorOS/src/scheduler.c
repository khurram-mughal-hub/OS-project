/* File: scheduler.c
 * Module 3 (Saifullah)
 * Purpose: FCFS, SCAN/LOOK, and priority scheduling placeholder.
 * OS concepts used: CPU-style scheduling and aging for starvation prevention.
 * Important functions: scheduler_init, scheduler_choose_request, scheduler_choose_elevator.
 */
#include "scheduler.h"

void scheduler_init(Scheduler *scheduler, SchedulingPolicy policy,
                    Elevator *elevators, int elevator_count)
{
    scheduler->policy = policy;
    scheduler->elevators = elevators;
    scheduler->elevator_count = elevator_count;
}

int scheduler_choose_request(Scheduler *scheduler, RequestQueue *queue) { (void)scheduler; (void)queue; return -1; }
int scheduler_choose_elevator(Scheduler *scheduler, const Request *request) { (void)scheduler; (void)request; return -1; }
int scheduler_effective_priority(const Request *request) { (void)request; return 0; }

