/* File: generator.c
 * Module 1 (Khurram)
 * Purpose: Random and manual request producer placeholder.
 * OS concepts used: producer thread and bounded-buffer synchronization.
 * Important functions: generator_init, generator_thread.
 */
#include "generator.h"

void generator_init(Generator *generator, RequestQueue *queue,
                    int interval_min_sec, int interval_max_sec)
{
    generator->queue = queue;
    generator->interval_min_sec = interval_min_sec;
    generator->interval_max_sec = interval_max_sec;
}

void *generator_thread(void *arg) { (void)arg; return NULL; }

