#include "stats_line.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    char *buf;
    size_t len;
    size_t used;
} line_out_t;

static void out_printf(line_out_t *out, const char *fmt, ...) {
    if (out->used + 1 >= out->len) {
        return;
    }
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(out->buf + out->used, out->len - out->used, fmt, ap);
    va_end(ap);
    if (n < 0) {
        return;
    }
    if ((size_t) n >= out->len - out->used) {
        out->used = out->len - 1;
    } else {
        out->used += (size_t) n;
    }
}

size_t streaming_format_stats_line(char *buf, size_t len, const streaming_stats_line_t *in) {
    if (buf == NULL || len == 0) {
        return 0;
    }
    buf[0] = '\0';
    if (in == NULL) {
        return 0;
    }
    line_out_t out = {.buf = buf, .len = len, .used = 0};
    const char *sep = in->sep != NULL ? in->sep : STREAMING_STATS_SEP_OVERLAY;
    const char *codec = in->codec != NULL ? in->codec : "-";
    const char *audio_ch = (in->audio_channels != NULL && in->audio_channels[0] != '\0') ? in->audio_channels : "-";

    out_printf(&out, "%dx%d %s%s FPS %.1f RTT %u/%u ms FD %.2f%% BW %.1f Mbps",
               in->width > 0 ? in->width : 0, in->height > 0 ? in->height : 0, codec, in->hdr ? " HDR" : "",
               in->fps, in->rtt_ms, in->rtt_variance_ms, in->loss_pct, in->bitrate_mbps);

    if (in->have_render || in->have_decode || in->have_encode) {
        out_printf(&out, " |");
        bool first = true;
        if (in->have_render) {
            out_printf(&out, "%sS %.2fms", first ? "" : sep, in->render_ms);
            first = false;
        }
        if (in->have_decode) {
            out_printf(&out, "%sD %.2fms", first ? "" : sep, in->decode_ms);
            first = false;
        }
        if (in->have_encode) {
            out_printf(&out, "%sEn %.1fms", first ? "" : sep, in->encode_ms);
        }
    }

    if (in->audio_feed_failures > 0 || in->audio_max_gap_ms >= 40) {
        out_printf(&out, " | %s AF %u AG %u", audio_ch, in->audio_feed_failures, in->audio_max_gap_ms);
    } else {
        out_printf(&out, " | %s", audio_ch);
    }

    if (in->ram_pct >= 0) {
        if (in->cpu_pct >= 0) {
            out_printf(&out, " C%d%% R%d%%", in->cpu_pct, in->ram_pct);
        } else {
            out_printf(&out, " R%d%%", in->ram_pct);
        }
    }
    return out.used;
}
