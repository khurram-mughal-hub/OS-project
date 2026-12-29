/* File: stats.c
 * Module 4 (Bissam Ali)
 * Purpose: Collect request timing and elevator utilization statistics.
 * OS concepts used: shared counters, mutex synchronization and file export.
 * Important functions: stats_record_pickup, stats_record_dropoff, stats_export_csv.
 */
#include "stats.h"
#ifdef PHASE3
#include "ui.h"
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define MAX_PICKUP_RECORDS 256

typedef struct {
    int request_id;
    time_t pickup_time;
} PickupRecord;

static pthread_mutex_t stats_lock = PTHREAD_MUTEX_INITIALIZER;
static PolicyStats policy_stats[3];
static ElevatorStats elevator_stats[NUM_ELEVATORS];
static PickupRecord pickup_records[MAX_PICKUP_RECORDS];
static SchedulingPolicy active_policy = POLICY_FCFS;
static time_t stats_start_time;

static double elapsed_seconds(time_t start, time_t end)
{
    double seconds = difftime(end, start);
    return seconds < 0 ? 0 : seconds;
}

static const char *policy_name(SchedulingPolicy policy)
{
    if (policy == POLICY_SCAN_LOOK) return "SCAN-LOOK";
    if (policy == POLICY_PRIORITY_AGING) return "PRIORITY";
    return "FCFS";
}

void stats_init(void)
{
    if (pthread_mutex_lock(&stats_lock) != 0) return;
    memset(policy_stats, 0, sizeof(policy_stats));
    memset(elevator_stats, 0, sizeof(elevator_stats));
    memset(pickup_records, 0, sizeof(pickup_records));
    active_policy = POLICY_FCFS;
    stats_start_time = time(NULL);
    (void)pthread_mutex_unlock(&stats_lock);
}

void stats_shutdown(void)
{
    (void)pthread_mutex_destroy(&stats_lock);
}

void stats_set_policy(SchedulingPolicy policy)
{
    if (pthread_mutex_lock(&stats_lock) == 0) {
        active_policy = policy;
        (void)pthread_mutex_unlock(&stats_lock);
    }
}

void stats_record_pickup(const Request *request, int elevator_id)
{
    time_t now = time(NULL);
    if (pthread_mutex_lock(&stats_lock) != 0) return;
    for (int i = 0; i < MAX_PICKUP_RECORDS; i++) {
        if (pickup_records[i].request_id == 0) {
            pickup_records[i].request_id = request->id;
            pickup_records[i].pickup_time = now;
            break;
        }
    }
    (void)pthread_mutex_unlock(&stats_lock);
    (void)elevator_id;
}

void stats_record_dropoff(const Request *request, int elevator_id)
{
    time_t now = time(NULL);
    time_t pickup_time = 0;

    if (pthread_mutex_lock(&stats_lock) != 0) return;
    for (int i = 0; i < MAX_PICKUP_RECORDS; i++) {
        if (pickup_records[i].request_id == request->id) {
            pickup_time = pickup_records[i].pickup_time;
            pickup_records[i].request_id = 0;
            pickup_records[i].pickup_time = 0;
            break;
        }
    }
    if (pickup_time != 0) {
        double waiting = elapsed_seconds(request->arrival_time, pickup_time);
        double turnaround = elapsed_seconds(request->arrival_time, now);
        PolicyStats *policy = &policy_stats[active_policy];
        int served = policy->requests_served + 1;
        policy->average_waiting_seconds =
            ((policy->average_waiting_seconds * policy->requests_served) +
             waiting) / served;
        policy->average_turnaround_seconds =
            ((policy->average_turnaround_seconds * policy->requests_served) +
             turnaround) / served;
        if (waiting > policy->maximum_waiting_seconds) {
            policy->maximum_waiting_seconds = waiting;
        }
        policy->requests_served = served;
    }
    if (elevator_id >= 1 && elevator_id <= NUM_ELEVATORS) {
        elevator_stats[elevator_id - 1].requests_served++;
    }
    (void)pthread_mutex_unlock(&stats_lock);
}

void stats_record_move(int elevator_id)
{
    if (pthread_mutex_lock(&stats_lock) != 0) return;
    if (elevator_id >= 1 && elevator_id <= NUM_ELEVATORS) {
        elevator_stats[elevator_id - 1].distance_travelled++;
    }
    (void)pthread_mutex_unlock(&stats_lock);
}

PolicyStats stats_get_policy(SchedulingPolicy policy)
{
    PolicyStats result;
    memset(&result, 0, sizeof(result));
    if (pthread_mutex_lock(&stats_lock) == 0) {
        result = policy_stats[policy];
        (void)pthread_mutex_unlock(&stats_lock);
    }
    return result;
}

ElevatorStats stats_get_elevator(int elevator_id)
{
    ElevatorStats result;
    memset(&result, 0, sizeof(result));
    if (pthread_mutex_lock(&stats_lock) == 0) {
        if (elevator_id >= 1 && elevator_id <= NUM_ELEVATORS) {
            result = elevator_stats[elevator_id - 1];
            time_t now = time(NULL);
            double run_seconds = elapsed_seconds(stats_start_time, now);
            if (run_seconds > 0) {
                double busy_seconds =
                    (double)result.distance_travelled * FLOOR_TRAVEL_MS / 1000.0;
                result.utilization_percent =
                    busy_seconds * 100.0 / run_seconds;
                if (result.utilization_percent > 100.0)
                    result.utilization_percent = 100.0;
            }
        }
        (void)pthread_mutex_unlock(&stats_lock);
    }
    return result;
}

void stats_show_screen(void)
{
    fputs(ANSI_CLEAR ANSI_HOME, stdout);
    puts(ANSI_BOLD_CYAN "ElevatorOS - Statistics" ANSI_RESET);
    puts("+------------- Policy Comparison -------------------------+");
    puts("Policy       Served  Avg wait  Max wait  Avg turnaround");
    for (int policy = POLICY_FCFS;
         policy <= POLICY_PRIORITY_AGING; policy++) {
        PolicyStats stats = stats_get_policy((SchedulingPolicy)policy);
        printf("%-12s %6d %8.1fs %8.1fs %12.1fs\n",
               policy_name((SchedulingPolicy)policy),
               stats.requests_served,
               stats.average_waiting_seconds,
               stats.maximum_waiting_seconds,
               stats.average_turnaround_seconds);
    }
    puts("+------------- Elevator Utilization ----------------------+");
    for (int i = 1; i <= NUM_ELEVATORS; i++) {
        ElevatorStats stats = stats_get_elevator(i);
        int filled = (int)(stats.utilization_percent / 10.0);
        if (filled > 10) filled = 10;
        printf("Elevator %d [", i);
        for (int bar = 0; bar < 10; bar++) {
            fputs(bar < filled ? "█" : "░", stdout);
        }
        printf("] %.0f%% | served %d | distance %d floors\n",
               stats.utilization_percent, stats.requests_served,
               stats.distance_travelled);
    }
    puts("\nPress Enter to return.");
    fflush(stdout);
    char line[16];
    (void)fgets(line, sizeof(line), stdin);
}

int stats_export_csv(void)
{
    time_t now = time(NULL);
    struct tm local;
    char date[16];
    char clock[16];
    char path[128];
    FILE *file;

    if (localtime_r(&now, &local) == NULL) return -1;
    (void)strftime(date, sizeof(date), "%Y%m%d", &local);
    (void)strftime(clock, sizeof(clock), "%H%M%S", &local);
    (void)snprintf(path, sizeof(path), "logs/stats_%s_%s.csv", date, clock);
    file = fopen(path, "w");
    if (file == NULL) return -1;
    (void)fprintf(file,
                  "policy,requests_served,average_wait_seconds,max_wait_seconds,average_turnaround_seconds\n");
    for (int policy = POLICY_FCFS;
         policy <= POLICY_PRIORITY_AGING; policy++) {
        PolicyStats stats = stats_get_policy((SchedulingPolicy)policy);
        (void)fprintf(file, "%s,%d,%.2f,%.2f,%.2f\n",
                      policy_name((SchedulingPolicy)policy),
                      stats.requests_served,
                      stats.average_waiting_seconds,
                      stats.maximum_waiting_seconds,
                      stats.average_turnaround_seconds);
    }
    if (fclose(file) != 0) return -1;
    return 0;
}

void stats_show_benchmark(const BenchmarkResult results[3])
{
    int best = 0;
    for (int i = 1; i < 3; i++) {
        if (results[i].stats.requests_served > 0 &&
            (results[i].stats.average_waiting_seconds <
             results[best].stats.average_waiting_seconds ||
             results[best].stats.requests_served == 0)) {
            best = i;
        }
    }

    fputs(ANSI_CLEAR ANSI_HOME, stdout);
    puts(ANSI_BOLD_CYAN "ElevatorOS - Policy Benchmark" ANSI_RESET);
    puts("Policy       Served  Avg wait  Max wait");
    for (int i = 0; i < 3; i++) {
        const char *name = i == 0 ? "FCFS" :
                           i == 1 ? "SCAN-LOOK" : "PRIORITY";
        if (i == best) fputs(ANSI_GREEN, stdout);
        printf("%-12s %6d %8.1fs %8.1fs\n",
               name,
               results[i].stats.requests_served,
               results[i].stats.average_waiting_seconds,
               results[i].stats.maximum_waiting_seconds);
        fputs(ANSI_RESET, stdout);
    }
    puts("\nGreen policy has the lowest average waiting time.");
    puts("Press Enter to return.");
    fflush(stdout);
    char line[16];
    (void)fgets(line, sizeof(line), stdin);
}
#endif

