#include <pthread.h>
#include <string.h>
#include "unity.h"
#include "util/tls_threads.h"

/* A fake OpenSSL 1.0.x: four locks, records the installed callback. */
typedef void (*locking_cb)(int mode, int type, const char *file, int line);

static locking_cb installed_cb = NULL;
static int set_calls = 0;

static int fake_num_locks(void) {
    return 4;
}

static void fake_set_locking_callback(locking_cb cb) {
    installed_cb = cb;
    set_calls++;
}

static locking_cb fake_get_locking_callback(void) {
    return installed_cb;
}

static void *resolve_openssl10(const char *symbol) {
    if (strcmp(symbol, "CRYPTO_num_locks") == 0) return (void *) fake_num_locks;
    if (strcmp(symbol, "CRYPTO_set_locking_callback") == 0) return (void *) fake_set_locking_callback;
    if (strcmp(symbol, "CRYPTO_get_locking_callback") == 0) return (void *) fake_get_locking_callback;
    return NULL;
}

static void *resolve_nothing(const char *symbol) {
    (void) symbol;
    return NULL;
}

static long counter = 0;

static void *hammer(void *arg) {
    (void) arg;
    for (int i = 0; i < 200000; i++) {
        installed_cb(1, 2, __FILE__, __LINE__);
        counter++;
        installed_cb(2, 2, __FILE__, __LINE__);
    }
    return NULL;
}

void setUp(void) {
}

void tearDown(void) {
}

static void test_no_openssl10_is_a_noop(void) {
    TEST_ASSERT_FALSE(tls_threads_install(resolve_nothing));
    TEST_ASSERT_EQUAL_INT(0, set_calls);
}

static void test_installs_once_and_locks_serialise(void) {
    TEST_ASSERT_TRUE(tls_threads_install(resolve_openssl10));
    TEST_ASSERT_EQUAL_INT(1, set_calls);
    TEST_ASSERT_NOT_NULL(installed_cb);
    TEST_ASSERT_EQUAL_INT(4, tls_threads_lock_count());

    // A second install must leave the existing callback alone.
    TEST_ASSERT_FALSE(tls_threads_install(resolve_openssl10));
    TEST_ASSERT_EQUAL_INT(1, set_calls);

    // Out-of-range lock ids are ignored rather than crashing.
    installed_cb(1, 99, __FILE__, __LINE__);
    installed_cb(2, -1, __FILE__, __LINE__);

    pthread_t threads[4];
    for (int i = 0; i < 4; i++) {
        TEST_ASSERT_EQUAL_INT(0, pthread_create(&threads[i], NULL, hammer, NULL));
    }
    for (int i = 0; i < 4; i++) {
        pthread_join(threads[i], NULL);
    }
    TEST_ASSERT_EQUAL_INT64(4 * 200000, counter);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_no_openssl10_is_a_noop);
    RUN_TEST(test_installs_once_and_locks_serialise);
    return UNITY_END();
}
