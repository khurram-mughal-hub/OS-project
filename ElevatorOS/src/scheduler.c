/* File: scheduler.c
 * Module 3 (Saifullah)
 * Purpose: FCFS, SCAN/LOOK, and priority scheduling implementation.
 * OS concepts used: CPU-style scheduling and aging for starvation prevention.
 * Important functions: scheduler_init, scheduler_choose_request, scheduler_choose_elevator.
 */
#include "scheduler.h"
#include "utils.h"
#include <stdlib.h>
#include <time.h>

void scheduler_init(Scheduler *scheduler, SchedulingPolicy policy,
                    Elevator *elevators, int elevator_count)
{
    scheduler->policy = policy;
    scheduler->elevators = elevators;
    scheduler->elevator_count = elevator_count;
}

void scheduler_set_policy(Scheduler *scheduler, SchedulingPolicy policy)
{
    scheduler->policy = policy;
}

/* Calculate a weighted priority and add aging credit for requests waiting too long. */
int scheduler_effective_priority(const Request *request)
{
    int base;
    long waiting_seconds;
    int aging_steps;

    if (request->priority == PRIORITY_EMERGENCY) {
        base = 300;
    } else if (request->priority == PRIORITY_VIP) {
        base = 200;
    } else {
        base = 100;
    }

    waiting_seconds = utils_elapsed_seconds(request->arrival_time);
    aging_steps = (int)(waiting_seconds / AGING_STEP_SECONDS);
    return base + aging_steps;
}

/* Choose the next request according to the active scheduling policy. */
int scheduler_choose_request(Scheduler *scheduler, RequestQueue *queue)
{
    int count = request_queue_count(queue);
    int best_index = -1;
    int best_value = -1;
    time_t oldest_time = 0;
    int oldest_id = 0;

    if (count <= 0) {
        return -1;
    }

    for (int i = 0; i < count; i++) {
        Request request;
        if (request_queue_get(queue, i, &request) != 0) {
            continue;
        }

        if (scheduler->policy == POLICY_FCFS) {
            if (best_index == -1 || request.arrival_time < oldest_time ||
                (request.arrival_time == oldest_time &&
                 request.id < oldest_id)) {
                best_index = i;
                oldest_time = request.arrival_time;
                oldest_id = request.id;
            }
        } else if (scheduler->policy == POLICY_PRIORITY_AGING) {
            int priority = scheduler_effective_priority(&request);
            if (priority > best_value ||
                (priority == best_value && request.arrival_time < oldest_time)) {
                best_index = i;
                best_value = priority;
                oldest_time = request.arrival_time;
            }
        } else {
            int reference_floor = 1;
            ElevatorDirection reference_direction = DIRECTION_IDLE;

            if (scheduler->elevator_count > 0) {
                Elevator *reference = &scheduler->elevators[0];
                if (pthread_mutex_lock(&reference->elevator_lock) == 0) {
                    reference_floor = reference->floor;
                    reference_direction = reference->direction;
                    (void)pthread_mutex_unlock(&reference->elevator_lock);
                }
            }

            int distance = abs(request.source_floor - reference_floor);
            int ahead = (reference_direction == DIRECTION_UP &&
                         request.source_floor >= reference_floor) ||
                        (reference_direction == DIRECTION_DOWN &&
                         request.source_floor <= reference_floor);
            int scan_value = distance * -1 - (ahead ? 100 : 0);
            if (scan_value > best_value) {
                best_index = i;
                best_value = scan_value;
            }
        }
    }

    return best_index;
}

/* Select the elevator with the least distance, favorable direction, and load. */
int scheduler_choose_elevator(Scheduler *scheduler, const Request *request)
{
    int best_elevator = -1;
    int best_score = 2147483647;

    for (int i = 0; i < scheduler->elevator_count; i++) {
        Elevator *elevator = &scheduler->elevators[i];
        int floor;
        int passenger_count;
        int assigned_count;
        ElevatorDirection direction;

        if (pthread_mutex_lock(&elevator->elevator_lock) != 0) {
            continue;
        }
        floor = elevator->floor;
        passenger_count = elevator->passenger_count;
        assigned_count = elevator->assigned_count;
        direction = elevator->direction;
        (void)pthread_mutex_unlock(&elevator->elevator_lock);

        if (passenger_count >= ELEVATOR_CAPACITY) {
            continue;
        }

        int distance = abs(request->source_floor - floor);
        int direction_bonus = 0;
        if ((direction == DIRECTION_UP &&
             request->source_floor >= floor) ||
            (direction == DIRECTION_DOWN &&
             request->source_floor <= floor)) {
            direction_bonus = -20;
        }
        int score = distance * 100 +
                    (passenger_count + assigned_count) * 10 +
                    direction_bonus;
        if (score < best_score) {
            best_score = score;
            best_elevator = i;
        }
    }
    return best_elevator;
}

