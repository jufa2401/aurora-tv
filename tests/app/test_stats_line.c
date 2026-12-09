#include "unity.h"
#include "ui/streaming/stats_line.h"

#include <string.h>

void setUp(void) {
}

void tearDown(void) {
}

static streaming_stats_line_t full_inputs(void) {
    streaming_stats_line_t in;
    memset(&in, 0, sizeof(in));
    in.width = 2560;
    in.height = 1440;
    in.codec = "H.265";
    in.fps = 60.2f;
    in.rtt_ms = 6;
    in.rtt_variance_ms = 1;
    in.loss_pct = 0.0f;
    in.bitrate_mbps = 10.8f;
    in.have_render = in.have_decode = in.have_encode = true;
    in.render_ms = 0.0f;
    in.decode_ms = 19.74f;
    in.encode_ms = 20.3f;
    in.audio_channels = "5.1";
    in.cpu_pct = 19;
    in.ram_pct = 68;
    return in;
}

void test_full_line_matches_overlay_text() {
    char buf[384];
    streaming_stats_line_t in = full_inputs();
    size_t n = streaming_format_stats_line(buf, sizeof(buf), &in);
    TEST_ASSERT_EQUAL_STRING("2560x1440 H.265 FPS 60.2 RTT 6/1 ms FD 0.00% BW 10.8 Mbps "
                             "|S 0.00ms \xb7 D 19.74ms \xb7 En 20.3ms | 5.1 C19% R68%", buf);
    TEST_ASSERT_EQUAL_UINT(strlen(buf), n);
}

void test_log_separator_is_utf8_middle_dot() {
    char buf[384];
    streaming_stats_line_t in = full_inputs();
    in.sep = STREAMING_STATS_SEP_LOG;
    streaming_format_stats_line(buf, sizeof(buf), &in);
    TEST_ASSERT_EQUAL_STRING("2560x1440 H.265 FPS 60.2 RTT 6/1 ms FD 0.00% BW 10.8 Mbps "
                             "|S 0.00ms \xc2\xb7 D 19.74ms \xc2\xb7 En 20.3ms | 5.1 C19% R68%", buf);
}

void test_hdr_and_audio_trouble() {
    char buf[384];
    streaming_stats_line_t in = full_inputs();
    in.hdr = true;
    in.loss_pct = 1.234f;
    in.audio_feed_failures = 2;
    in.audio_max_gap_ms = 55;
    streaming_format_stats_line(buf, sizeof(buf), &in);
    TEST_ASSERT_NOT_NULL(strstr(buf, "H.265 HDR FPS 60.2"));
    TEST_ASSERT_NOT_NULL(strstr(buf, "FD 1.23%"));
    TEST_ASSERT_NOT_NULL(strstr(buf, " | 5.1 AF 2 AG 55 C19% R68%"));
}

void test_audio_gap_alone_triggers_af_ag() {
    char buf[384];
    streaming_stats_line_t in = full_inputs();
    in.audio_max_gap_ms = 40;
    streaming_format_stats_line(buf, sizeof(buf), &in);
    TEST_ASSERT_NOT_NULL(strstr(buf, " | 5.1 AF 0 AG 40 "));
    in.audio_max_gap_ms = 39;
    streaming_format_stats_line(buf, sizeof(buf), &in);
    TEST_ASSERT_NULL(strstr(buf, "AF"));
}

void test_missing_timings_and_load() {
    char buf[384];
    streaming_stats_line_t in = full_inputs();
    in.have_render = false;
    in.have_encode = false;
    in.cpu_pct = -1;
    streaming_format_stats_line(buf, sizeof(buf), &in);
    TEST_ASSERT_EQUAL_STRING("2560x1440 H.265 FPS 60.2 RTT 6/1 ms FD 0.00% BW 10.8 Mbps "
                             "|D 19.74ms | 5.1 R68%", buf);

    in.have_decode = false;
    in.ram_pct = -1;
    streaming_format_stats_line(buf, sizeof(buf), &in);
    TEST_ASSERT_EQUAL_STRING("2560x1440 H.265 FPS 60.2 RTT 6/1 ms FD 0.00% BW 10.8 Mbps | 5.1", buf);
}

void test_unknown_fields_fall_back() {
    char buf[384];
    streaming_stats_line_t in;
    memset(&in, 0, sizeof(in));
    in.width = -1;
    in.height = -1;
    in.cpu_pct = -1;
    in.ram_pct = -1;
    streaming_format_stats_line(buf, sizeof(buf), &in);
    TEST_ASSERT_EQUAL_STRING("0x0 - FPS 0.0 RTT 0/0 ms FD 0.00% BW 0.0 Mbps | -", buf);
}

void test_truncates_without_overflow() {
    char buf[16];
    streaming_stats_line_t in = full_inputs();
    size_t n = streaming_format_stats_line(buf, sizeof(buf), &in);
    TEST_ASSERT_EQUAL_UINT(sizeof(buf) - 1, n);
    TEST_ASSERT_EQUAL_UINT(sizeof(buf) - 1, strlen(buf));
    TEST_ASSERT_EQUAL_UINT(0, streaming_format_stats_line(buf, 0, &in));
    char one[1] = {'x'};
    TEST_ASSERT_EQUAL_UINT(0, streaming_format_stats_line(one, sizeof(one), &in));
    TEST_ASSERT_EQUAL_CHAR('\0', one[0]);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_full_line_matches_overlay_text);
    RUN_TEST(test_log_separator_is_utf8_middle_dot);
    RUN_TEST(test_hdr_and_audio_trouble);
    RUN_TEST(test_audio_gap_alone_triggers_af_ag);
    RUN_TEST(test_missing_timings_and_load);
    RUN_TEST(test_unknown_fields_fall_back);
    RUN_TEST(test_truncates_without_overflow);
    return UNITY_END();
}
