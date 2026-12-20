// The Application's content-read bookkeeping.
//
// The decisions live in sc_platform headers that the host test suite runs:
//   theme_read_ledger.hpp        which loaded documents may be themes
//   screen_change_trace.hpp      timeline of one screen change
// This file only connects them to the Application's runtime and diagnostics.
// Everything here runs on the scheduler task. Background prefetch and deferred
// package validation were removed with the revision store (plan Task 1.11);
// compiled packs replace them in Phase 4.
#include "composition.hpp"
#include <esp_timer.h>
#include <optional>
#include <utility>

namespace smoothie_control::platform {
namespace {

/** The screen instance that the first Render effect shows; empty when the dispatch rendered nothing. */
std::optional<uint32_t> rendered_instance(const std::vector<CoreEffect> &effects) {
    for (const auto &effect : effects)
        if (const auto *render = std::get_if<Render>(&effect))
            return render->frame().screen_instance_id;
    return std::nullopt;
}

JsonValue count(uint64_t value) { return JsonValue{double(value)}; }

} // namespace

// ---- The idle hook ----

void Application::run_background_work() {
    screen_trace_.lcd_sample(renderer_.busy(), esp_timer_get_time());
    screen_packs_turn(now_ms());  // live reload and background checker slices (screen_packs.cpp)
}

// ---- Content reads of the navigation path ----

void Application::attribute_reads_to_input(const std::vector<CoreEffect> &effects, uint64_t input_request_id) {
    for (const auto &effect : effects)
        if (const auto *read = std::get_if<ReadContent>(&effect))
            screen_trace_.attribute_to_input(read->key, input_request_id);
}

void Application::note_read_requested(const ReadContent &read) {
    screen_trace_.requested(read.key, esp_timer_get_time());
}

void Application::note_content_dispatched(const CoreEvent &event, const Result<std::vector<CoreEffect>> &result,
                                          uint64_t started_us) {
    if (const auto *failed = std::get_if<ContentFailed>(&event.data)) {
        theme_reads_.consume(failed->key);
        screen_trace_.failed(failed->key);
        return;
    }
    // A screen or theme reply: YAML bytes (ContentLoaded) or a decoded pack (ScreenReady, ThemeReady).
    std::optional<RequestKey> key;
    if (const auto *loaded = std::get_if<ContentLoaded>(&event.data))
        key = loaded->key;
    else if (const auto *screen = std::get_if<ScreenReady>(&event.data))
        key = screen->key;
    else if (const auto *theme = std::get_if<ThemeReady>(&event.data))
        key = theme->key;
    if (!key)
        return;
    if (!result.ok) {
        screen_trace_.failed(*key);
        return;
    }
    // A load that asks for more documents is asking for themes of the screen it just decoded.
    theme_reads_.expect_all_reads(result.value);
    screen_trace_.activated(*key, read_durations_.take(*key), esp_timer_get_time() - started_us,
                            rendered_instance(result.value));
}

// ---- Diagnostics ----

JsonValue Application::background_snapshot() const {
    // Background prefetch no longer exists; "enabled" stays false for existing diagnostic readers.
    JsonValue::Object snapshot{{"enabled", false}};
    if (runtime_) {
        const auto definitions = runtime_->definition_cache_stats();
        snapshot.emplace("definition_cache_hits", count(definitions.hits));
        snapshot.emplace("definition_cache_misses", count(definitions.misses));
        snapshot.emplace("definition_cache_entries", count(definitions.entries));
        snapshot.emplace("definition_cache_source_bytes", count(definitions.source_bytes));
    }
    return JsonValue{std::move(snapshot)};
}

} // namespace smoothie_control::platform
