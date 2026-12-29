/* File: main.c
 * Module: Shared
 * Purpose: Program entry point and Step 5 menu and live terminal UI.
 * OS concepts used: POSIX startup, pthreads, scheduling and synchronization.
 * Important functions: main.
 */
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include "generator.h"
#include "elevator.h"
#include "request.h"
#include "request_queue.h"
#include "scheduler.h"
#include "dispatcher.h"
#include "utils.h"
#include "ui.h"
#include <stdlib.h>
#ifdef PHASE3
#include "logger.h"
#include "stats.h"
#include "emergency.h"
#endif
#include <unistd.h>

static volatile sig_atomic_t running = 0;
static volatile sig_atomic_t paused_flag = 0;
static int threads_started = 0;

static void stop_simulation(RequestQueue *queue,
                            Elevator elevators[NUM_ELEVATORS],
                            pthread_t *generator_thread_id,
                            pthread_t *dispatcher_thread_id)
{
    running = 0;
    paused_flag = 0;
    (void)sem_post(&queue->pending_items);
    for (int i = 0; i < NUM_ELEVATORS; i++) {
        elevator_wake(&elevators[i]);
    }
    (void)pthread_join(*dispatcher_thread_id, NULL);
    (void)pthread_join(*generator_thread_id, NULL);
    for (int i = 0; i < NUM_ELEVATORS; i++) {
        (void)pthread_join(elevators[i].thread, NULL);
    }
    threads_started = 0;
}

static void add_manual_request(RequestQueue *queue, int *next_id)
{
    int source;
    int destination;
    int priority_value;
    RequestPriority priority;

    ui_enable_line_input();
    printf("Source floor (1-%d): ", NUM_FLOORS);
    fflush(stdout);
    if (scanf("%d", &source) != 1) {
        ui_enable_key_input();
        return;
    }
    printf("Destination floor (1-%d): ", NUM_FLOORS);
    fflush(stdout);
    if (scanf("%d", &destination) != 1) {
        ui_enable_key_input();
        return;
    }
    printf("Priority (0 Normal, 1 VIP, 2 Emergency): ");
    fflush(stdout);
    if (scanf("%d", &priority_value) != 1) {
        ui_enable_key_input();
        return;
    }

    if (source < 1 || source > NUM_FLOORS ||
        destination < 1 || destination > NUM_FLOORS ||
        source == destination) {
        puts("Invalid request.");
        ui_enable_key_input();
        return;
    }
    priority = (priority_value == 1) ? PRIORITY_VIP :
               (priority_value == 2) ? PRIORITY_EMERGENCY :
               PRIORITY_NORMAL;
    Request request = request_create((*next_id)++, source, destination,
                                     priority);
    if (request_queue_push(queue, request) == 0) {
        char event[160];
        (void)snprintf(event, sizeof(event),
                       "Request #%d floor %d -> %d (%s)",
                       request.id, source, destination,
                       request_priority_name(priority));
        ui_add_event(event, priority);
#ifdef PHASE3
        log_event(LOG_REQUEST, "Manual request #%d floor %d -> %d (%s)",
                  request.id, source, destination,
                  request_priority_name(priority));
#endif
    }
    ui_enable_key_input();
}

#ifdef PHASE3
/* Run the three policies against the same seeded request sequence.
 * BENCHMARK_SPEED_FACTOR divides travel and door timing to keep the demo quick.
 */
static void run_policy_benchmark(RequestQueue *queue,
                                 Scheduler *scheduler,
                                 Dispatcher *dispatcher,
                                 Generator *generator,
                                 Elevator elevators[NUM_ELEVATORS],
                                 pthread_t *dispatcher_thread_id,
                                 pthread_t *generator_thread_id)
{
    BenchmarkResult results[3];
    unsigned int seed = 731992u;
    Request sequence[24];
    volatile sig_atomic_t benchmark_paused = 1;

    for (int i = 0; i < 24; i++) {
        int source = rand_r(&seed) % NUM_FLOORS + 1;
        int destination = rand_r(&seed) % NUM_FLOORS + 1;
        int priority_roll = rand_r(&seed) % 100;
        RequestPriority priority =
            priority_roll < 75 ? PRIORITY_NORMAL :
            priority_roll < 95 ? PRIORITY_VIP :
            PRIORITY_EMERGENCY;
        if (destination == source) {
            destination = source == NUM_FLOORS ? source - 1 : source + 1;
        }
        sequence[i] = request_create(i + 1, source, destination, priority);
    }

    generator_set_benchmark_paused(generator, &benchmark_paused);

    for (int policy_index = 0;
         policy_index <= POLICY_PRIORITY_AGING; policy_index++) {
        SchedulingPolicy policy = (SchedulingPolicy)policy_index;
        if (request_queue_clear(queue) != 0) {
            continue;
        }
        stats_init();
        stats_set_policy(policy);
        scheduler_set_policy(scheduler, policy);

        for (int i = 0; i < NUM_ELEVATORS; i++) {
            if (pthread_mutex_lock(&elevators[i].elevator_lock) == 0) {
                elevators[i].floor = 1;
                elevators[i].passenger_count = 0;
                elevators[i].onboard_count = 0;
                elevators[i].assigned_count = 0;
                elevators[i].direction = DIRECTION_IDLE;
                elevators[i].state = ELEVATOR_IDLE;
                (void)pthread_mutex_unlock(&elevators[i].elevator_lock);
            }
            elevator_set_benchmark(&elevators[i], 1);
        }

        for (int i = 0; i < 24; i++) {
            (void)request_queue_push(queue, sequence[i]);
        }

        running = 1;
        paused_flag = 0;
        for (int i = 0; i < NUM_ELEVATORS; i++) {
            if (pthread_create(&elevators[i].thread, NULL,
                               elevator_thread, &elevators[i]) != 0) {
                running = 0;
            }
        }
        if (pthread_create(dispatcher_thread_id, NULL,
                           dispatcher_thread, dispatcher) != 0) {
            running = 0;
        }
        if (pthread_create(generator_thread_id, NULL,
                           generator_thread, generator) != 0) {
            running = 0;
        }

        int elapsed_seconds = 0;
        while (running &&
               elapsed_seconds <
               BENCHMARK_DURATION_SECONDS / BENCHMARK_SPEED_FACTOR) {
            ui_draw_live(elevators, NUM_ELEVATORS, queue,
                         scheduler, 0, 0.0);
            utils_sleep_ms(1000);
            elapsed_seconds++;
        }

        stop_simulation(queue, elevators, generator_thread_id,
                        dispatcher_thread_id);
        results[policy_index].policy = policy;
        results[policy_index].stats = stats_get_policy(policy);
        for (int i = 0; i < NUM_ELEVATORS; i++) {
            elevator_set_benchmark(&elevators[i], 0);
        }
    }

    generator_set_benchmark_paused(generator, NULL);
    stats_show_benchmark(results);
}
#endif

int main(void)
{
    Elevator elevators[NUM_ELEVATORS];
    RequestQueue queue;
    Scheduler scheduler;
    Dispatcher dispatcher;
    Generator generator;
    pthread_t dispatcher_thread_id;
    pthread_t generator_thread_id;
    int next_request_id = 1;
    char choice[16];

#ifdef PHASE3
    logger_init();
    stats_init();
    emergency_init();
#endif
    if (request_queue_init(&queue) != 0) {
        fprintf(stderr, "Failed to initialize request queue.\n");
#ifdef PHASE3
        logger_shutdown();
#endif
        return 1;
    }
    for (int i = 0; i < NUM_ELEVATORS; i++) {
        if (elevator_init(&elevators[i], i + 1) != 0) {
            fprintf(stderr, "Failed to initialize elevator %d.\n", i + 1);
            request_queue_destroy(&queue);
#ifdef PHASE3
            logger_shutdown();
#endif
            return 1;
        }
        elevator_set_running(&elevators[i], &running);
        elevator_set_paused(&elevators[i], &paused_flag);
#ifdef PHASE3
        elevator_set_queue(&elevators[i], &queue);
        elevator_set_emergency(&elevators[i],
                               emergency_get_active_flag());
#endif
    }

    scheduler_init(&scheduler, POLICY_FCFS, elevators, NUM_ELEVATORS);
    dispatcher_init(&dispatcher, &scheduler, &queue);
    dispatcher_set_running(&dispatcher, &running);
    dispatcher_set_paused(&dispatcher, &paused_flag);
    generator_init(&generator, &queue, REQUEST_INTERVAL_MIN_SEC,
                   REQUEST_INTERVAL_MAX_SEC);
    generator_set_running(&generator, &running);
    generator_set_paused(&generator, &paused_flag);
#ifdef PHASE3
    dispatcher_set_emergency(&dispatcher, emergency_get_active_flag());
    generator_set_emergency(&generator, emergency_get_active_flag());
#endif

    ui_init();
    ui_enable_line_input();
    while (1) {
#ifdef PHASE3
        if (emergency_consume_shutdown()) {
            break;
        }
#endif
        fputs(ANSI_CLEAR ANSI_HOME, stdout);
        ui_show_banner();
        ui_show_menu();
        if (fgets(choice, sizeof(choice), stdin) == NULL) {
            break;
        }

        if (choice[0] == '1') {
            running = 1;
            paused_flag = 0;
            threads_started = 1;
            for (int i = 0; i < NUM_ELEVATORS; i++) {
                if (pthread_create(&elevators[i].thread, NULL,
                                   elevator_thread, &elevators[i]) != 0) {
                    running = 0;
                    threads_started = 0;
                    break;
                }
            }
            if (pthread_create(&dispatcher_thread_id, NULL,
                               dispatcher_thread, &dispatcher) != 0) {
                running = 0;
            }
            if (pthread_create(&generator_thread_id, NULL,
                               generator_thread, &generator) != 0) {
                running = 0;
            }

            ui_enable_key_input();
            while (running) {
#ifdef PHASE3
                if (emergency_consume_shutdown()) {
                    running = 0;
                }
                if (emergency_consume_alarm_on()) {
                    ui_add_event("FIRE ALARM - emergency evacuation started",
                                 PRIORITY_EMERGENCY);
                    log_event(LOG_EMERGENCY,
                              "Fire alarm activated; elevators evacuating");
                }
                if (emergency_consume_alarm_off()) {
                    ui_add_event("System resumed after fire alarm",
                                 PRIORITY_NORMAL);
                    log_event(LOG_EMERGENCY,
                              "Fire alarm cleared; system resumed");
                    for (int i = 0; i < NUM_ELEVATORS; i++) {
                        elevator_wake(&elevators[i]);
                    }
                }
#endif
#ifdef PHASE3
                PolicyStats current_stats =
                    stats_get_policy((SchedulingPolicy)scheduler.policy);
                ui_draw_live(elevators, NUM_ELEVATORS, &queue,
                             &scheduler, current_stats.requests_served,
                             current_stats.average_waiting_seconds);
#else
                ui_draw_live(elevators, NUM_ELEVATORS, &queue,
                             &scheduler, 0, 0.0);
#endif
                char key;
                ssize_t bytes = read(STDIN_FILENO, &key, 1);
                if (bytes == 1) {
                    if (key == 'p') {
                        paused_flag = !paused_flag;
                        ui_add_event(paused_flag ? "Simulation paused"
                                                 : "Simulation resumed",
                                     PRIORITY_NORMAL);
                    } else if (key == 'a') {
                        add_manual_request(&queue, &next_request_id);
                    } else if (key == '1') {
                        scheduler_set_policy(&scheduler, POLICY_FCFS);
#ifdef PHASE3
                        log_event(LOG_SCHED, "Scheduling policy changed to FCFS");
                        stats_set_policy(POLICY_FCFS);
#endif
                    } else if (key == '2') {
                        scheduler_set_policy(&scheduler, POLICY_SCAN_LOOK);
#ifdef PHASE3
                        log_event(LOG_SCHED, "Scheduling policy changed to SCAN-LOOK");
                        stats_set_policy(POLICY_SCAN_LOOK);
#endif
                    } else if (key == '3') {
                        scheduler_set_policy(&scheduler,
                                             POLICY_PRIORITY_AGING);
#ifdef PHASE3
                        log_event(LOG_SCHED,
                                  "Scheduling policy changed to Priority-aging");
                        stats_set_policy(POLICY_PRIORITY_AGING);
#endif
                    } else if (key == 's') {
#ifdef PHASE3
                        ui_enable_line_input();
                        stats_show_screen();
                        ui_enable_key_input();
#endif
                    } else if (key == 'x') {
#ifdef PHASE3
                        if (stats_export_csv() == 0) {
                            ui_add_event("Statistics exported to CSV",
                                         PRIORITY_NORMAL);
                        } else {
                            ui_add_event("Statistics CSV export failed",
                                         PRIORITY_NORMAL);
                        }
#endif
                    } else if (key == 'e') {
#ifdef PHASE3
                        emergency_trigger();
                        for (int i = 0; i < NUM_ELEVATORS; i++) {
                            elevator_wake(&elevators[i]);
                        }
#endif
                    } else if (key == 'c') {
#ifdef PHASE3
                        emergency_clear();
                        for (int i = 0; i < NUM_ELEVATORS; i++) {
                            elevator_wake(&elevators[i]);
                        }
#endif
                    } else if (key == 'q') {
                        running = 0;
                    }
                }
                utils_sleep_ms(200);
            }
            stop_simulation(&queue, elevators, &generator_thread_id,
                            &dispatcher_thread_id);
            ui_enable_line_input();
        } else if (choice[0] == '2') {
            ui_enable_line_input();
            printf("Policy (1 FCFS, 2 SCAN-LOOK, 3 Priority-aging): ");
            fflush(stdout);
            char policy_choice[16];
            if (fgets(policy_choice, sizeof(policy_choice), stdin) != NULL) {
                if (policy_choice[0] == '1') {
                    scheduler_set_policy(&scheduler, POLICY_FCFS);
#ifdef PHASE3
                    log_event(LOG_SCHED, "Scheduling policy changed to FCFS");
                    stats_set_policy(POLICY_FCFS);
#endif
                } else if (policy_choice[0] == '2') {
                    scheduler_set_policy(&scheduler, POLICY_SCAN_LOOK);
#ifdef PHASE3
                    log_event(LOG_SCHED, "Scheduling policy changed to SCAN-LOOK");
                    stats_set_policy(POLICY_SCAN_LOOK);
#endif
                } else if (policy_choice[0] == '3') {
                    scheduler_set_policy(&scheduler,
                                         POLICY_PRIORITY_AGING);
#ifdef PHASE3
                    log_event(LOG_SCHED,
                              "Scheduling policy changed to Priority-aging");
                    stats_set_policy(POLICY_PRIORITY_AGING);
#endif
                }
            }
        } else if (choice[0] == '3') {
            add_manual_request(&queue, &next_request_id);
            ui_enable_line_input();
        } else if (choice[0] == '4') {
            paused_flag = !paused_flag;
        } else if (choice[0] == '5') {
            ui_enable_line_input();
            int minimum;
            int maximum;
            printf("Minimum speed seconds: ");
            fflush(stdout);
            if (scanf("%d", &minimum) == 1) {
                printf("Maximum speed seconds: ");
                fflush(stdout);
                if (scanf("%d", &maximum) == 1 &&
                    minimum >= 1 && maximum >= minimum) {
                    generator.interval_min_sec = minimum;
                    generator.interval_max_sec = maximum;
                }
            }
        } else if (choice[0] == '6') {
#ifdef PHASE3
            ui_enable_line_input();
            stats_show_screen();
#else
            puts("Statistics are available in the full build.");
#endif
            ui_enable_line_input();
        } else if (choice[0] == '7') {
#ifdef PHASE3
            ui_enable_line_input();
            run_policy_benchmark(&queue, &scheduler, &dispatcher,
                                 &generator, elevators,
                                 &dispatcher_thread_id,
                                 &generator_thread_id);
            ui_enable_line_input();
#else
            puts("Benchmark mode is available in the full build.");
#endif
        } else if (choice[0] == '8') {
#ifdef PHASE3
            emergency_trigger();
            ui_add_event("FIRE ALARM - emergency evacuation started",
                         PRIORITY_EMERGENCY);
            log_event(LOG_EMERGENCY,
                      "Fire alarm activated from emergency demo menu");
            puts("Emergency mode active. Press Enter to clear and resume.");
            fflush(stdout);
            (void)fgets(choice, sizeof(choice), stdin);
            emergency_clear();
            ui_add_event("System resumed after fire alarm",
                         PRIORITY_NORMAL);
            log_event(LOG_EMERGENCY,
                      "Fire alarm cleared from emergency demo menu");
#else
            puts("Emergency mode is available in the full build.");
#endif
        } else if (choice[0] == '9') {
            break;
        }
    }

    ui_shutdown();
    request_queue_destroy(&queue);
    for (int i = 0; i < NUM_ELEVATORS; i++) {
        elevator_destroy(&elevators[i]);
    }
#ifdef PHASE3
    emergency_shutdown();
    stats_shutdown();
    logger_shutdown();
#endif
    return 0;
}

