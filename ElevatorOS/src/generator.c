/* File: generator.c
 * Module 1 (Khurram)
 * Purpose: Random and manual request producer.
 * OS concepts used: producer thread and bounded-buffer synchronization.
 * Important functions: generator_init, generator_thread.
 */
#include "generator.h"
#include "utils.h"
#include <stdio.h>

void generator_init(Generator *generator, RequestQueue *queue,
                    int interval_min_sec, int interval_max_sec)
{
    generator->queue = queue;
    generator->interval_min_sec = interval_min_sec;
    generator->interval_max_sec = interval_max_sec;
    generator->running = NULL;
    generator->paused = NULL;
}

void generator_set_running(Generator *generator, volatile sig_atomic_t *running)
{
    generator->running = running;
}

void generator_set_paused(Generator *generator, volatile sig_atomic_t *paused)
{
    generator->paused = paused;
}

/* Produce random requests until running becomes false, waiting in the queue semaphores. */
void *generator_thread(void *arg)
{
    Generator *generator = (Generator *)arg;
    static int next_id = 1;

    utils_seed_random();
    while (generator->running == NULL || *generator->running) {
        if (generator->paused != NULL && *generator->paused) {
            utils_sleep_ms(100);
            continue;
        }
        int source = utils_random_int(1, NUM_FLOORS);
        int destination = utils_random_int(1, NUM_FLOORS);
        RequestPriority priority;
        int priority_roll = utils_random_int(1, 100);
        int id;

        if (source == destination) {
            destination = source == NUM_FLOORS ? source - 1 : source + 1;
        }
        if (priority_roll <= 75) {
            priority = PRIORITY_NORMAL;
        } else if (priority_roll <= 95) {
            priority = PRIORITY_VIP;
        } else {
            priority = PRIORITY_EMERGENCY;
        }

        id = next_id++;
        {
            Request request = request_create(id, source, destination, priority);
            if (request_queue_push(generator->queue, request) != 0) {
                break;
            }
        }

        if (generator->running != NULL && !*generator->running) {
            break;
        }
        utils_sleep_ms((long)utils_random_int(generator->interval_min_sec,
                                              generator->interval_max_sec) * 1000L);
    }
    return NULL;
}

