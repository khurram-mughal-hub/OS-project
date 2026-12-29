#ifndef ELEVATOROS_EMERGENCY_H
#define ELEVATOROS_EMERGENCY_H
#ifdef PHASE3
#include <signal.h>

void emergency_init(void);
void emergency_shutdown(void);
void emergency_trigger(void);
void emergency_clear(void);
int emergency_is_active(void);
int emergency_shutdown_requested(void);
int emergency_consume_alarm_on(void);
int emergency_consume_alarm_off(void);
int emergency_consume_shutdown(void);
volatile sig_atomic_t *emergency_get_active_flag(void);
#endif
#endif

