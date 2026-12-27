/* File: elevator.c
 * Module 2 (Syed Ali)
 * Purpose: Elevator thread and movement placeholder.
 * OS concepts used: pthreads, mutexes, condition variables, capacity and deadlock prevention.
 * Important functions: elevator_init, elevator_thread, elevator_wake.
 */
#include "elevator.h"

int elevator_init(Elevator *elevator, int id) { (void)elevator; (void)id; return 0; }
void elevator_destroy(Elevator *elevator) { (void)elevator; }
void elevator_add_request(Elevator *elevator, Request request) { (void)elevator; (void)request; }
void elevator_wake(Elevator *elevator) { (void)elevator; }
void *elevator_thread(void *arg) { (void)arg; return NULL; }

