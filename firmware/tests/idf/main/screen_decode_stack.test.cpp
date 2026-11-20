#include <smoothie_control/core.hpp>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <unity.h>
#include <cstdio>

namespace {
using namespace smoothie_control;
struct DecodeTrial {
    JsonValue screen;
    SemaphoreHandle_t finished;
    bool decoded = false;
    UBaseType_t remaining = 0;
};

void decode_trial(void* argument) {
    auto& trial = *static_cast<DecodeTrial*>(argument);
    {
        const auto result = decode_screen_value(trial.screen, Limits{});
        trial.decoded = result.ok;
    }
    trial.remaining = uxTaskGetStackHighWaterMark(nullptr);
    xSemaphoreGive(trial.finished);
    vTaskDelete(nullptr);
}
void check_stack_budget(int depth) {
    // Use a large measuring stack so exceeding the production budget reports
    // a test failure instead of crashing the emulator.
    constexpr UBaseType_t stack_bytes = 96 * 1024;
    JsonValue node(JsonValue::Object{{"id", "leaf"}, {"kind", "text"}, {"text", "Ready"}});
    for (int i = depth - 1; i >= 0; --i) {
        JsonValue::Array children;
        children.push_back(std::move(node));
        node = JsonValue(JsonValue::Object{{"id", "node" + std::to_string(i)},
            {"kind", "container"}, {"children", JsonValue(std::move(children))}});
    }
    DecodeTrial trial{JsonValue(JsonValue::Object{{"schema_version", "0.1"},
        {"id", "nested"}, {"root", std::move(node)}}), xSemaphoreCreateBinary()};
    TEST_ASSERT_NOT_NULL(trial.finished);
    TEST_ASSERT_EQUAL(pdPASS, xTaskCreate(decode_trial, "decode-stack", stack_bytes, &trial, 4, nullptr));
    // The enclosing QEMU run has a deadline. Do not abandon a task whose
    // argument points into this test's stack on a local timeout.
    TEST_ASSERT_EQUAL(pdTRUE, xSemaphoreTake(trial.finished, portMAX_DELAY));
    vSemaphoreDelete(trial.finished);
    TEST_ASSERT_TRUE(trial.decoded);
    std::printf("SC_SCREEN_STACK depth=%d used=%u\n", depth, unsigned(stack_bytes - trial.remaining));
    TEST_ASSERT_GREATER_THAN_UINT32(stack_bytes - 30 * 1024, trial.remaining);
}
}

TEST_CASE("nested screen validation stays within the storage worker stack budget", "[platform][content]") {
    check_stack_budget(8);
}
TEST_CASE("deeper screen validation stays within the storage worker stack budget", "[platform][content]") {
    check_stack_budget(12);
}
TEST_CASE("maximum depth screen validation stays within the storage worker stack budget", "[platform][content]") {
    // Each child adds a children array and a node mapping to the JSON depth;
    // screen root and leaf fields use the remaining two levels of the limit.
    check_stack_budget(15);
}
