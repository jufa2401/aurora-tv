#pragma once

#include <stdbool.h>
#include <stddef.h>

/** Separator between the render/decode/encode timings: a lone 0xB7 byte, as the overlay has always used. */
#define STREAMING_STATS_SEP_OVERLAY " \xb7 "
/** The same separator as valid UTF-8 (U+00B7), for the stats log file. */
#define STREAMING_STATS_SEP_LOG " \xc2\xb7 "

/** Everything the compact stats line shows, already reduced to plain numbers. */
typedef struct {
    int width, height;
    /** Short codec name, e.g. "H.265"; NULL is shown as "-". */
    const char *codec;
    bool hdr;
    float fps;
    unsigned rtt_ms, rtt_variance_ms;
    float loss_pct;
    float bitrate_mbps;
    /** Each timing is only shown when its have_* flag is set. */
    bool have_render, have_decode, have_encode;
    float render_ms, decode_ms, encode_ms;
    /** "5.1", "7.1", "2ch"...; NULL or "" is shown as "-". */
    const char *audio_channels;
    unsigned audio_feed_failures, audio_max_gap_ms;
    /** Negative = unknown (not shown). RAM is required for the CPU/RAM suffix to appear. */
    int cpu_pct, ram_pct;
    /** Timing separator; NULL = STREAMING_STATS_SEP_OVERLAY. */
    const char *sep;
} streaming_stats_line_t;

/**
 * Formats the compact stats overlay line, e.g.
 * "2560x1440 H.265 FPS 60.2 RTT 6/1 ms FD 0.00% BW 10.8 Mbps |S 0.00ms · D 19.74ms · En 20.3ms | 5.1 C19% R68%".
 * Always NUL-terminates when len > 0; truncates rather than overflowing.
 * Returns the length written (excluding the NUL).
 */
size_t streaming_format_stats_line(char *buf, size_t len, const streaming_stats_line_t *in);
