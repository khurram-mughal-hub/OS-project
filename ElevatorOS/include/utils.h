#ifndef ELEVATOROS_UTILS_H
#define ELEVATOROS_UTILS_H

#include <time.h>

void utils_sleep_ms(long milliseconds);
long utils_elapsed_seconds(time_t start);
int utils_random_int(int minimum, int maximum);
void utils_seed_random(void);

#endif

