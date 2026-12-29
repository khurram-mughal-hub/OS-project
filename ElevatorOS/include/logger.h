#ifndef ELEVATOROS_LOGGER_H
#define ELEVATOROS_LOGGER_H

#ifdef PHASE3
#include <sys/types.h>

typedef enum {
    LOG_INFO = 0,
    LOG_REQUEST,
    LOG_MOVE,
    LOG_DOOR,
    LOG_SCHED,
    LOG_WARN,
    LOG_EMERGENCY
} LogLevel;

void logger_init(void);
void logger_shutdown(void);
void log_event(LogLevel level, const char *format, ...);
int logger_is_active(void);
pid_t logger_get_pid(void);
#else
#define log_event(level, format, ...) ((void)0)
#endif

#endif

