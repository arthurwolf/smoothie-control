// Actual ESP-IDF networking and the production bounded web client, not SDK doubles.
#include "sc_platform/network.hpp"
#include "sc_platform/executor.hpp"
#include "sc_platform/http_get.hpp"
#include "fixture.generated.hpp"
#include <lwip/netdb.h>
#include <sys/time.h>
using namespace smoothie_control::platform;
namespace {
bool passed = true;
void check(const char *name, bool value) {
    printf("SC_NET_CASE %s %s\n", name, value ? "PASS" : "FAIL");
    fflush(stdout);
    passed &= value;
}
bool await_address(Network &network) {
    const auto deadline = now_ms() + 30000;
    while (!network.connected() && now_ms() < deadline)
        vTaskDelay(pdMS_TO_TICKS(50));
    printf("SC_NET_STATE %s\n", network_debug_json(network.status()).c_str());
    return network.connected() && !network.status().ip.empty();
}
void response(const char *name, const std::string &url, int code, const char *body) {
    const auto result = http_get(url, 16384, 10000);
    printf("SC_NET_HTTP %s code=%d bytes=%u error=%s\n", name, result.code,
           unsigned(result.body.size()), result.status.code.c_str());
    check(name, result.status.ok() && result.code == code && result.body.find(body) != std::string::npos);
}
}
extern "C" void app_main() {
    // Host UTC is injected into this test build; production clock policy is not changed.
    timeval clock{SC_NET_EPOCH, 0};
    settimeofday(&clock, nullptr);
    check("shared_loop", esp_event_loop_create_default() == ESP_OK);
    Network network;
    Executor scan_worker;
    check("scan_worker_start", scan_worker.start("scan_test", 8192, 2).ok());
    network.set_scan_submit([&](auto work, auto failed) {
        return scan_worker.submit(std::make_shared<Operation>(OperationId{}, now_ms()+30000), std::move(work), std::move(failed));
    });
    check("idle_start", network.start("", "").ok());
    vTaskDelay(pdMS_TO_TICKS(500));
    check("idle_disconnected", !network.connected() && network.status().ip.empty());
    const auto scan = network.scan();
    const auto scan_deadline = now_ms()+20000;
    while (network.status().scanning && now_ms()<scan_deadline) vTaskDelay(pdMS_TO_TICKS(20));
    check("idle_scan", scan.ok() && !network.status().scanning && !network.status().networks.empty());
    scan_worker.shutdown();
    check("idle_shutdown", network.shutdown().ok());
    check("start", network.start("QEMU-Virtual-AP", "simulated-only").ok());
    check("dhcp", await_address(network));
    if (!network.connected()) {
        puts("SC_NET_FINISHED FAIL");
        return;
    }
    addrinfo *address = nullptr;
    const int lookup = getaddrinfo("example.com", nullptr, nullptr, &address);
    check("dns", lookup == 0 && address);
    if (address) freeaddrinfo(address);
    address = nullptr;
    const int missing = getaddrinfo("smoothie-control-does-not-exist.invalid", nullptr, nullptr, &address);
    check("dns_failure", missing != 0 && !address);
    if (address) freeaddrinfo(address);
    response("http", SC_NET_HTTP "/ok", 200, "smoothie-network-fixture");
    response("http_status", SC_NET_HTTP "/missing", 404, "fixture-missing");
    response("https", SC_NET_HTTPS "/ok", 200, "smoothie-network-fixture");
    check("tls_rejection", !http_get(SC_NET_UNTRUSTED "/ok", 4096, 10000).status.ok());
    check("tls_identity", !http_get(SC_NET_WRONG_IDENTITY "/ok", 4096, 10000).status.ok());
    check("https_oversized", http_get(SC_NET_HTTPS "/oversized", 4096, 10000).status.code == "http_response_too_large");
    check("https_truncated", !http_get(SC_NET_HTTPS "/truncated", 4096, 3000).status.ok());
    check("refused", !http_get(SC_NET_REFUSED "/ok", 4096, 3000).status.ok());
    response("internet_https", "https://example.com/", 200, "Example Domain");
    const auto generation = network.ip_generation();
    check("disconnect", network.reconfigure("", "").ok() && !network.connected() && network.status().ip.empty());
    check("disconnected_request", !http_get(SC_NET_HTTP "/ok", 4096, 3000).status.ok());
    check("reconnect", network.reconfigure("QEMU-Virtual-AP", "").ok() && await_address(network));
    check("new_address_event", network.ip_generation() > generation);
    response("recovered_http", SC_NET_HTTP "/ok", 200, "smoothie-network-fixture");
    check("shutdown", network.shutdown().ok() && !network.connected());
    check("shutdown_idempotent", network.shutdown().ok());
    check("restart", network.start("QEMU-Open", "").ok() && await_address(network));
    response("restart_https", SC_NET_HTTPS "/ok", 200, "smoothie-network-fixture");
    check("final_shutdown", network.shutdown().ok());
    check("shared_loop_preserved", esp_event_loop_create_default() == ESP_ERR_INVALID_STATE);
    esp_event_loop_delete_default();
    check("owned_loop_start", network.start("QEMU-Open", "").ok() && await_address(network));
    check("owned_loop_shutdown", network.shutdown().ok());
    check("owned_loop_deleted", esp_event_loop_create_default() == ESP_OK);
    esp_event_loop_delete_default();
    puts(passed ? "SC_NET_FINISHED PASS" : "SC_NET_FINISHED FAIL");
    fflush(stdout);
}
