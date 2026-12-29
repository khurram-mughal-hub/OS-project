#ifndef ELEVATOROS_REQUEST_QUEUE_H
#define ELEVATOROS_REQUEST_QUEUE_H

#include <pthread.h>
#include <semaphore.h>
#include "config.h"
#include "request.h"

typedef struct {
    Request requests[QUEUE_SIZE];
    int head;
    int tail;
    int count;
    pthread_mutex_t queue_lock;
    sem_t empty_slots;
    sem_t pending_items;
} RequestQueue;

int request_queue_init(RequestQueue *queue);
void request_queue_destroy(RequestQueue *queue);
int request_queue_push(RequestQueue *queue, Request request);
int request_queue_remove(RequestQueue *queue, int index);
int request_queue_get(RequestQueue *queue, int index, Request *request);
int request_queue_count(RequestQueue *queue);
int request_queue_clear(RequestQueue *queue);

#endif

