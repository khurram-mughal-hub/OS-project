/* File: dispatcher.c
 * Module 3 (Saifullah)
 * Purpose: Dispatcher consumer implementation.
 * OS concepts used: producer-consumer synchronization and scheduling.
 * Important functions: dispatcher_init, dispatcher_thread.
 */
#include "dispatcher.h"
#include "elevator.h"
#include "utils.h"
#include <errno.h>
#include <stdio.h>

void dispatcher_init(Dispatcher *dispatcher, Scheduler *scheduler,
                     RequestQueue *queue)
{
    dispatcher->scheduler = scheduler;
    dispatcher->queue = queue;
    dispatcher->running = NULL;
    dispatcher->paused = NULL;
}

void dispatcher_set_running(Dispatcher *dispatcher,
                            volatile sig_atomic_t *running)
{
    dispatcher->running = running;
}

void dispatcher_set_paused(Dispatcher *dispatcher,
                           volatile sig_atomic_t *paused)
{
    dispatcher->paused = paused;
}

/* Wait for one pending item, choose its request and elevator, then assign it. */
void *dispatcher_thread(void *arg)
{
    Dispatcher *dispatcher = (Dispatcher *)arg;

    while (dispatcher->running == NULL || *dispatcher->running) {
        int wait_result;
        if (dispatcher->paused != NULL && *dispatcher->paused) {
            utils_sleep_ms(100);
            continue;
        }

        do {
            wait_result = sem_wait(&dispatcher->queue->pending_items);
        } while (wait_result != 0 && errno == EINTR);
        if (wait_result != 0) {
            break;
        }
        if (dispatcher->running != NULL && !*dispatcher->running) {
            break;
        }

        int index = scheduler_choose_request(dispatcher->scheduler,
                                             dispatcher->queue);
        if (index < 0) {
            continue;
        }

        Request request;
        if (request_queue_get(dispatcher->queue, index, &request) != 0) {
            continue;
        }

        int elevator_index =
            scheduler_choose_elevator(dispatcher->scheduler, &request);
        if (elevator_index < 0) {
            (void)sem_post(&dispatcher->queue->pending_items);
            utils_sleep_ms(100);
            continue;
        }

        if (request_queue_remove(dispatcher->queue, index) == 0) {
            elevator_add_request(&dispatcher->scheduler->elevators[elevator_index],
                                 request);
        }
    }
    return NULL;
}

