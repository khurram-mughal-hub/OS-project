/* File: utils.c
 * Module 4 (Bissam Ali)
 * Purpose: Timing and random helper placeholders.
 * OS concepts used: clocks and thread-safe sleep helpers.
 * Important functions: utils_sleep_ms, utils_random_int.
 */
#include "utils.h"

void utils_sleep_ms(long milliseconds) { (void)milliseconds; }
long utils_elapsed_seconds(time_t start) { return (long)(time(NULL) - start); }
int utils_random_int(int minimum, int maximum) { (void)minimum; (void)maximum; return minimum; }
void utils_seed_random(void) {}

