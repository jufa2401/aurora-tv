#include "unity.h"
#include "stream/stats_log.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static char log_path[128];
static char old_path[136];
static char flag_path[128];

static void read_all(const char *path, char *out, size_t cap) {
    out[0] = '\0';
    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        return;
    }
    size_t n = fread(out, 1, cap - 1, fp);
    out[n] = '\0';
    fclose(fp);
}

void setUp(void) {
    snprintf(log_path, sizeof(log_path), "/tmp/aurora-stats-test-%d.log", (int) getpid());
    snprintf(old_path, sizeof(old_path), "%s.1", log_path);
    snprintf(flag_path, sizeof(flag_path), "/tmp/aurora-stats-test-%d.enable", (int) getpid());
    remove(log_path);
    remove(old_path);
    remove(flag_path);
    stats_log_set_paths(log_path, flag_path);
}

void tearDown(void) {
    stats_log_session_end();
    remove(log_path);
    remove(old_path);
    remove(flag_path);
    stats_log_set_paths(NULL, NULL);
}

void test_off_by_default_writes_nothing() {
    stats_log_session_begin(false, "host", "app");
    TEST_ASSERT_FALSE(stats_log_enabled());
    stats_log_line("hello");
    stats_log_printf("x %d", 1);
    stats_log_session_end();
    TEST_ASSERT_NOT_EQUAL(0, access(log_path, F_OK));
}

void test_setting_logs_start_lines_end_with_timestamp() {
    char buf[1024];
    stats_log_session_begin(true, "mypc", "Desktop");
    TEST_ASSERT_TRUE(stats_log_enabled());
    stats_log_line("2560x1440 H.265 FPS 60.0");
    stats_log_printf("ABR [%s] %d kbps -> %d kbps", "loss", 20000, 15000);
    stats_log_session_end();
    TEST_ASSERT_FALSE(stats_log_enabled());
    read_all(log_path, buf, sizeof(buf));

    char *line = strtok(buf, "\n");
    const char *expect[] = {"stream start host=mypc app=Desktop", "2560x1440 H.265 FPS 60.0",
                            "ABR [loss] 20000 kbps -> 15000 kbps", "stream end"};
    for (int i = 0; i < 4; i++) {
        TEST_ASSERT_NOT_NULL(line);
        /* "YYYY-MM-DD HH:MM:SS " prefix */
        TEST_ASSERT_TRUE(strlen(line) > 20);
        TEST_ASSERT_EQUAL_CHAR('-', line[4]);
        TEST_ASSERT_EQUAL_CHAR('-', line[7]);
        TEST_ASSERT_EQUAL_CHAR(' ', line[10]);
        TEST_ASSERT_EQUAL_CHAR(':', line[13]);
        TEST_ASSERT_EQUAL_CHAR(':', line[16]);
        TEST_ASSERT_EQUAL_CHAR(' ', line[19]);
        TEST_ASSERT_EQUAL_STRING(expect[i], line + 20);
        line = strtok(NULL, "\n");
    }
    TEST_ASSERT_NULL(line);
}

void test_flag_file_enables() {
    FILE *fp = fopen(flag_path, "w");
    TEST_ASSERT_NOT_NULL(fp);
    fclose(fp);
    stats_log_session_begin(false, NULL, NULL);
    TEST_ASSERT_TRUE(stats_log_enabled());
    char buf[256];
    stats_log_session_end();
    read_all(log_path, buf, sizeof(buf));
    TEST_ASSERT_NOT_NULL(strstr(buf, "stream start host=- app=-"));
}

void test_rotates_past_256_kib() {
    char line[1001];
    memset(line, 'a', sizeof(line) - 1);
    line[sizeof(line) - 1] = '\0';
    stats_log_session_begin(true, "h", "a");
    for (int i = 0; i < 300; i++) {
        stats_log_line(line);
    }
    stats_log_line("marker-after");
    struct stat st;
    TEST_ASSERT_EQUAL_INT(0, stat(old_path, &st));
    TEST_ASSERT_TRUE(st.st_size > STATS_LOG_MAX_BYTES);
    TEST_ASSERT_EQUAL_INT(0, stat(log_path, &st));
    TEST_ASSERT_TRUE(st.st_size <= STATS_LOG_MAX_BYTES + 1100);
    static char buf[65536];
    read_all(log_path, buf, sizeof(buf));
    TEST_ASSERT_NOT_NULL(strstr(buf, "marker-after"));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_off_by_default_writes_nothing);
    RUN_TEST(test_setting_logs_start_lines_end_with_timestamp);
    RUN_TEST(test_flag_file_enables);
    RUN_TEST(test_rotates_past_256_kib);
    return UNITY_END();
}
