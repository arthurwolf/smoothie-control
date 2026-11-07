// The Application's share of the idle-time content work.
//
// The decisions live in sc_platform headers that the host test suite runs:
//   background_content_work.hpp  one background read at a time, cancellation
//   content_prefetcher.hpp       which screens to read and decode ahead
//   deferred_package_validation.hpp  background validation of a recovered package
//   theme_read_ledger.hpp        which loaded documents may be themes
//   screen_change_trace.hpp      timeline of one screen change
// This file only connects them to the Application's storage, runtime and
// diagnostics. Everything here runs on the scheduler task.
#include "sc_platform/bulk_memory.hpp"
#include "composition.hpp"
#include "sc_platform/builtin_demo.hpp"
#include "sdkconfig.h"
#include "sc_platform/content_decode_budget.hpp"
#include "sc_platform/debug.hpp"
#include "sc_platform/validation_worker_budget.hpp"
#include <esp_heap_caps.h>
#include <esp_log.h>
#include <optional>
#include <utility>

namespace smoothie_control::platform {
namespace {

constexpr const char *log_tag = "sc_background";

ContentPrefetchConfig prefetch_config() {
    ContentPrefetchConfig config;
    config.cache_bytes = CONFIG_SC_PREFETCH_CACHE_BYTES;
    config.depth = CONFIG_SC_PREFETCH_DEPTH;
    config.quiet_period_ms = CONFIG_SC_PREFETCH_QUIET_MS;
#ifdef CONFIG_SC_PREFETCH_DECODE_AHEAD // A bool Kconfig symbol is undefined (not 0) when disabled.
    config.decode_ahead = true;
#else
    config.decode_ahead = false;
#endif
    config.decode_ahead_max_bytes = CONFIG_SC_PREFETCH_DECODE_MAX_BYTES;
    return config;
}

DeferredValidationConfig validation_config() {
    DeferredValidationConfig config;
    config.quiet_period_ms = CONFIG_SC_VALIDATION_QUIET_MS;
    return config;
}

/** Identity of the visible screen instance; empty while nothing is shown. */
std::string visible_screen_identity(const RuntimeSnapshot &snapshot) {
    if (!snapshot.screen_instance_id)
        return {};
    return snapshot.screen_id.value_or("") + "#" + std::to_string(*snapshot.screen_instance_id);
}

/** The screen instance that the first Render effect shows; empty when the dispatch rendered nothing. */
std::optional<uint32_t> rendered_instance(const std::vector<CoreEffect> &effects) {
    for (const auto &effect : effects)
        if (const auto *render = std::get_if<Render>(&effect))
            return render->frame.screen_instance_id;
    return std::nullopt;
}

JsonValue count(uint64_t value) { return JsonValue{double(value)}; }

} // namespace

// ---- Setup and the idle hook ----

Status Application::start_background_content(const PackageConfig &package_config) {
    // The validator owns a second coordinator so that a background validation never shares state with an import.
    auto coordinator = create_package_coordinator(package_config);
    if (!coordinator.ok)
        return {coordinator.error.code, coordinator.error.message};
    BackgroundContentEnvironment environment;
    environment.now_ms = [] { return now_ms(); };
    environment.can_decode_document = [](size_t bytes) {
        constexpr auto caps=smoothie_control::platform::kBulkCaps;
        return speculative_decode_fits(bytes,heap_caps_get_free_size(caps),heap_caps_get_largest_free_block(caps));
    };
    environment.screens = [this]() -> ScreenPreparation * { return runtime_.get(); };
    // The layout of a decoded neighbour is prepared in the same idle turn, so opening it skips the layout pass.
    environment.on_screen_prepared = [this](const ContentPath &screen) {
        if (runtime_)
            (void)runtime_->prepare_scene(screen);
    };
    environment.manifest = [this](const std::string &revision) -> const PackageManifest * {
        const auto found = manifests_.find(revision);
        return found == manifests_.end() ? nullptr : &found->second;
    };
    environment.submit_storage = [this](std::shared_ptr<Operation> operation, std::function<void()> call) {
        return storage_work(std::move(operation), std::move(call));
    };
#if CONFIG_SC_BOARD_WS_349_BAR
    // The built-in demo has been measured on this stack. Other packages can be
    // deeper and stay on the larger scheduler stack until independently qualified.
    environment.validation_worker_eligible = [this](const std::string &revision) {
        return revision == builtin_revision() && validation_worker_guard_.allowed();
    };
    environment.submit_validation = [this](std::shared_ptr<Operation> operation, std::function<void()> call) {
        return storage_work(std::move(operation), [this, call = std::move(call)] {
            call();
            const auto free_stack = static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr));
            debug_record("validation_stack_free", free_stack, kValidationWorkerStackBytes);
            if (!validation_worker_guard_.observe(free_stack))
                ESP_LOGE("sc_background", "Validation worker stack headroom %u bytes is below %u; worker validation withdrawn",
                         free_stack, unsigned(kValidationWorkerMinHeadroomBytes));
            static unsigned last_reported = 0;
            if (last_reported == 0 || free_stack + 4096 < last_reported) {
                last_reported = free_stack;
                ESP_LOGI("sc_background", "Validation worker stack minimum %u bytes", free_stack);
            }
        });
    };
#endif
    environment.read_member = [this](const std::string &revision, const ContentPath &path, size_t max_bytes,
                                     bool include_document, FileInfo &info, const Operation *operation) {
        return store_.inspect(revision, path, max_bytes, include_document, info, operation);
    };
    background_ = std::make_unique<BackgroundContentWork>(std::move(environment), prefetch_config(), validation_config(),
                                                          std::move(coordinator.value));
    return {};
}

void Application::note_input_activity(bool admitted) {
    input_admitted_this_turn_ = input_admitted_this_turn_ || admitted;
}

void Application::run_background_work() {
    screen_trace_.lcd_sample(renderer_.busy(), esp_timer_get_time());
    if (!background_ || stopping_)
        return;
    BackgroundView view;
    view.now_ms = now_ms();
    view.input_active = input_admitted_this_turn_;
    input_admitted_this_turn_ = false;
    view.scheduler_idle =
        events_.empty() && effects_.empty() && !frozen_remaining_ && incoming_.size() == 0 && !renderer_.busy();
    view.storage_idle = pending_storage_.empty() && storage_worker_.available();
    view.revision = last_snapshot_.package_revision.value_or("");
    view.screen = visible_screen_identity(last_snapshot_);
    view.scene_epoch = measure_generation_;
    background_->tick(view);
    while (const auto conclusion = background_->take_validation_conclusion())
        finish_deferred_validation(*conclusion);
}

// ---- Content reads of the navigation path ----

bool Application::reject_failed_revision_read(const ReadContent &read) {
    if (!background_)
        return false;
    const auto failure = background_->validation_failure(read.package_revision);
    if (!failure)
        return false;
    event(CoreEvent{now_ms(), ContentFailed{read.key, *failure}});
    return true;
}

bool Application::serve_prefetched_read(const ReadContent &read, const FileRecord &record) {
    if (!background_)
        return false;
    const auto cached = background_->take_prefetched(read.package_revision, record, read.max_bytes);
    if (!cached)
        return false;
    event(CoreEvent{now_ms(), ContentLoaded{read.key, read.path, Bytes(*cached)}});
    return true;
}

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

// ---- Deferred validation of a recovered package ----

bool Application::defer_recovered_validation(RequestKey request, const Selection &record,
                                             const Bytes &manifest_bytes) {
#if CONFIG_SC_DEFERRED_PACKAGE_VALIDATION
    // Only boot recovery defers: an interface chosen by the user is validated before it is shown.
    if (!background_ || interface_selections_.count(request))
        return false;
    const auto started = background_->defer_validation(request, record.revision, manifest_bytes);
    if (!started.ok) {
        // The caller validates immediately and reports the same error through the usual path.
        ESP_LOGW(log_tag, "Package validation cannot be deferred: %s", started.error.code.c_str());
        return false;
    }
    if (record.revision == builtin_revision())
        deferred_builtin_digest_ = record.manifest_digest;
    ESP_LOGI(log_tag, "Package %s is shown before its member validation; it runs while the device is idle",
             record.revision.c_str());
    return true;
#else
    (void)request, (void)record, (void)manifest_bytes;
    return false;
#endif
}

ActivationPlan Application::recovered_plan(const Selection &record) const {
    const auto &manifest = manifests_.at(record.revision);
    ActivationPlan plan;
    plan.revision = record.revision;
    plan.manifest_digest = record.manifest_digest;
    plan.package_id = manifest.package_id;
    plan.package_version = manifest.package_version;
    plan.files = manifest.files;
    return plan;
}

bool Application::validation_pending(const std::string &revision) const {
    return background_ && background_->validation_state(revision) == RevisionValidation::validating;
}

void Application::finish_deferred_validation(const ValidationConclusion &conclusion) {
    if (conclusion.error) {
        // Every later content read of the revision now fails with this error (see reject_failed_revision_read).
        ESP_LOGE(log_tag, "Package %s failed background validation: %s", conclusion.revision.c_str(),
                 conclusion.error->code.c_str());
#if CONFIG_SC_BOARD_EMULATED
        // Virtual-board diagnostics never enter a physical serial console.
        ESP_LOGE(log_tag, "Validation detail: %s at %s", conclusion.error->message.c_str(),
                 conclusion.error->path.value_or("").c_str());
#endif
        diagnostic(*conclusion.error, "deferred_validation");
        return;
    }
    ESP_LOGI(log_tag, "Package %s passed background validation", conclusion.revision.c_str());
    if (conclusion.revision != builtin_revision() || deferred_builtin_digest_.empty())
        return;
    // The receipt that lets the next boot skip validation is written only now that validation really finished.
    const Selection selection{0, conclusion.revision, std::exchange(deferred_builtin_digest_, {})};
    auto operation = std::make_shared<Operation>(OperationId{BackgroundContentWork::background_session, 0},
                                                 now_ms() + BackgroundContentWork::read_deadline_ms);
    storage_work(operation, [this, selection] { remember_demo_validation(selection); });
}

// ---- Diagnostics ----

JsonValue Application::background_snapshot() const {
    JsonValue::Object snapshot{{"enabled", background_ != nullptr}};
    if (!background_)
        return JsonValue{std::move(snapshot)};
    const auto prefetch = background_->prefetch_stats();
    snapshot.emplace("prefetch_reads_started", count(prefetch.reads_started));
    snapshot.emplace("prefetch_reads_cached", count(prefetch.reads_cached));
    snapshot.emplace("prefetch_reads_failed", count(prefetch.reads_failed));
    snapshot.emplace("prefetch_reads_cancelled", count(prefetch.reads_cancelled));
    snapshot.emplace("prefetch_hits", count(prefetch.hits));
    snapshot.emplace("prefetch_misses", count(prefetch.misses));
    snapshot.emplace("prefetch_decodes", count(prefetch.decodes));
    snapshot.emplace("prefetch_decode_failures", count(prefetch.decode_failures));
    snapshot.emplace("prefetch_scene_refreshes", count(prefetch.scene_refreshes));
    snapshot.emplace("prefetch_cache_bytes", count(prefetch.cache_bytes));
    snapshot.emplace("prefetch_cache_entries", count(prefetch.cache_entries));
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
