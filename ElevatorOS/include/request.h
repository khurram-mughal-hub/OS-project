#ifndef ELEVATOROS_REQUEST_H
#define ELEVATOROS_REQUEST_H

#include <time.h>
#include "config.h"

typedef struct {
    int id;
    int source_floor;
    int destination_floor;
    RequestPriority priority;
    time_t arrival_time;
} Request;

Request request_create(int id, int source_floor, int destination_floor,
                       RequestPriority priority);
const char *request_priority_name(RequestPriority priority);

#endif

