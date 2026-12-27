/* File: request.c
 * Module 1 (Khurram)
 * Purpose: Request creation and priority helpers.
 * OS concepts used: producer request representation.
 * Important functions: request_create, request_priority_name.
 */
#include "request.h"

Request request_create(int id, int source_floor, int destination_floor,
                       RequestPriority priority)
{
    Request request;
    request.id = id;
    request.source_floor = source_floor;
    request.destination_floor = destination_floor;
    request.priority = priority;
    request.arrival_time = time(NULL);
    return request;
}

const char *request_priority_name(RequestPriority priority)
{
    if (priority == PRIORITY_VIP) {
        return "VIP";
    }
    if (priority == PRIORITY_EMERGENCY) {
        return "EMERGENCY";
    }
    return "NORMAL";
}

