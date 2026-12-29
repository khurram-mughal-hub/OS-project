/* File: elevator.c
 * Module 2 (Syed Ali)
 * Purpose: Elevator thread and movement implementation.
 * OS concepts used: pthreads, mutexes, condition variables, capacity and deadlock prevention.
 * Important functions: elevator_init, elevator_thread, elevator_wake.
 */
#include "elevator.h"
#ifdef PHASE3
#include "logger.h"
#include "stats.h"
#include "emergency.h"
#endif
#include "utils.h"
#include "request_queue.h"
#include <errno.h>
#include <stdio.h>

int elevator_init(Elevator *elevator, int id)
{
    elevator->id = id;
    elevator->floor = 1;
    elevator->passenger_count = 0;
    elevator->direction = DIRECTION_IDLE;
    elevator->state = ELEVATOR_IDLE;
    elevator->assigned_count = 0;
    elevator->onboard_count = 0;
    elevator->running = NULL;
    elevator->paused = NULL;
    elevator->queue = NULL;
    elevator->emergency_active = NULL;
    elevator->benchmark_mode = 0;
    if (pthread_mutex_init(&elevator->elevator_lock, NULL) != 0) {
        return -1;
    }
    if (pthread_cond_init(&elevator->elevator_cond, NULL) != 0) {
        (void)pthread_mutex_destroy(&elevator->elevator_lock);
        return -1;
    }
    return 0;
}

void elevator_set_running(Elevator *elevator, volatile sig_atomic_t *running)
{
    elevator->running = running;
}

void elevator_set_paused(Elevator *elevator, volatile sig_atomic_t *paused)
{
    elevator->paused = paused;
}

void elevator_set_queue(Elevator *elevator, RequestQueue *queue)
{
    elevator->queue = queue;
}

void elevator_set_emergency(Elevator *elevator,
                            volatile sig_atomic_t *emergency_active)
{
    elevator->emergency_active = emergency_active;
}

void elevator_set_benchmark(Elevator *elevator, int benchmark_mode)
{
    if (pthread_mutex_lock(&elevator->elevator_lock) == 0) {
        elevator->benchmark_mode = benchmark_mode;
        (void)pthread_mutex_unlock(&elevator->elevator_lock);
    }
}

void elevator_destroy(Elevator *elevator)
{
    (void)pthread_cond_destroy(&elevator->elevator_cond);
    (void)pthread_mutex_destroy(&elevator->elevator_lock);
}

/* Add one assigned request under the elevator mutex and wake an idle elevator. */
void elevator_add_request(Elevator *elevator, Request request)
{
    if (pthread_mutex_lock(&elevator->elevator_lock) != 0) {
        return;
    }
    if (elevator->assigned_count < QUEUE_SIZE) {
        elevator->assigned_requests[elevator->assigned_count++] = request;
        (void)pthread_cond_broadcast(&elevator->elevator_cond);
    }
    (void)pthread_mutex_unlock(&elevator->elevator_lock);
}

void elevator_wake(Elevator *elevator)
{
    if (pthread_mutex_lock(&elevator->elevator_lock) == 0) {
        (void)pthread_cond_broadcast(&elevator->elevator_cond);
        (void)pthread_mutex_unlock(&elevator->elevator_lock);
    }
}

static void elevator_move_to(Elevator *elevator, int destination)
{
    while (1) {
        int reached;

        if (pthread_mutex_lock(&elevator->elevator_lock) != 0) {
            return;
        }
        reached = elevator->floor == destination;
        if (!reached) {
            elevator->direction = destination > elevator->floor
                                      ? DIRECTION_UP
                                      : DIRECTION_DOWN;
            elevator->state = ELEVATOR_MOVING;
        }
        (void)pthread_mutex_unlock(&elevator->elevator_lock);

        if (reached) {
            return;
        }
        if (elevator->benchmark_mode) {
            utils_sleep_ms(FLOOR_TRAVEL_MS / BENCHMARK_SPEED_FACTOR);
        } else {
            utils_sleep_ms(FLOOR_TRAVEL_MS);
        }

        if (pthread_mutex_lock(&elevator->elevator_lock) != 0) {
            return;
        }
        if (elevator->floor < destination) {
            elevator->floor++;
        } else {
            elevator->floor--;
        }
#ifdef PHASE3
        int new_floor = elevator->floor;
#endif
        (void)pthread_mutex_unlock(&elevator->elevator_lock);
#ifdef PHASE3
        log_event(LOG_MOVE, "Elevator %d moved to floor %d",
                  elevator->id, new_floor);
        stats_record_move(elevator->id);
#endif
    }
}

static void elevator_open_doors(Elevator *elevator)
{
    if (pthread_mutex_lock(&elevator->elevator_lock) != 0) {
        return;
    }
    elevator->direction = DIRECTION_IDLE;
    elevator->state = ELEVATOR_DOORS_OPEN;
    (void)pthread_mutex_unlock(&elevator->elevator_lock);
#ifdef PHASE3
    log_event(LOG_DOOR, "Elevator %d opened doors at floor %d",
              elevator->id, elevator->floor);
#endif
    if (elevator->benchmark_mode) {
        utils_sleep_ms(DOOR_TIME_MS / BENCHMARK_SPEED_FACTOR);
    } else {
        utils_sleep_ms(DOOR_TIME_MS);
    }
}

static void elevator_close_doors(Elevator *elevator)
{
    elevator->direction = DIRECTION_IDLE;
    elevator->state = elevator->passenger_count == ELEVATOR_CAPACITY
                         ? ELEVATOR_FULL
                         : ELEVATOR_IDLE;
}

#ifdef PHASE3
/* Evacuate one elevator to floor 1, release passengers and park until cleared.
 * Assigned requests are returned to the bounded queue while queue_lock is
 * acquired before elevator_lock, preserving the project lock order.
 */
static void elevator_evacuate(Elevator *elevator)
{
    elevator_move_to(elevator, 1);
    elevator_open_doors(elevator);

    if (pthread_mutex_lock(&elevator->elevator_lock) != 0) {
        return;
    }
    elevator->passenger_count = 0;
    elevator->onboard_count = 0;
    elevator->direction = DIRECTION_IDLE;
    elevator->state = ELEVATOR_PARKED;

    if (elevator->assigned_count > 0 && elevator->queue != NULL) {
        Request assigned[QUEUE_SIZE];
        int assigned_count = elevator->assigned_count;
        for (int i = 0; i < assigned_count; i++) {
            assigned[i] = elevator->assigned_requests[i];
        }
        elevator->assigned_count = 0;
        (void)pthread_mutex_unlock(&elevator->elevator_lock);

        for (int i = 0; i < assigned_count; i++) {
            (void)request_queue_push(elevator->queue, assigned[i]);
        }
    } else {
        (void)pthread_mutex_unlock(&elevator->elevator_lock);
    }
    log_event(LOG_EMERGENCY,
              "Elevator %d evacuated to ground floor and parked",
              elevator->id);
}
#endif

/* Run one elevator: wait on a condition variable, then serve assigned requests. */
void *elevator_thread(void *arg)
{
    Elevator *elevator = (Elevator *)arg;

    while (elevator->running == NULL || *elevator->running) {
#ifdef PHASE3
        if (elevator->emergency_active != NULL &&
            *elevator->emergency_active) {
            if (pthread_mutex_lock(&elevator->elevator_lock) == 0) {
                elevator->state = ELEVATOR_EVACUATING;
                (void)pthread_mutex_unlock(&elevator->elevator_lock);
            }
            elevator_evacuate(elevator);

            if (pthread_mutex_lock(&elevator->elevator_lock) == 0) {
                elevator->state = ELEVATOR_PARKED;
                while ((elevator->emergency_active == NULL ||
                        *elevator->emergency_active) &&
                       (elevator->running == NULL || *elevator->running)) {
                    (void)pthread_cond_wait(&elevator->elevator_cond,
                                            &elevator->elevator_lock);
                }
                if (elevator->running != NULL && !*elevator->running) {
                    (void)pthread_mutex_unlock(&elevator->elevator_lock);
                    break;
                }
                elevator->state = ELEVATOR_IDLE;
                (void)pthread_mutex_unlock(&elevator->elevator_lock);
            }
        }
#endif
        Request request;

        if (pthread_mutex_lock(&elevator->elevator_lock) != 0) {
            break;
        }
        while ((elevator->assigned_count == 0 ||
                (elevator->paused != NULL && *elevator->paused)) &&
               (elevator->running == NULL || *elevator->running)) {
            int wait_result;

            wait_result = pthread_cond_wait(&elevator->elevator_cond,
                                            &elevator->elevator_lock);
            if (wait_result != 0 && wait_result != EINTR) {
                (void)pthread_mutex_unlock(&elevator->elevator_lock);
                return NULL;
            }
        }
        if (elevator->running != NULL && !*elevator->running) {
            (void)pthread_mutex_unlock(&elevator->elevator_lock);
            break;
        }

        request = elevator->assigned_requests[0];
        for (int i = 1; i < elevator->assigned_count; i++) {
            elevator->assigned_requests[i - 1] = elevator->assigned_requests[i];
        }
        elevator->assigned_count--;
        (void)pthread_mutex_unlock(&elevator->elevator_lock);

        elevator_move_to(elevator, request.source_floor);
        elevator_open_doors(elevator);

        if (pthread_mutex_lock(&elevator->elevator_lock) != 0) {
            break;
        }
        if (elevator->passenger_count < ELEVATOR_CAPACITY &&
            elevator->onboard_count < QUEUE_SIZE) {
            elevator->onboard_requests[elevator->onboard_count++] = request;
            elevator->passenger_count++;
        }
#ifdef PHASE3
        log_event(LOG_DOOR,
                  "Elevator %d picked up Request #%d at floor %d",
                  elevator->id, request.id, elevator->floor);
        stats_record_pickup(&request, elevator->id);
#endif
        elevator_close_doors(elevator);
        (void)pthread_mutex_unlock(&elevator->elevator_lock);

        elevator_move_to(elevator, request.destination_floor);
        elevator_open_doors(elevator);

        if (pthread_mutex_lock(&elevator->elevator_lock) != 0) {
            break;
        }
        for (int i = 0; i < elevator->onboard_count;) {
            if (elevator->onboard_requests[i].destination_floor ==
                elevator->floor) {
#ifdef PHASE3
                Request dropped_request = elevator->onboard_requests[i];
#endif
                for (int j = i + 1; j < elevator->onboard_count; j++) {
                    elevator->onboard_requests[j - 1] =
                        elevator->onboard_requests[j];
                }
                elevator->onboard_count--;
                elevator->passenger_count--;
#ifdef PHASE3
                log_event(LOG_DOOR,
                          "Elevator %d dropped off passenger at floor %d",
                          elevator->id, elevator->floor);
                stats_record_dropoff(
                    &dropped_request, elevator->id);
#endif
                i = 0;
            } else {
                i++;
            }
        }
        elevator_close_doors(elevator);
        (void)pthread_mutex_unlock(&elevator->elevator_lock);
    }

    if (pthread_mutex_lock(&elevator->elevator_lock) == 0) {
        elevator->direction = DIRECTION_IDLE;
        elevator->state = ELEVATOR_IDLE;
        (void)pthread_mutex_unlock(&elevator->elevator_lock);
    }
    return NULL;
}

