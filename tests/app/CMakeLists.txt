add_subdirectory(e2e)

add_unit_test(test_settings test_settings.c)
add_unit_test(test_link_hint test_link_hint.c)
add_unit_test(test_net_watch test_net_watch.c)
add_unit_test(test_adaptive_bitrate test_adaptive_bitrate.c)
add_unit_test(test_host_failure test_host_failure.c)
add_unit_test(test_game_settings test_game_settings.c)
add_unit_test(test_tls_threads test_tls_threads.c)
add_unit_test(test_stats_line test_stats_line.c)
add_unit_test(test_stats_log test_stats_log.c)

add_subdirectory(backend)
add_subdirectory(ui)