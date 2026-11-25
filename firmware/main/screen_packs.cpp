// Compiled screen packs on the device (plan docs/plan/2026-11-20-compiled-screens-plain-folders.md Task 4.6).
//
// The decisions live in sc_platform classes that the host suites run (screen_source, pack_loader, compile_service,
// background_checker, checked_set); this file only connects them to the Application:
//   * every ReadContent goes through ScreenSource on the storage worker (packs, the compiling placeholder, the
//     compile-error screen, ThemeReady for the package theme; everything else takes the YAML route unchanged),
//   * one compile worker task (sc_compile) runs the compiler with its stack in PSRAM; all of its file I/O runs
//     synchronously on the storage worker (internal-RAM stack), so the PSRAM stack never sees a flash write,
//   * ContentFiles change events invalidate checked keys, re-arm the background checker, arm live reloads and clear
//     the links read-ahead,
//   * the scheduler turn dispatches due reloads (CoreReloadScreen) and queues one slice at a time on the storage
//     worker while no screen read is waiting there: a links read-ahead (PackReadAhead, the packs of up to two screens
//     the displayed one links to), else a background checker slice.
#include "composition.hpp"
#include <sc_platform/builtin_demo.hpp>
#include <sc_platform/content_layout.hpp>
#include <esp_log.h>
#include <esp_timer.h>

namespace smoothie_control::platform {
namespace {
constexpr uint32_t kPackOperations = 0xC0;
// Worker stack of the compiler: decoding, template expansion and validation recurse deeply (plan Task 4.2).
#if defined(CONFIG_IDF_TARGET_ESP32C6)
constexpr unsigned kCompileStack = 49152;
#else
constexpr unsigned kCompileStack = 98304;
#endif
std::string pack_key_of_builtin(const std::string& path) {
    // Embedded packs are keyed by their path below src/: the demo folder, or the shared library as is.
    return path.compare(0, 7, "shared/") == 0 ? path : std::string("demo/") + path;
}
std::optional<ContentPath> source_of(const std::string& interface_id, const std::string& path) {
    if (interface_id == kBuiltinInterfaceId) {
        if (!check_content_relative(path).ok()) return std::nullopt;
        return ContentPath{ContentRoot::builtin, std::string(content_layout::kSourcePrefix) + pack_key_of_builtin(path)};
    }
    return interface_content_path(interface_id, path);
}
}  // namespace

void Application::start_screen_packs() {
    if (packs_ || !files_)
        return;
    auto packs = std::make_unique<ScreenPacks>();
    const auto limits = runtime_configuration_.limits;
    const auto target = active_viewport_;
    auto s = compile_worker_.start("sc_compile", kCompileStack, 2, true);
    if (!s.ok()) {
        diagnostic(sc_error(s.code, s.message), "screen_packs");
        return;
    }
    packs->compiler = std::make_unique<CompileService>(
        *files_, packs->checked, packs->backend,
        [this](std::function<void()> work) {
            // CompileService posts one drain at a time, so the executor's 32 slots are never the limit here.
            auto operation = std::make_shared<Operation>(OperationId{kPackOperations, 1}, UINT64_MAX);
            if (!compile_worker_.submit(std::move(operation), std::move(work)))
                ESP_LOGE("sc_packs", "compile worker refused work (stopping)");
        },
        [this](const std::function<Status()> &io) -> Status {
            Status out = Status::failure("storage_unavailable", "The storage worker is unavailable");
            auto operation = std::make_shared<Operation>(OperationId{kPackOperations, 2}, now_ms() + 60000);
            (void)storage_worker_.run_sync(std::move(operation), [&] { out = io(); });
            return out;
        },
        limits);
    packs->loader = std::make_unique<PackLoader>(*files_, packs->checked, *packs->compiler, target, limits,
                                                 generated_registry_sha256_bytes(),
                                                 [](std::string_view below_src) { return builtin_pack_bytes(below_src); });
    BackgroundChecker::Options checker_options;
#ifdef CONFIG_SC_BACKGROUND_DEEP_PERIOD_S
    checker_options.deep_period_ms = uint64_t(CONFIG_SC_BACKGROUND_DEEP_PERIOD_S) * 1000;
#endif
#ifdef CONFIG_SC_BACKGROUND_SLICE_BYTES
    checker_options.slice_bytes = CONFIG_SC_BACKGROUND_SLICE_BYTES;
#endif
    packs->checker = std::make_unique<BackgroundChecker>(*files_, packs->checked, *packs->compiler, target,
                                                         generated_registry_sha256_bytes(), checker_options);
    packs->source = std::make_unique<ScreenSource>(*files_, *packs->loader);
    auto *raw = packs.get();
    packs->loader->set_read_ahead(&packs->read_ahead);
    packs->source->set_delivered_listener([raw](const ContentPath &source, const PackHeader &header) {
        raw->checker->set_focus(source, header);
        if (header.kind == PackKind::screen && source.root != ContentRoot::builtin)
            raw->read_ahead.want(source.root, raw->loader->target(), header.source_path, header.links);
    });
    packs->checker->set_reload_listener([raw](const ContentPath &source) { raw->source->touch(source, now_ms()); });
    // Any thread: the listener only takes the services' own locks.
    packs->listener = files_->subscribe([raw](const ChangeEvent &event) {
        raw->checked.invalidate(event);
        raw->checker->on_change(event);
        raw->source->on_change(event, now_ms());
        raw->read_ahead.on_change(event);
    });
    packs_ = std::move(packs);
    ESP_LOGI("sc_packs", "Screen packs for target %s", packs_->loader->target().c_str());
}

void Application::stop_screen_packs() {
    // Called after every worker has finished: nothing calls into the services any more.
    compile_worker_.request_stop();
    while (!compile_worker_.finished())
        vTaskDelay(1);
    compile_worker_.shutdown();
    if (packs_ && packs_->listener && files_)
        files_->unsubscribe(*packs_->listener);
    packs_.reset();
}

void Application::screen_packs_interface(const std::string &interface_id, const std::optional<std::string> &theme,
                                         const std::string &entry_screen) {
    if (!packs_)
        return;
    std::optional<ContentPath> theme_source;
    if (theme)
        theme_source = source_of(interface_id, *theme);
    packs_->source->set_interface(interface_id, theme_source);
    const auto parsed = parse_interface_id(interface_id);
    if (!parsed || parsed->first == ContentRoot::builtin) {
        packs_->checker->set_interface(ContentRoot::builtin, {}, {}, std::nullopt);
        return;
    }
    const auto below = [](const std::optional<ContentPath> &path) -> std::optional<std::string> {
        return path ? content_layout::source_relative(path->relative) : std::nullopt;
    };
    const auto entry = below(interface_content_path(interface_id, entry_screen));
    packs_->checker->set_interface(parsed->first, parsed->second, entry.value_or(std::string()), below(theme_source));
}

void Application::load_screen_content(const ReadContent &e, const std::shared_ptr<Operation> &operation,
                                      std::function<void()> legacy) {
    const auto source = packs_ ? source_of(e.interface_id, e.path) : std::nullopt;
    if (!source) {
        legacy();
        return;
    }
    ScreenSource::Read read;
    read.key = e.key;
    read.core_path = e.path;
    read.interface_id = e.interface_id;
    read.source = *source;
    read.theme = e.theme;
    read.no_placeholder = e.screen_arguments && !e.screen_arguments->empty();
    const auto started_us = esp_timer_get_time();
    packs_->source->load(
        read,
        // Storage worker (pack, placeholder, error screen) or compile worker (a compile's result).
        [this, operation, key = e.key, started_us](ScreenSource::CoreEventData data) {
            read_durations_.post(key, uint64_t(esp_timer_get_time() - started_us));
            if (operation->cancelled() || operation->expired())
                return;  // the core has timed the read out already
            if (operation->finish_once())
                enqueue(CoreEvent{now_ms(), std::move(data)});
        },
        std::move(legacy));
}

void Application::screen_packs_turn(uint64_t now) {
    if (!packs_ || !runtime_)
        return;
    // Live reload: after the 300 ms debounce, when the changed screen is the one displayed.
    if (events_.empty() && effects_.empty() && packs_->source->any_due(now))
        if (const auto reload = packs_->source->due(runtime_->get_snapshot(), now))
            event(CoreEvent{now, CoreReloadScreen{reload->session_id, reload->screen_instance_id}});
    // One background checker slice at a time, only while no screen read waits for the storage worker.
    if (now < packs_->next_poll_ms.load() || !pending_storage_.empty() || packs_->polling.load() || !storage_worker_.available())
        return;
    auto operation = std::make_shared<Operation>(OperationId{kPackOperations, 3}, now + 60000);
    auto *raw = packs_.get();
    raw->polling.store(true);
    if (!storage_worker_.submit_optional(std::move(operation), [this, raw] {
            // The displayed screen's links first: one pack per slice, like a checker slice.
            if (raw->read_ahead.fill_one(*files_)) {
                raw->next_poll_ms = now_ms() + 20;
                raw->polling.store(false);
                return;
            }
            const auto step = raw->checker->poll(now_ms());
            // Idle: look again in half a second (a deep rotation may fall due); otherwise the next slice.
            raw->next_poll_ms = now_ms() + (step == BackgroundChecker::Step::idle ? 500 : 50);
            raw->polling.store(false);
        })) {
        raw->polling.store(false);
        raw->next_poll_ms = now + 500;
    }
}

Status Application::recheck_all_screens() {
    if (!packs_)
        return Status::failure("unavailable", "Compiled screens are not available");
    packs_->checked.clear(ContentRoot::sd);
    packs_->checked.clear(ContentRoot::flash);
    packs_->checker->request_deep_rotation();
    return {};
}

std::string Application::screen_packs_command(const std::vector<std::string> &args) {
    // args[0] is the console request id.
    if (args.size() < 2)
        return {};
    const auto &op = args[1];
    if (op == "storage" && args.size() == 3 && args[2] == "status") {
        if (!packs_)
            return "ERR unavailable";
        const auto loader = packs_->loader->counters();
        const auto compiler = packs_->compiler->counters();
        const auto checker = packs_->checker->counters();
        const auto source = packs_->source->counters();
        const auto ahead = packs_->read_ahead.counters();
        auto n = [](const char *name, uint64_t value) { return std::string(" ") + name + "=" + std::to_string(value); };
        return "OK target=" + packs_->loader->target() + n("checked_keys", packs_->checked.size()) +
               n("bit_hits", loader.bit_hits) + n("stamp_hits", loader.stamp_hits) + n("hash_restamps", loader.hash_restamps) +
               n("loader_compiles", loader.compiles) + n("not_found", loader.not_found) + n("builtin", loader.builtin) +
               n("restamp_write_failures", loader.restamp_write_failures) + n("pack_read_us", loader.last_read_us) +
               n("pack_decode_us", loader.last_decode_us) + n("read_ahead_reads", ahead.reads) +
               n("read_ahead_hits", ahead.hits) + n("read_ahead_misses", ahead.misses) +
               n("read_ahead_dropped", ahead.dropped) + n("pack_screens", source.pack_screens) +
               n("pack_themes", source.pack_themes) + n("placeholders", source.placeholders) +
               n("compile_errors", source.compile_errors) + n("kept_results_used", source.kept_results_used) +
               n("yaml_reads", source.legacy) + n("reloads", source.reloads) + n("compiles_ok", compiler.ok) +
               n("compiles_failed", compiler.failed) + n("compiles_deduplicated", compiler.deduplicated) +
               n("compiles_dropped", compiler.dropped) + n("compile_conflicts", compiler.conflicts) +
               n("compile_write_failures", compiler.write_failures) + n("compile_queued", packs_->compiler->queued()) +
               n("checker_checked", checker.checked) + n("quick_checks", checker.quick_checks) +
               n("deep_checks", checker.deep_checks) + n("restamps", checker.restamps) +
               n("checker_compiles_ok", checker.compiles_ok) + n("checker_compiles_failed", checker.compiles_failed) +
               n("deep_mismatches", checker.deep_mismatches) + n("orphans_removed", checker.orphans_removed) +
               n("last_rotation_ms", checker.last_rotation_ms);
    }
    if (op == "compile" && args.size() == 3) {
        if (!packs_)
            return "ERR unavailable";
        // PATH below data/screens/src/ on the active interface's root (the SD card unless it is a flash interface).
        const auto &path = args[2];
        if (!check_content_relative(path).ok() || path.size() < 6 || path.compare(path.size() - 5, 5, ".yaml") != 0)
            return "ERR content_path_invalid";
        ContentRoot root = ContentRoot::sd;
        if (const auto shown = runtime_ ? runtime_->get_snapshot().interface_id : std::nullopt)
            if (const auto parsed = parse_interface_id(*shown); parsed && parsed->first == ContentRoot::flash)
                root = ContentRoot::flash;
        packs_->compiler->submit(CompileJob{root, path, active_viewport_, CompileJob::Priority::foreground},
                                 [path](const CompileResult &result) {
                                     ESP_LOGI("sc_packs", "compile %s: %s", path.c_str(), result.ok ? "ok" : "failed");
                                 });
        return "OK queued=" + path;
    }
    if (op == "checked" && args.size() == 3 && args[2] == "clear") {
        const auto status = recheck_all_screens();
        return status.ok() ? std::string("OK cleared=1 deep_rotation=1") : "ERR " + status.code;
    }
    return {};
}
}  // namespace smoothie_control::platform
