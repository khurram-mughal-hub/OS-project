/* File: request_queue.c
 * Module 1 (Khurram)
 * Purpose: Shared bounded request queue implementation.
 * OS concepts used: mutexes and semaphores for producer-consumer synchronization.
 * Important functions: request_queue_init, request_queue_push, request_queue_remove.
 */
#include <errno.h>
#include "request_queue.h"

int request_queue_init(RequestQueue *queue)
{
    if (pthread_mutex_init(&queue->queue_lock, NULL) != 0) {
        return -1;
    }
    if (sem_init(&queue->empty_slots, 0, QUEUE_SIZE) != 0) {
        (void)pthread_mutex_destroy(&queue->queue_lock);
        return -1;
    }
    if (sem_init(&queue->pending_items, 0, 0) != 0) {
        (void)sem_destroy(&queue->empty_slots);
        (void)pthread_mutex_destroy(&queue->queue_lock);
        return -1;
    }
    queue->head = 0;
    queue->tail = 0;
    queue->count = 0;
    return 0;
}

void request_queue_destroy(RequestQueue *queue)
{
    (void)sem_destroy(&queue->pending_items);
    (void)sem_destroy(&queue->empty_slots);
    (void)pthread_mutex_destroy(&queue->queue_lock);
}

/* Wait for one empty slot, then append while holding the queue mutex. */
int request_queue_push(RequestQueue *queue, Request request)
{
    int wait_result;

    do {
        wait_result = sem_wait(&queue->empty_slots);
    } while (wait_result != 0 && errno == EINTR);
    if (wait_result != 0) {
        return -1;
    }

    if (pthread_mutex_lock(&queue->queue_lock) != 0) {
        (void)sem_post(&queue->empty_slots);
        return -1;
    }
    queue->requests[queue->tail] = request;
    queue->tail = (queue->tail + 1) % QUEUE_SIZE;
    queue->count++;
    if (pthread_mutex_unlock(&queue->queue_lock) != 0) {
        return -1;
    }
    return sem_post(&queue->pending_items) == 0 ? 0 : -1;
}

/* Remove a logical queue index after the dispatcher has consumed pending_items. */
int request_queue_remove(RequestQueue *queue, int index)
{
    int i;

    if (pthread_mutex_lock(&queue->queue_lock) != 0) {
        return -1;
    }
    if (index < 0 || index >= queue->count) {
        (void)pthread_mutex_unlock(&queue->queue_lock);
        return -1;
    }

    for (i = index; i < queue->count - 1; i++) {
        int from = (queue->head + i + 1) % QUEUE_SIZE;
        int to = (queue->head + i) % QUEUE_SIZE;
        queue->requests[to] = queue->requests[from];
    }
    queue->count--;
    queue->tail = (queue->head + queue->count) % QUEUE_SIZE;
    if (pthread_mutex_unlock(&queue->queue_lock) != 0) {
        return -1;
    }
    return sem_post(&queue->empty_slots) == 0 ? 0 : -1;
}

/* Read a request by logical index without removing it. */
int request_queue_get(RequestQueue *queue, int index, Request *request)
{
    int result = -1;

    if (pthread_mutex_lock(&queue->queue_lock) != 0) {
        return -1;
    }
    if (index >= 0 && index < queue->count && request != NULL) {
        int position = (queue->head + index) % QUEUE_SIZE;
        *request = queue->requests[position];
        result = 0;
    }
    (void)pthread_mutex_unlock(&queue->queue_lock);
    return result;
}

/* Return the number of pending requests under the queue mutex. */
int request_queue_count(RequestQueue *queue)
{
    int count;

    if (pthread_mutex_lock(&queue->queue_lock) != 0) {
        return -1;
    }
    count = queue->count;
    (void)pthread_mutex_unlock(&queue->queue_lock);
    return count;
}

/* Clear pending requests after stopping all producer and consumer threads. */
int request_queue_clear(RequestQueue *queue)
{
    if (pthread_mutex_lock(&queue->queue_lock) != 0) {
        return -1;
    }
    queue->head = 0;
    queue->tail = 0;
    queue->count = 0;
    (void)pthread_mutex_unlock(&queue->queue_lock);

    (void)sem_destroy(&queue->empty_slots);
    (void)sem_destroy(&queue->pending_items);
    if (sem_init(&queue->empty_slots, 0, QUEUE_SIZE) != 0) {
        return -1;
    }
    if (sem_init(&queue->pending_items, 0, 0) != 0) {
        (void)sem_destroy(&queue->empty_slots);
        return -1;
    }
    return 0;
}

