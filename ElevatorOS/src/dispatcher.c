/* File: dispatcher.c
 * Module 3 (Saifullah)
 * Purpose: Dispatcher consumer placeholder.
 * OS concepts used: producer-consumer synchronization and scheduling.
 * Important functions: dispatcher_init, dispatcher_thread.
 */
#include "dispatcher.h"

void dispatcher_init(Dispatcher *dispatcher, Scheduler *scheduler,
                     RequestQueue *queue)
{
    dispatcher->scheduler = scheduler;
    dispatcher->queue = queue;
}

void *dispatcher_thread(void *arg) { (void)arg; return NULL; }

