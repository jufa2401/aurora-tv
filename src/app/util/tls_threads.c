#include "tls_threads.h"

#include <curl/curl.h>
#include <dlfcn.h>
#include <pthread.h>
#include <stdlib.h>

#include "logging.h"

/* OpenSSL 1.0.x ABI, resolved at runtime so we neither link nor include OpenSSL. */
#define TLS_CRYPTO_LOCK 1

typedef int (*crypto_num_locks_fn)(void);

typedef void (*crypto_locking_cb)(int mode, int type, const char *file, int line);

typedef void (*crypto_set_locking_callback_fn)(crypto_locking_cb cb);

typedef crypto_locking_cb (*crypto_get_locking_callback_fn)(void);

static pthread_mutex_t *tls_locks = NULL;
static int tls_lock_count = 0;

static void tls_locking_callback(int mode, int type, const char *file, int line) {
    (void) file;
    (void) line;
    if (type < 0 || type >= tls_lock_count) {
        return;
    }
    if (mode & TLS_CRYPTO_LOCK) {
        pthread_mutex_lock(&tls_locks[type]);
    } else {
        pthread_mutex_unlock(&tls_locks[type]);
    }
}

bool tls_threads_install(tls_threads_resolver_fn resolve) {
    crypto_num_locks_fn num_locks = (crypto_num_locks_fn) resolve("CRYPTO_num_locks");
    crypto_set_locking_callback_fn set_cb =
            (crypto_set_locking_callback_fn) resolve("CRYPTO_set_locking_callback");
    crypto_get_locking_callback_fn get_cb =
            (crypto_get_locking_callback_fn) resolve("CRYPTO_get_locking_callback");
    if (num_locks == NULL || set_cb == NULL) {
        // OpenSSL 1.1+ (locks itself), another TLS backend, or no OpenSSL at all.
        return false;
    }
    if (get_cb != NULL && get_cb() != NULL) {
        // Someone else in the process already installed callbacks; leave theirs.
        return false;
    }
    int count = num_locks();
    if (count <= 0) {
        return false;
    }
    pthread_mutex_t *locks = calloc((size_t) count, sizeof(pthread_mutex_t));
    if (locks == NULL) {
        return false;
    }
    for (int i = 0; i < count; i++) {
        pthread_mutex_init(&locks[i], NULL);
    }
    tls_locks = locks;
    tls_lock_count = count;
    // OpenSSL 1.0.x's default thread id is the address of errno, which is per-thread
    // with glibc, so CRYPTO_THREADID_set_callback is not needed.
    set_cb(tls_locking_callback);
    return true;
}

int tls_threads_lock_count(void) {
    return tls_lock_count;
}

static void *tls_dlsym(const char *symbol) {
    return dlsym(RTLD_DEFAULT, symbol);
}

bool tls_threads_init(void) {
    bool installed = tls_threads_install(tls_dlsym);
    if (installed) {
        commons_log_info("TLS", "Installed OpenSSL 1.0.x locking callbacks (%d locks)", tls_lock_count);
    }
    CURLcode res = curl_global_init(CURL_GLOBAL_DEFAULT);
    if (res != CURLE_OK) {
        commons_log_warn("TLS", "curl_global_init failed: %s", curl_easy_strerror(res));
    }
    return installed;
}
