#pragma once

#include <stdbool.h>

/** Appended to by stats_log_line(); rotated to STATS_LOG_PATH ".1" past STATS_LOG_MAX_BYTES. */
#define STATS_LOG_PATH "/tmp/aurora-stats.log"
/** Flag file: its existence turns the stats log on for the next stream, like the frame-diag flag. */
#define STATS_LOG_FLAG_PATH "/tmp/aurora_stats_log.enable"
#define STATS_LOG_MAX_BYTES (256 * 1024)

/**
 * Decides whether this stream is logged (settings flag or flag file) and, if so, writes
 * "stream start" with the host/app. Call once before the stream starts.
 */
void stats_log_session_begin(bool setting_enabled, const char *host, const char *app);

/** Writes "stream end" and turns logging off. No-op when the stream was not logged. */
void stats_log_session_end(void);

/** True while the current stream is being logged. Safe from any thread. */
bool stats_log_enabled(void);

/** Appends "YYYY-MM-DD HH:MM:SS <text>\n" (local time). No-op when logging is off. Thread-safe. */
void stats_log_line(const char *text);

/** printf-style stats_log_line(). */
void stats_log_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

/** Test hook: redirect the log and flag file; NULL restores the defaults. */
void stats_log_set_paths(const char *log_path, const char *flag_path);
