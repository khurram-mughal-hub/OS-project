#ifndef ELEVATOROS_CONFIG_H
#define ELEVATOROS_CONFIG_H

/* Fixed lock order used by every thread:
 * queue_lock -> elevator_lock -> display_lock -> log_lock -> stats_lock.
 * Never acquire a lock out of this order. Shared queue, elevator, UI, logging and stats
 * state must use these mutexes in this order to prevent circular-wait deadlocks.
 */

#define NUM_FLOORS 10
#define NUM_ELEVATORS 3
#define ELEVATOR_CAPACITY 8
#define QUEUE_SIZE 50
#define FLOOR_TRAVEL_MS 800
#define DOOR_TIME_MS 600
#define REQUEST_INTERVAL_MIN_SEC 1
#define REQUEST_INTERVAL_MAX_SEC 4
#define AGING_STEP_SECONDS 5
#define EVENT_FEED_SIZE 8
#define BENCHMARK_DURATION_SECONDS 30
#define BENCHMARK_SPEED_FACTOR 10

typedef enum {
    POLICY_FCFS = 0,
    POLICY_SCAN_LOOK,
    POLICY_PRIORITY_AGING
} SchedulingPolicy;

typedef enum {
    PRIORITY_NORMAL = 0,
    PRIORITY_VIP,
    PRIORITY_EMERGENCY
} RequestPriority;

typedef enum {
    DIRECTION_IDLE = 0,
    DIRECTION_UP,
    DIRECTION_DOWN
} ElevatorDirection;

typedef enum {
    ELEVATOR_IDLE = 0,
    ELEVATOR_MOVING,
    ELEVATOR_DOORS_OPEN,
    ELEVATOR_FULL,
    ELEVATOR_EVACUATING,
    ELEVATOR_PARKED
} ElevatorState;

#define ANSI_RESET "\033[0m"
#define ANSI_CLEAR "\033[2J"
#define ANSI_HOME "\033[H"
#define ANSI_HIDE_CURSOR "\033[?25l"
#define ANSI_SHOW_CURSOR "\033[?25h"
#define ANSI_BOLD "\033[1m"
#define ANSI_BOLD_CYAN "\033[1;36m"
#define ANSI_RED "\033[31m"
#define ANSI_GREEN "\033[32m"
#define ANSI_YELLOW "\033[33m"
#define ANSI_CYAN "\033[36m"
#define ANSI_MAGENTA "\033[35m"
#define ANSI_WHITE "\033[37m"
#define ANSI_BOLD_RED "\033[1;31m"

#endif

