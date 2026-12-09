#include "stats_log.h"

#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

static pthread_mutex_t log_lock = PTHREAD_MUTEX_INITIALIZER;
static int log_enabled; /* accessed with __atomic builtins */
static char log_path[256] = STATS_LOG_PATH;
static char flag_path[256] = STATS_LOG_FLAG_PATH;

bool stats_log_enabled(void) {
    return __atomic_load_n(&log_enabled, __ATOMIC_ACQUIRE) != 0;
}

void stats_log_set_paths(const char *log, const char *flag) {
    pthread_mutex_lock(&log_lock);
    snprintf(log_path, sizeof(log_path), "%s", log != NULL ? log : STATS_LOG_PATH);
    snprintf(flag_path, sizeof(flag_path), "%s", flag != NULL ? flag : STATS_LOG_FLAG_PATH);
    pthread_mutex_unlock(&log_lock);
}

/* Caller holds log_lock. */
static void append_locked(const char *text) {
    struct stat st;
    if (stat(log_path, &st) == 0 && st.st_size > STATS_LOG_MAX_BYTES) {
        char old_path[sizeof(log_path) + 3];
        snprintf(old_path, sizeof(old_path), "%s.1", log_path);
        rename(log_path, old_path);
    }
    FILE *fp = fopen(log_path, "a");
    if (fp == NULL) {
        return;
    }
    char stamp[32] = "0000-00-00 00:00:00";
    time_t now = time(NULL);
    struct tm tm_now;
    if (localtime_r(&now, &tm_now) != NULL) {
        strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", &tm_now);
    }
    fprintf(fp, "%s %s\n", stamp, text);
    fclose(fp);
}

void stats_log_line(const char *text) {
    if (text == NULL || !stats_log_enabled()) {
        return;
    }
    pthread_mutex_lock(&log_lock);
    append_locked(text);
    pthread_mutex_unlock(&log_lock);
}

void stats_log_printf(const char *fmt, ...) {
    if (!stats_log_enabled()) {
        return;
    }
    char text[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof(text), fmt, ap);
    va_end(ap);
    stats_log_line(text);
}

void stats_log_session_begin(bool setting_enabled, const char *host, const char *app) {
    bool on = setting_enabled;
    pthread_mutex_lock(&log_lock);
    if (!on) {
        FILE *fp = fopen(flag_path, "r");
        if (fp != NULL) {
            fclose(fp);
            on = true;
        }
    }
    if (on) {
        char text[256];
        snprintf(text, sizeof(text), "stream start host=%s app=%s", host != NULL && host[0] ? host : "-",
                 app != NULL && app[0] ? app : "-");
        append_locked(text);
    }
    __atomic_store_n(&log_enabled, on ? 1 : 0, __ATOMIC_RELEASE);
    pthread_mutex_unlock(&log_lock);
}

void stats_log_session_end(void) {
    if (!stats_log_enabled()) {
        return;
    }
    pthread_mutex_lock(&log_lock);
    append_locked("stream end");
    __atomic_store_n(&log_enabled, 0, __ATOMIC_RELEASE);
    pthread_mutex_unlock(&log_lock);
}
