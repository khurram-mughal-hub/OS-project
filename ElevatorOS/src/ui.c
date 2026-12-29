/* File: ui.c
 * Module 4 (Bissam Ali)
 * Purpose: Terminal interface and live status implementation.
 * OS concepts used: display synchronization and terminal UI.
 * Important functions: ui_init, ui_draw_live, ui_shutdown.
 */
#include "ui.h"
#ifdef PHASE3
#include "logger.h"
#include "emergency.h"
#endif
#include "utils.h"
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#include <time.h>

typedef struct {
    char text[160];
    RequestPriority priority;
} Event;

static pthread_mutex_t display_lock = PTHREAD_MUTEX_INITIALIZER;
static struct termios original_terminal;
static int terminal_saved = 0;
static Event events[EVENT_FEED_SIZE];
static int event_count = 0;
static int next_event = 0;

void ui_init(void)
{
    if (tcgetattr(STDIN_FILENO, &original_terminal) == 0) {
        terminal_saved = 1;
    }
    ui_enable_key_input();
    fputs(ANSI_HIDE_CURSOR ANSI_CLEAR ANSI_HOME, stdout);
    fflush(stdout);
}

void ui_enable_line_input(void)
{
    if (!terminal_saved) {
        return;
    }
    struct termios line = original_terminal;
    line.c_lflag |= (ICANON | ECHO);
    line.c_lflag &= ~(ISIG);
    (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, &line);
}

void ui_enable_key_input(void)
{
    if (!terminal_saved) {
        return;
    }
    struct termios key = original_terminal;
    key.c_lflag &= ~(ICANON | ECHO);
    key.c_cc[VMIN] = 0;
    key.c_cc[VTIME] = 1;
    (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, &key);
}

void ui_shutdown(void)
{
    fputs(ANSI_RESET ANSI_SHOW_CURSOR, stdout);
    if (terminal_saved) {
        (void)tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_terminal);
    }
    fflush(stdout);
}

void ui_show_banner(void)
{
    fputs(ANSI_CYAN ANSI_BOLD
          "  ____  _                  _             ____\n"
          " |  _ \\(_)_ __ ___  _   _| |_ ___  _ __/ ___|\n"
          " | |_) | | '_ ` _ \\| | | | __/ _ \\| '__\\___ \\\n"
          " |  __/| | | | | | | |_| | || (_) | |   ___) |\n"
          "|_|   |_|_| |_| |_|\\__,_|\\__\\___/|_|  |____/\n"
          ANSI_RESET
          ANSI_YELLOW
          " Multi-Elevator Control System | Operating Systems Project | UET Lahore\n"
          ANSI_RESET,
          stdout);
}

void ui_show_menu(void)
{
    puts("");
    puts(ANSI_BOLD_CYAN "1" ANSI_RESET " Start simulation");
    puts(ANSI_BOLD_CYAN "2" ANSI_RESET " Choose scheduling policy");
    puts(ANSI_BOLD_CYAN "3" ANSI_RESET " Add manual request");
    puts(ANSI_BOLD_CYAN "4" ANSI_RESET " Pause/Resume");
    puts(ANSI_BOLD_CYAN "5" ANSI_RESET " Change request speed");
    puts(ANSI_BOLD_CYAN "6" ANSI_RESET " Statistics");
    puts(ANSI_BOLD_CYAN "7" ANSI_RESET " Compare all policies (benchmark)");
    puts(ANSI_BOLD_CYAN "8" ANSI_RESET " Emergency mode");
    puts(ANSI_BOLD_CYAN "9" ANSI_RESET " Quit");
    fputs("\nChoice: ", stdout);
    fflush(stdout);
}

static const char *policy_name(SchedulingPolicy policy)
{
    if (policy == POLICY_SCAN_LOOK) {
        return "SCAN-LOOK";
    }
    if (policy == POLICY_PRIORITY_AGING) {
        return "PRIORITY-AGING";
    }
    return "FCFS";
}

static void print_elevator_block(int passengers,
                                 ElevatorDirection direction,
                                 ElevatorState state)
{
    if (state == ELEVATOR_PARKED) {
        fputs(ANSI_BOLD_RED "[P ", stdout);
    } else if (state == ELEVATOR_EVACUATING) {
        fputs(ANSI_RED "[E ", stdout);
    } else if (state == ELEVATOR_FULL) {
        fputs(ANSI_RED "[F ", stdout);
    } else if (state == ELEVATOR_DOORS_OPEN) {
        fputs(ANSI_MAGENTA "[D ", stdout);
    } else if (direction == DIRECTION_UP) {
        fputs(ANSI_CYAN "[↑ ", stdout);
    } else if (direction == DIRECTION_DOWN) {
        fputs(ANSI_YELLOW "[↓ ", stdout);
    } else {
        fputs(ANSI_GREEN "[· ", stdout);
    }
    printf("%d]", passengers);
    fputs(ANSI_RESET, stdout);
}

void ui_draw_live(Elevator *elevators, int elevator_count,
                  RequestQueue *queue, Scheduler *scheduler,
                  int served, double average_wait)
{
    int waiting[NUM_FLOORS + 1];
    int elevator_floor[NUM_ELEVATORS];
    int elevator_passengers[NUM_ELEVATORS];
    int elevator_assigned[NUM_ELEVATORS];
    ElevatorDirection elevator_direction[NUM_ELEVATORS];
    ElevatorState elevator_state[NUM_ELEVATORS];

    memset(waiting, 0, sizeof(waiting));
    int queue_count = request_queue_count(queue);
    for (int i = 0; i < queue_count; i++) {
        Request request;
        if (request_queue_get(queue, i, &request) == 0 &&
            request.source_floor >= 1 &&
            request.source_floor <= NUM_FLOORS) {
            waiting[request.source_floor]++;
        }
    }

    for (int i = 0; i < elevator_count; i++) {
        if (pthread_mutex_lock(&elevators[i].elevator_lock) == 0) {
            elevator_floor[i] = elevators[i].floor;
            elevator_passengers[i] = elevators[i].passenger_count;
            elevator_assigned[i] = elevators[i].assigned_count;
            elevator_direction[i] = elevators[i].direction;
            elevator_state[i] = elevators[i].state;
            (void)pthread_mutex_unlock(&elevators[i].elevator_lock);
        } else {
            elevator_floor[i] = 0;
            elevator_passengers[i] = 0;
            elevator_assigned[i] = 0;
            elevator_direction[i] = DIRECTION_IDLE;
            elevator_state[i] = ELEVATOR_IDLE;
        }
    }

    if (pthread_mutex_lock(&display_lock) != 0) {
        return;
    }
    fputs(ANSI_HOME, stdout);
    puts(ANSI_BOLD_CYAN "ElevatorOS - Live Simulation" ANSI_RESET);
#ifdef PHASE3
    if (emergency_is_active()) {
        puts(ANSI_BOLD_RED
             "!!! FIRE ALARM - ALL ELEVATORS RETURNING TO GROUND FLOOR !!!"
             ANSI_RESET);
    }
#endif
    puts("+----------------------- Building -----------------------+");
    puts("Floor  Elevator 1  Elevator 2  Elevator 3  Waiting");

    for (int floor = NUM_FLOORS; floor >= 1; floor--) {
        printf("%4d   ", floor);
        for (int i = 0; i < elevator_count; i++) {
            if (elevator_floor[i] == floor) {
                print_elevator_block(elevator_passengers[i],
                                     elevator_direction[i],
                                     elevator_state[i]);
            } else {
                fputs("   ·   ", stdout);
            }
            fputs("      ", stdout);
        }
        printf("  %d\n", waiting[floor]);
    }

    puts("+----------------------- Status -------------------------+");
    for (int i = 0; i < elevator_count; i++) {
        const char *arrow = " ";
        if (elevator_direction[i] == DIRECTION_UP) {
            arrow = "UP";
        } else if (elevator_direction[i] == DIRECTION_DOWN) {
            arrow = "DOWN";
        } else {
            arrow = "IDLE";
        }
        const char *state_name = "IDLE";
        if (elevator_state[i] == ELEVATOR_EVACUATING) state_name = "EVACUATING";
        if (elevator_state[i] == ELEVATOR_PARKED) state_name = "PARKED";
        printf("E%d: floor %d | %s | %s | %d/%d passengers | stops %d\n",
               i + 1, elevator_floor[i], arrow, state_name,
               elevator_passengers[i], ELEVATOR_CAPACITY,
               elevator_assigned[i]);
    }
    printf("Policy: %s | Pending: %d | Served: %d | Avg wait: %.1fs\n",
           policy_name((SchedulingPolicy)scheduler->policy),
           queue_count, served, average_wait);
#ifdef PHASE3
    if (logger_is_active()) {
        printf("Logger: active (PID %ld)\n", (long)logger_get_pid());
    } else {
        puts("Logger: unavailable");
    }
    printf("Program PID: %ld\n", (long)getpid());
#endif

    puts("+----------------------- Event Feed ---------------------+");
    int displayed = event_count < EVENT_FEED_SIZE
                        ? event_count
                        : EVENT_FEED_SIZE;
    int start = event_count < EVENT_FEED_SIZE
                    ? 0
                    : next_event;
    for (int i = 0; i < displayed; i++) {
        Event *event = &events[(start + i) % EVENT_FEED_SIZE];
        if (event->priority == PRIORITY_EMERGENCY) {
            fputs(ANSI_BOLD_RED, stdout);
        } else if (event->priority == PRIORITY_VIP) {
            fputs(ANSI_YELLOW, stdout);
        } else {
            fputs(ANSI_WHITE, stdout);
        }
        puts(event->text);
        fputs(ANSI_RESET, stdout);
    }
    puts("Keys: p pause | a add | 1/2/3 policy | e emergency | c clear | s stats | x export | q quit");
    fflush(stdout);
    (void)pthread_mutex_unlock(&display_lock);
}

void ui_add_event(const char *text, RequestPriority priority)
{
    if (pthread_mutex_lock(&display_lock) != 0) {
        return;
    }
    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    char stamp[32];
    if (local != NULL) {
        (void)strftime(stamp, sizeof(stamp), "%H:%M:%S", local);
    } else {
        (void)snprintf(stamp, sizeof(stamp), "00:00:00");
    }

    Event *event = &events[next_event];
    (void)snprintf(event->text, sizeof(event->text), "[%s] %s",
                   stamp, text);
    event->priority = priority;
    next_event = (next_event + 1) % EVENT_FEED_SIZE;
    if (event_count < EVENT_FEED_SIZE) {
        event_count++;
    }
    (void)pthread_mutex_unlock(&display_lock);
}

