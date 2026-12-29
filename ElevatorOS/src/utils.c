/* File: utils.c
 * Module 4 (Bissam Ali)
 * Purpose: Timing and random-number helpers.
 * OS concepts used: POSIX clocks and thread-safe random helper state.
 * Important functions: utils_sleep_ms, utils_random_int, utils_seed_random.
 */
#include "utils.h"
#include <errno.h>
#include <pthread.h>
#include <stdlib.h>
#include <time.h>

static pthread_mutex_t random_lock = PTHREAD_MUTEX_INITIALIZER;

/* Sleep for milliseconds without busy waiting. nanosleep resumes for EINTR. */
void utils_sleep_ms(long milliseconds)
{
    struct timespec remaining;
    struct timespec delay;

    delay.tv_sec = milliseconds / 1000L;
    delay.tv_nsec = (milliseconds % 1000L) * 1000000L;
    remaining = delay;

    while (nanosleep(&remaining, &remaining) == -1 && errno == EINTR) {
    }
}

/* Return whole seconds elapsed since a recorded start time. */
long utils_elapsed_seconds(time_t start)
{
    time_t now = time(NULL);
    if (now == (time_t)-1 || now < start) {
        return 0;
    }
    return (long)(now - start);
}

/* Return an inclusive random integer while serializing access to rand(). */
int utils_random_int(int minimum, int maximum)
{
    int value;

    if (minimum > maximum) {
        int temporary = minimum;
        minimum = maximum;
        maximum = temporary;
    }

    if (pthread_mutex_lock(&random_lock) != 0) {
        return minimum;
    }
    value = minimum + (rand() % (maximum - minimum + 1));
    (void)pthread_mutex_unlock(&random_lock);
    return value;
}

/* Seed the pseudo-random generator once for all producer and test requests. */
void utils_seed_random(void)
{
    unsigned int seed = (unsigned int)time(NULL);
    struct timespec now;

    if (clock_gettime(CLOCK_MONOTONIC, &now) == 0) {
        seed ^= (unsigned int)now.tv_nsec;
    }

    if (pthread_mutex_lock(&random_lock) == 0) {
        srand(seed);
        (void)pthread_mutex_unlock(&random_lock);
    }
}

