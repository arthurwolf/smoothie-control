#include "sc_platform/wifi_startup_retry.hpp"
#include <cstdlib>
#include <iostream>
using smoothie_control::platform::WifiStartupRetry;
#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL " << __func__ << ":" << __LINE__ << " " #x "\n"; std::exit(1); } } while (false)
static void retry_keeps_scan_until_current_start_succeeds() {
    WifiStartupRetry retry;
    retry.changed(1000, true);
    CHECK(retry.due(1000));
    auto attempt = retry.submitted();
    retry.completed(attempt, WifiStartupRetry::Result::transient_failure, 1000);
    CHECK(!retry.due(1999));
    CHECK(retry.due(2000));
    CHECK(!retry.take_scan());
    attempt = retry.submitted();
    retry.completed(attempt, WifiStartupRetry::Result::success, 2000);
    CHECK(retry.take_scan());
    CHECK(!retry.take_scan());
}
static void stale_completion_cannot_retry_or_consume_new_scan() {
    WifiStartupRetry retry;
    retry.changed(1000, true);
    const auto old = retry.submitted();
    retry.changed(1500, false);
    retry.completed(old, WifiStartupRetry::Result::success, 1200);
    CHECK(!retry.take_scan());
    CHECK(!retry.due(1499));
    CHECK(retry.due(1500));
}
static void invalid_configuration_waits_for_change() {
    WifiStartupRetry retry;
    retry.changed(1, true);
    const auto attempt = retry.submitted();
    retry.completed(attempt, WifiStartupRetry::Result::invalid_configuration, 1);
    CHECK(!retry.due(100000));
    CHECK(!retry.take_scan());
    retry.changed(100001, false);
    CHECK(retry.due(100001));
}
static void stale_failure_cannot_restart_after_disconnect() {
    WifiStartupRetry retry;
    retry.changed(1, true);
    const auto old = retry.submitted();
    retry.changed(2, false);
    retry.completed(old, WifiStartupRetry::Result::transient_failure, 2);
    CHECK(retry.due(2));
    const auto disconnect = retry.submitted();
    retry.completed(disconnect, WifiStartupRetry::Result::success, 2);
    CHECK(!retry.take_scan());
    CHECK(!retry.due(100000));
}
static void failed_disable_is_retried_until_stop_succeeds() {
    WifiStartupRetry retry;
    retry.changed(1, false);
    const auto rejected = retry.submitted();
    retry.completed(rejected, WifiStartupRetry::Result::transient_failure, 1);
    CHECK(!retry.due(1000));
    CHECK(retry.due(1001));
    const auto failed_stop = retry.submitted();
    retry.completed(failed_stop, WifiStartupRetry::Result::transient_failure, 1001);
    CHECK(retry.due(3001));
    const auto stopped = retry.submitted();
    retry.completed(stopped, WifiStartupRetry::Result::success, 3001);
    CHECK(!retry.due(100000));
    CHECK(!retry.take_scan());
}
static void duplicate_completion_cannot_release_a_newer_worker() {
    WifiStartupRetry retry;
    retry.changed(1, true);
    const auto old = retry.submitted();
    retry.completed(old, WifiStartupRetry::Result::transient_failure, 1);
    retry.changed(2, true);
    const auto current = retry.submitted();
    CHECK(!retry.current(old));
    CHECK(retry.current(current));
    retry.completed(old, WifiStartupRetry::Result::success, 2);
    retry.changed(3, false);
    CHECK(!retry.due(3));
}
static void rejected_worker_keeps_scan_and_backoff_is_bounded() {
    WifiStartupRetry retry;
    retry.changed(1, true);
    uint64_t now = 1;
    for (const uint64_t delay : {1000ULL, 2000ULL, 4000ULL, 8000ULL, 16000ULL, 30000ULL, 30000ULL}) {
        CHECK(retry.due(now));
        const auto attempt = retry.submitted();
        retry.completed(attempt, WifiStartupRetry::Result::transient_failure, now);
        CHECK(retry.pending_scan());
        CHECK(!retry.due(now + delay - 1));
        now += delay;
        CHECK(retry.due(now));
    }
    const auto attempt = retry.submitted();
    retry.completed(attempt, WifiStartupRetry::Result::success, now);
    CHECK(retry.take_scan());
}
static void internally_scheduled_connection_retry_does_not_restart_radio() {
    WifiStartupRetry retry;
    retry.changed(1, true);
    const auto attempt = retry.submitted();
    retry.completed(attempt, WifiStartupRetry::classify(false, "network_connect_retrying", true, false), 1);
    CHECK(!retry.scheduled());
    CHECK(retry.take_scan());
    CHECK(WifiStartupRetry::classify(false, "platform_io_error", true, false) == WifiStartupRetry::Result::transient_failure);
    CHECK(WifiStartupRetry::classify(false, "network_config_invalid", true, false) == WifiStartupRetry::Result::invalid_configuration);
    CHECK(WifiStartupRetry::classify(false, "network_connect_retrying", false, false) == WifiStartupRetry::Result::transient_failure);
    CHECK(WifiStartupRetry::classify(false, "network_connect_retrying", true, true) == WifiStartupRetry::Result::transient_failure);
    CHECK(WifiStartupRetry::classify(true, "", true, false) == WifiStartupRetry::Result::success);
}
int main() {
    internally_scheduled_connection_retry_does_not_restart_radio();
    retry_keeps_scan_until_current_start_succeeds();
    stale_completion_cannot_retry_or_consume_new_scan();
    invalid_configuration_waits_for_change();
    stale_failure_cannot_restart_after_disconnect();
    failed_disable_is_retried_until_stop_succeeds();
    duplicate_completion_cannot_release_a_newer_worker();
    rejected_worker_keeps_scan_and_backoff_is_bounded();
    std::cout << "{\"type\":\"result\",\"suite\":\"wifi_startup_retry\",\"status\":\"passed\"}\n";
}
