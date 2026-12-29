/* File: logger.c
 * Module 4 (Bissam Ali)
 * Purpose: Create a forked logger process and send fixed-size log records through a pipe.
 * OS concepts used: process creation, pipe IPC, atomic writes and process reaping.
 * Important functions: logger_init, log_event, logger_shutdown.
 */
#include "logger.h"
#ifdef PHASE3
#include <pthread.h>
#include <errno.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define LOGGER_MESSAGE_SIZE 512

typedef struct {
    char level[16];
    char text[496];
} LoggerMessage;

static pthread_mutex_t log_lock = PTHREAD_MUTEX_INITIALIZER;
static int logger_read_fd = -1;
static int logger_write_fd = -1;
static pid_t logger_pid = -1;

static const char *log_level_name(LogLevel level)
{
    if (level == LOG_REQUEST) return "REQUEST";
    if (level == LOG_MOVE) return "MOVE";
    if (level == LOG_DOOR) return "DOOR";
    if (level == LOG_SCHED) return "SCHED";
    if (level == LOG_WARN) return "WARN";
    if (level == LOG_EMERGENCY) return "EMERGENCY";
    return "INFO";
}

/* Start the pipe and logger child. A log write takes log_lock, so each full
 * fixed-size record is serialized and remains below the PIPE_BUF atomic limit.
 */
void logger_init(void)
{
    int pipe_fds[2];
    struct sigaction ignore_action;

    logger_read_fd = -1;
    logger_write_fd = -1;
    logger_pid = -1;
    if (pipe(pipe_fds) != 0) {
        fprintf(stderr, "Logger: pipe() failed: %s. Continuing without logging.\n",
                strerror(errno));
        return;
    }

    logger_pid = fork();
    if (logger_pid < 0) {
        fprintf(stderr, "Logger: fork() failed: %s. Continuing without logging.\n",
                strerror(errno));
        (void)close(pipe_fds[0]);
        (void)close(pipe_fds[1]);
        logger_pid = -1;
        return;
    }

    if (logger_pid == 0) {
        (void)close(pipe_fds[1]);
        memset(&ignore_action, 0, sizeof(ignore_action));
        ignore_action.sa_handler = SIG_IGN;
        (void)sigemptyset(&ignore_action.sa_mask);
        (void)sigaction(SIGINT, &ignore_action, NULL);
        (void)sigaction(SIGTERM, &ignore_action, NULL);
        (void)sigaction(SIGUSR1, &ignore_action, NULL);
        (void)sigaction(SIGUSR2, &ignore_action, NULL);

        time_t now = time(NULL);
        struct tm local_time;
        char date[16];
        char clock[16];
        char path[128];
        FILE *log_file;
        LoggerMessage message;

        if (localtime_r(&now, &local_time) == NULL) {
            (void)strncpy(date, "unknown", sizeof(date));
            (void)strncpy(clock, "unknown", sizeof(clock));
        } else {
            (void)strftime(date, sizeof(date), "%Y%m%d", &local_time);
            (void)strftime(clock, sizeof(clock), "%H%M%S", &local_time);
        }
        (void)snprintf(path, sizeof(path), "logs/elevatoros_%s_%s.log",
                       date, clock);
        log_file = fopen(path, "a");
        if (log_file == NULL) {
            (void)close(pipe_fds[0]);
            _exit(1);
        }

        while (1) {
            ssize_t bytes = read(pipe_fds[0], &message, sizeof(message));
            if (bytes == 0) {
                break;
            }
            if (bytes < 0) {
                if (errno == EINTR) {
                    continue;
                }
                break;
            }
            if ((size_t)bytes == sizeof(message)) {
                time_t record_time = time(NULL);
                struct tm record_local;
                char stamp[32];
                if (localtime_r(&record_time, &record_local) != NULL) {
                    (void)strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S",
                                   &record_local);
                } else {
                    (void)snprintf(stamp, sizeof(stamp), "unknown");
                }
                (void)fprintf(log_file, "[%s] [%s] %s\n",
                              stamp, message.level, message.text);
                (void)fflush(log_file);
            }
        }
        (void)fclose(log_file);
        (void)close(pipe_fds[0]);
        _exit(0);
    }

    (void)close(pipe_fds[0]);
    logger_read_fd = -1;
    logger_write_fd = pipe_fds[1];

    struct sigaction sigpipe_action;
    memset(&sigpipe_action, 0, sizeof(sigpipe_action));
    sigpipe_action.sa_handler = SIG_IGN;
    (void)sigemptyset(&sigpipe_action.sa_mask);
    (void)sigaction(SIGPIPE, &sigpipe_action, NULL);
}

/* Format and write one line to the pipe. It is not called inside a signal handler. */
void log_event(LogLevel level, const char *format, ...)
{
    LoggerMessage message;
    va_list arguments;

    if (logger_write_fd < 0 || format == NULL) {
        return;
    }
    (void)snprintf(message.level, sizeof(message.level), "%s",
                   log_level_name(level));
    va_start(arguments, format);
    (void)vsnprintf(message.text, sizeof(message.text), format, arguments);
    va_end(arguments);

    if (pthread_mutex_lock(&log_lock) == 0) {
        ssize_t result = write(logger_write_fd, &message, sizeof(message));
        if (result < 0) {
            fprintf(stderr, "Logger: write() failed: %s.\n", strerror(errno));
        } else if ((size_t)result != sizeof(message)) {
            fprintf(stderr, "Logger: incomplete log write.\n");
        }
        (void)pthread_mutex_unlock(&log_lock);
    }
}

int logger_is_active(void)
{
    return logger_write_fd >= 0 && logger_pid > 0;
}

pid_t logger_get_pid(void)
{
    return logger_pid;
}

/* Close the pipe and reap the child, preventing a zombie process on shutdown. */
void logger_shutdown(void)
{
    if (logger_write_fd >= 0) {
        (void)close(logger_write_fd);
        logger_write_fd = -1;
    }
    if (logger_pid > 0) {
        pid_t result;
        do {
            result = waitpid(logger_pid, NULL, 0);
        } while (result < 0 && errno == EINTR);
        logger_pid = -1;
    }
    (void)pthread_mutex_destroy(&log_lock);
}
#endif

