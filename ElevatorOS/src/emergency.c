/* File: emergency.c
 * Module 4 (Bissam Ali)
 * Purpose: Install signal handlers and expose emergency state to normal threads.
 * OS concepts used: asynchronous signal delivery and sig_atomic_t flags.
 * Important functions: emergency_init, emergency_trigger, emergency_clear.
 */
#include "emergency.h"
#ifdef PHASE3
#include <string.h>

/* Signal handlers intentionally only set volatile sig_atomic_t flags.
 * They never call printf, malloc, mutexes or other non-async-signal-safe code.
 * The UI/main loop consumes these flags and performs the real shutdown work.
 */
static volatile sig_atomic_t emergency_active_flag = 0;
static volatile sig_atomic_t emergency_alarm_on_flag = 0;
static volatile sig_atomic_t emergency_alarm_off_flag = 0;
static volatile sig_atomic_t emergency_shutdown_flag = 0;

static void emergency_signal_on(int signum)
{
    (void)signum;
    emergency_active_flag = 1;
    emergency_alarm_on_flag = 1;
}

static void emergency_signal_off(int signum)
{
    (void)signum;
    emergency_active_flag = 0;
    emergency_alarm_off_flag = 1;
}

static void emergency_signal_shutdown(int signum)
{
    (void)signum;
    emergency_shutdown_flag = 1;
}

void emergency_init(void)
{
    struct sigaction action;
    memset(&action, 0, sizeof(action));

    action.sa_handler = emergency_signal_on;
    (void)sigemptyset(&action.sa_mask);
    (void)sigaction(SIGUSR1, &action, NULL);

    action.sa_handler = emergency_signal_off;
    (void)sigaction(SIGUSR2, &action, NULL);

    action.sa_handler = emergency_signal_shutdown;
    (void)sigaction(SIGINT, &action, NULL);
    (void)sigaction(SIGTERM, &action, NULL);
}

void emergency_shutdown(void)
{
    emergency_active_flag = 0;
}

void emergency_trigger(void)
{
    emergency_active_flag = 1;
    emergency_alarm_on_flag = 1;
}

void emergency_clear(void)
{
    emergency_active_flag = 0;
    emergency_alarm_off_flag = 1;
}

int emergency_is_active(void)
{
    return emergency_active_flag != 0;
}

int emergency_shutdown_requested(void)
{
    return emergency_shutdown_flag != 0;
}

int emergency_consume_alarm_on(void)
{
    int value = emergency_alarm_on_flag != 0;
    emergency_alarm_on_flag = 0;
    return value;
}

int emergency_consume_alarm_off(void)
{
    int value = emergency_alarm_off_flag != 0;
    emergency_alarm_off_flag = 0;
    return value;
}

int emergency_consume_shutdown(void)
{
    int value = emergency_shutdown_flag != 0;
    emergency_shutdown_flag = 0;
    return value;
}

volatile sig_atomic_t *emergency_get_active_flag(void)
{
    return &emergency_active_flag;
}
#endif
