#ifndef ELEVATOROS_STATS_H
#define ELEVATOROS_STATS_H
#ifdef PHASE3
#include "config.h"
#include "request.h"

typedef struct {
    int requests_served;
    double average_waiting_seconds;
    double maximum_waiting_seconds;
    double average_turnaround_seconds;
} PolicyStats;

typedef struct {
    int requests_served;
    int distance_travelled;
    double utilization_percent;
} ElevatorStats;

typedef struct {
    SchedulingPolicy policy;
    PolicyStats stats;
} BenchmarkResult;

void stats_init(void);
void stats_shutdown(void);
void stats_set_policy(SchedulingPolicy policy);
void stats_record_pickup(const Request *request, int elevator_id);
void stats_record_dropoff(const Request *request, int elevator_id);
void stats_record_move(int elevator_id);
PolicyStats stats_get_policy(SchedulingPolicy policy);
ElevatorStats stats_get_elevator(int elevator_id);
void stats_show_screen(void);
int stats_export_csv(void);
void stats_show_benchmark(const BenchmarkResult results[3]);
#endif
#endif

