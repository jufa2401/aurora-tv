#pragma once

#include <stdbool.h>

/**
 * Make the TLS stack under libcurl safe for Aurora's worker threads.
 *
 * webOS 5 (LG CX and other 2020 sets) ships libcurl 7.x linked against OpenSSL 1.0.2.
 * OpenSSL 1.0.x is only thread-safe once the application installs locking callbacks.
 * Without them, host queries, the cover loader and the gamecontrollerdb updater, which
 * all run curl on their own threads, race in OpenSSL's global error-state hash table:
 * curl_easy_cleanup() -> ERR_remove_thread_state() -> lh_delete() segfaults shortly
 * after launch. OpenSSL 1.1+ locks internally and has none of these symbols, so this
 * is a no-op there.
 *
 * Call once from main() before any thread can touch curl. It also runs
 * curl_global_init(), which itself is not thread-safe.
 *
 * @return true if OpenSSL 1.0.x locking callbacks were installed by this call.
 */
bool tls_threads_init(void);

typedef void *(*tls_threads_resolver_fn)(const char *symbol);

/**
 * Same as tls_threads_init(), with the OpenSSL symbols looked up through @p resolve
 * (dlsym in production, a fake in tests). Does not call curl_global_init().
 */
bool tls_threads_install(tls_threads_resolver_fn resolve);

/** Locks created by the last successful install (0 when none). For tests. */
int tls_threads_lock_count(void);
