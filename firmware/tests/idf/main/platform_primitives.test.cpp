// Actual ESP-IDF/FreeRTOS/heap execution in QEMU; no peripheral initialization.
#include "sc_platform/base.hpp"
#include "sc_platform/executor.hpp"
#include "sc_platform/endpoint.hpp"
#include <cstdio>
#include <cstring>
#include <esp_memory_utils.h>
#include <limits>
#include <unity.h>
using namespace smoothie_control::platform;

TEST_CASE("terminal queue reservation survives normal saturation", "[platform]") {
    BoundedQueue<int> queue(4, 1, 4);
    TEST_ASSERT_TRUE(queue.ready());
    TEST_ASSERT_TRUE(queue.push(1));
    TEST_ASSERT_TRUE(queue.push(2));
    TEST_ASSERT_TRUE(queue.push(3));
    TEST_ASSERT_FALSE(queue.push(4));
    TEST_ASSERT_TRUE(queue.push(4, true));
    TEST_ASSERT_FALSE(queue.push(5, true));
    for (int expected = 1; expected <= 4; ++expected) {
        auto value = queue.pop();
        TEST_ASSERT_TRUE(value.has_value());
        TEST_ASSERT_EQUAL_INT(expected, *value);
    }
    TEST_ASSERT_FALSE(queue.pop().has_value());
    queue.close();
    TEST_ASSERT_FALSE(queue.push(1));
}
TEST_CASE("accepted commit cannot become a cancelled transaction", "[platform]") {
    Operation publication({2, 4}, now_ms() + 10000);
    TEST_ASSERT_TRUE(publication.begin_commit());
    TEST_ASSERT_FALSE(publication.cancel());
    TEST_ASSERT_TRUE(publication.committing());
    TEST_ASSERT_TRUE(publication.finish_once());
    TEST_ASSERT_FALSE(publication.finish_once());
    Operation cancelled({2, 5}, now_ms() + 10000);
    TEST_ASSERT_TRUE(cancelled.cancel());
    TEST_ASSERT_FALSE(cancelled.begin_commit());
    Operation expired({2, 6}, now_ms());
    TEST_ASSERT_FALSE(expired.begin_commit());
    TEST_ASSERT_TRUE(expired.cancelled());
}
TEST_CASE("real capability allocator owns and releases DMA queue storage", "[platform]") {
    auto buffer = allocate_dma(1024);
    TEST_ASSERT_NOT_NULL(buffer.get());
    TEST_ASSERT_TRUE(esp_ptr_internal(buffer.get()));
    TEST_ASSERT_TRUE(esp_ptr_dma_capable(buffer.get()));
    buffer.reset();
    {
        BoundedQueue<std::unique_ptr<int>> queue(4, 1);
        TEST_ASSERT_TRUE(queue.ready());
        TEST_ASSERT_TRUE(queue.push(std::make_unique<int>(42)));
        auto value = queue.pop();
        TEST_ASSERT_TRUE(value.has_value());
        TEST_ASSERT_EQUAL_INT(42, **value);
    }
}
TEST_CASE("optional cache allocation failure preserves the global boundary", "[platform][cache]") {
    const bool initialized = AllocationBoundary::initialize();
    bool entered = false, allocation_failed = false, observed = false, nested_denied = false, reusable = false;
#if CONFIG_IDF_TARGET_ESP32S3
    struct CompetingScope {
        OptionalAllocationScope* owner;
        TaskHandle_t parent;
        bool rejected=false,hidden=false;
    };
    bool competing_passed=false;
#endif
    if (initialized) {
        {
            OptionalAllocationScope scope;
            entered = bool(scope);
            if (scope) {
                OptionalAllocationScope nested;
                nested_denied = !bool(nested);
                void *allocation = heap_caps_malloc(64U * 1024U * 1024U, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
                allocation_failed = allocation == nullptr;
                heap_caps_free(allocation);
                observed = scope.failed();
#if CONFIG_IDF_TARGET_ESP32S3
                CompetingScope check{&scope,xTaskGetCurrentTaskHandle()};
                (void)ulTaskNotifyTake(pdTRUE,0);
                const auto started=xTaskCreate([](void* context){
                    auto& state=*static_cast<CompetingScope*>(context);
                    {OptionalAllocationScope competing;state.rejected=!bool(competing);state.hidden=!state.owner->failed();}
                    xTaskNotifyGive(state.parent);
                    vTaskDelete(nullptr);
                },"optional-check",4096,&check,5,nullptr);
                if(started==pdPASS){
                    // The worker alone owns deletion. Its final context access
                    // precedes notification; keep the stack context alive until then.
                    const bool completed=ulTaskNotifyTake(pdTRUE,portMAX_DELAY)!=0;
                    competing_passed=completed&&check.rejected&&check.hidden&&scope.failed();
                }
#endif
            }
        }
        { OptionalAllocationScope second; reusable = bool(second) && !second.failed(); }
    }
    const bool global_failure = AllocationBoundary::is_failed();
    AllocationBoundary::release();
    TEST_ASSERT_TRUE(initialized);
#if !CONFIG_IDF_TARGET_ESP32S3
    if constexpr (!std::atomic<void*>::is_always_lock_free || !std::atomic<bool>::is_always_lock_free) {
        TEST_ASSERT_FALSE(entered);
        TEST_ASSERT_FALSE(reusable);
        TEST_ASSERT_FALSE(global_failure);
        return;
    }
#endif
    TEST_ASSERT_TRUE(entered);
    TEST_ASSERT_TRUE(nested_denied);
    TEST_ASSERT_TRUE(allocation_failed);
    TEST_ASSERT_TRUE(observed);
#if CONFIG_IDF_TARGET_ESP32S3
    TEST_ASSERT_TRUE(competing_passed);
#endif
    TEST_ASSERT_TRUE(reusable);
    TEST_ASSERT_FALSE(global_failure);
}
TEST_CASE("diagnostics bound recent records and redact credential identities", "[platform]") {
    Diagnostics diagnostics;
    for (unsigned i = 0; i < 70; ++i)
        diagnostics.record("operation", {std::to_string(i), "safe"});
    auto entries = diagnostics.snapshot();
    TEST_ASSERT_EQUAL_UINT(64, entries.size());
    TEST_ASSERT_EQUAL_STRING("6", entries.front().code.c_str());
    diagnostics.record("network", {"io_error", "https://user:password@example.test/private"});
    auto detail = diagnostics.snapshot().back().detail;
    TEST_ASSERT_NULL(std::strstr(detail.c_str(), "password"));
}
TEST_CASE("real FreeRTOS executor drains accepted work before shutdown", "[platform]") {
    Executor executor;
    TEST_ASSERT_TRUE(executor.start("qualification", 6144, 4).ok());
    auto entered = xSemaphoreCreateBinary();
    auto released = xSemaphoreCreateBinary();
    TEST_ASSERT_NOT_NULL(entered);
    TEST_ASSERT_NOT_NULL(released);
    std::atomic<unsigned> calls{0};
    auto first = std::make_shared<Operation>(OperationId{7, 1}, now_ms() + 10000);
    TEST_ASSERT_TRUE(executor.submit(first, [&] {
        xSemaphoreGive(entered);
        xSemaphoreTake(released, portMAX_DELAY);
        ++calls;
    }));
    TEST_ASSERT_EQUAL(pdTRUE, xSemaphoreTake(entered, pdMS_TO_TICKS(3000)));
    auto second = std::make_shared<Operation>(OperationId{7, 2}, now_ms() + 10000);
    TEST_ASSERT_TRUE(executor.submit(second, [&] { ++calls; }));
    executor.request_stop();
    TEST_ASSERT_TRUE(first->cancelled());
    TEST_ASSERT_TRUE(second->cancelled());
    TEST_ASSERT_FALSE(executor.submit(second, [] {}));
    xSemaphoreGive(released);
    executor.shutdown();
    TEST_ASSERT_EQUAL_UINT(2, calls.load());
    TEST_ASSERT_TRUE(executor.finished());
    TEST_ASSERT_EQUAL_STRING("executor_stopped", executor.start("retired").code.c_str());
    vSemaphoreDelete(entered);
    vSemaphoreDelete(released);
}
TEST_CASE("SDK endpoint validation follows compiled network capabilities", "[platform]") {
    TEST_ASSERT_TRUE(validate_endpoint("http://smoothie.local:80/command").ok());
    TEST_ASSERT_TRUE(validate_endpoint("wss://host/socket",true).ok());
    for(const auto* url:{"http://:80/", "http://host:65536/", "http://host:0/", "http://host/%zz", "http://[abcd]/"})
        TEST_ASSERT_FALSE(validate_endpoint(url).ok());
#if CONFIG_LWIP_IPV6
    TEST_ASSERT_TRUE(validate_endpoint("http://[2001:db8::1]/").ok());
#else
    TEST_ASSERT_FALSE(validate_endpoint("http://[2001:db8::1]/").ok());
#endif
}
extern "C" void app_main() {
    UNITY_BEGIN();
    unity_run_all_tests();
    UNITY_END();
    // The runner waits for this terminal marker before stopping its own QEMU.
    std::puts("SC_PLATFORM_UNITY_FINISHED");
    std::fflush(stdout);
}
