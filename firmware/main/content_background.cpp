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
            return render->frame.screen_instance_id;
    return std::nullopt;
}

JsonValue count(uint64_t value) { return JsonValue{double(value)}; }

} // namespace

// ---- The idle hook ----

void Application::run_background_work() { screen_trace_.lcd_sample(renderer_.busy(), esp_timer_get_time()); }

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
    const auto *loaded = std::get_if<ContentLoaded>(&event.data);
    if (!loaded)
        return;
    if (!result.ok) {
        screen_trace_.failed(loaded->key);
        return;
    }
    // A load that asks for more documents is asking for themes of the screen it just decoded.
    theme_reads_.expect_all_reads(result.value);
    screen_trace_.activated(loaded->key, read_durations_.take(loaded->key), esp_timer_get_time() - started_us,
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
        snapshot.emplace("definition_cache_compiled_hits", count(definitions.compiled_hits));
        snapshot.emplace("definition_cache_compiled_entries", count(definitions.compiled_entries));
        snapshot.emplace("definition_cache_compiled_bytes", count(definitions.compiled_bytes));
    }
    return JsonValue{std::move(snapshot)};
}

} // namespace smoothie_control::platform
