// Stateful runtimes at the browser boundary. Each runtime lives behind an integer handle; its MeasurementPort
// calls synchronously back into JavaScript (Module.sc_host, installed by packages/core/src/engine/engine_module.ts)
// with primitive arguments and a small output buffer, so no JSON is built per measured string.
#include "handlers.hpp"
#include "runtime_wire.hpp"
#include "../../core/src/internal.hpp"
#include <smoothie_control/screen_ai_edit.hpp>
#include <emscripten/emscripten.h>
#include <cmath>
#include <map>
#include <memory>

// Returns 1 and fills out[0..4] = width, height, baseline, lines, line_height (NaN = absent), or 0 on failure.
// JavaScript exceptions are caught here: unwinding through C++ built with -fno-exceptions would corrupt the runtime.
EM_JS(int, sc_host_measure_text,
      (int handle, const char* text, int text_length, const char* role, int role_length, double max_width, const char* theme, int theme_length,
       double generation, int wrap, int max_lines, double font_size, double* out),
      {
          try {
              return Module.sc_host.measure_text(handle, UTF8ToString(text, text_length), UTF8ToString(role, role_length), max_width,
                                                 UTF8ToString(theme, theme_length), generation, wrap, max_lines, out >> 3, font_size);
          } catch (error) {
              return 0;
          }
      });
// Returns 1 and fills out[0..1] = width, height, or 0 on failure.
EM_JS(int, sc_host_measure_asset, (int handle, const char* revision, int revision_length, const char* path, int path_length, double* out), {
    try {
        return Module.sc_host.measure_asset(handle, UTF8ToString(revision, revision_length), UTF8ToString(path, path_length), out >> 3);
    } catch (error) {
        return 0;
    }
});

namespace smoothie_control::wire {
namespace {
/** wrap codes shared with engine_module.ts: 0 absent, 1 none, 2 word, 3 char. */
int wrap_code(const std::optional<std::string>& wrap) {
    if (!wrap) return 0;
    if (*wrap == "none") return 1;
    if (*wrap == "word") return 2;
    return 3;
}

class HostMeasurement final : public MeasurementPort {
public:
    int handle = 0;
    Result<TextMetrics> measure_text(const TextMeasureRequest& request) override {
        double out[5] = {0, 0, 0, NAN, NAN};
        const int max_lines = request.max_lines ? int(*request.max_lines) : -1;
        if (!sc_host_measure_text(handle, request.text.data(), int(request.text.size()), request.text_role.data(), int(request.text_role.size()), request.max_width,
                                  request.theme_id.data(), int(request.theme_id.size()), double(request.generation), wrap_code(request.wrap), max_lines, request.font_size, out)) {
            return Result<TextMetrics>::failure(sc_error("measurement_failed", "The host could not measure text"));
        }
        TextMetrics metrics{out[0], out[1], out[2]};
        if (!std::isnan(out[3])) metrics.lines = out[3];
        if (!std::isnan(out[4])) metrics.line_height = out[4];
        return Result<TextMetrics>::success(metrics);
    }
    Result<AssetMetrics> measure_asset(const AssetReference& asset) override {
        double out[2] = {0, 0};
        if (!sc_host_measure_asset(handle, asset.interface_id.data(), int(asset.interface_id.size()), asset.path.data(), int(asset.path.size()), out)) {
            return Result<AssetMetrics>::failure(sc_error("measurement_failed", "The host could not measure an asset"));
        }
        return Result<AssetMetrics>::success(AssetMetrics{out[0], out[1]});
    }
};

struct RuntimeEntry {
    std::unique_ptr<HostMeasurement> measurement;
    std::unique_ptr<Runtime> runtime;
    std::shared_ptr<ComponentRegistry> owned_registry;
    Limits limits;
    const ComponentRegistry* registry = nullptr;
};

std::map<int, RuntimeEntry>& runtimes() {
    static std::map<int, RuntimeEntry> table;
    return table;
}
int next_handle = 1;
std::map<int,ScreenAiEditSession>& screen_edit_sessions() {
    static std::map<int,ScreenAiEditSession> sessions;
    return sessions;
}


JsonValue protocol_failure(const std::string& message) { return failure_json(sc_error("engine_protocol", message)); }

RuntimeEntry* find_runtime(const JsonValue& args) {
    const auto found = runtimes().find(int(number_member(args, "handle").value_or(0)));
    return found == runtimes().end() ? nullptr : &found->second;
}

constexpr const char* kControlSchemes[] = {"none", "encoder", "cross", "two_button"};
}

void register_runtime_handlers(HandlerTable& table) {
    table.add("open_screen_ai_edit_session", [](const JsonValue& args) {
        const auto* source = member(args, "source");
        const auto* target = member(args, "target");
        if (!source || !target) return protocol_failure("Edit session needs a target and source");
        auto bytes = bytes_value(*source);
        const auto digest = string_member(*target, "content_sha256");
        if (detail::sha256(bytes) != digest) return failure_json(sc_error("edit_conflict", "The screen changed before the editor opened"));
        const auto* raw = member(*target, "parameters");
        const auto* parameters = raw ? std::get_if<Object>(&raw->data) : nullptr;
        const auto session = number_member(*target, "session_id").value_or(0);
        const auto screen = number_member(*target, "screen_instance_id").value_or(0);
        if (!parameters || parameters->size() > 16 || session < 1 || session > 4294967295.0 ||
            screen < 1 || screen > 4294967295.0 || std::floor(session) != session || std::floor(screen) != screen)
            return protocol_failure("Invalid edit target");
        const int handle = next_handle++;
        screen_edit_sessions().try_emplace(handle, OpenScreenAiEditor{U32(session), U32(screen),
            string_member(*target, "interface_id"), string_member(*target, "path"), digest, *parameters}, std::move(bytes));
        return success_json(double(handle));
    });
    table.add("screen_ai_edit_session", [](const JsonValue& args) {
        const auto found = screen_edit_sessions().find(int(number_member(args, "handle").value_or(0)));
        if (found == screen_edit_sessions().end()) return protocol_failure("Unknown edit session");
        auto& session = found->second;
        const auto operation = string_member(args, "operation");
        using Scope = ScreenAiEditSession::Scope;
        if (operation == "close") {
            screen_edit_sessions().erase(found);
            return success_json(nullptr);
        }
        if (operation == "scope") {
            const auto scope = string_member(args, "scope");
            if (scope != "all_versions" && scope != "current_version") return protocol_failure("Unknown edit scope");
            auto result = session.select_scope(scope == "all_versions" ? Scope::all_versions : Scope::current_version);
            return result.ok ? success_json(nullptr) : failure_json(result.error);
        }
        if (operation == "cancel") {
            session.cancel_generation();
            return success_json(nullptr);
        }
        if (operation == "preview" || operation == "failed") {
            const auto sequence = number_member(args, "sequence").value_or(0);
            if (sequence < 1 || sequence > 9007199254740991.0 || std::floor(sequence) != sequence)
                return protocol_failure("Invalid edit attempt identifier");
            if (operation == "failed") return success_json(session.generation_failed(std::uint64_t(sequence)));
            const auto* candidate = member(args, "candidate");
            if (!candidate) return protocol_failure("Missing validated preview bytes");
            return success_json(session.accept_preview(std::uint64_t(sequence), bytes_value(*candidate)));
        }
        if (operation != "generate" && operation != "retry") return protocol_failure("Unknown edit operation");
        const auto result = operation == "retry" ? session.retry() : session.generate(string_member(args, "instruction"));
        if (!result.ok) return failure_json(result.error);
        const auto& attempt = result.value;
        return success_json(Object{{"sequence", double(attempt.sequence)},
            {"scope", attempt.scope == Scope::all_versions ? "all_versions" : "current_version"},
            {"instruction", attempt.instruction}, {"input", bytes_json(attempt.input)}});
    });

    table.add("render_screen_edit_preview", [](const JsonValue& args) {
        const auto* pack = member(args, "pack");
        const auto* viewport = member(args, "viewport");
        const auto* theme = member(args, "theme");
        if (!pack || !viewport || !theme) return protocol_failure("Preview needs a compiled pack, viewport and theme");
        RuntimeConfig config;
        if (const auto* limits = member(args, "limits")) config.limits = limits_value(*limits);
        auto target = viewport_value(*viewport);
        if (!target.ok) return failure_json(target.error);
        config.viewport = target.value;
        auto tokens = detail::validate_theme(*theme, config.limits);
        if (!tokens.ok) return failure_json(tokens.error);
        config.theme = std::move(tokens.value);

        const auto controls = string_member(args, "controls", "none");
        for (std::size_t i = 0; i < std::size(kControlSchemes); ++i) {
            if (controls == kControlSchemes[i]) config.controls = ControlScheme(i);
        }
        const auto* preserve = member(args, "preserve_visual_interaction");
        const bool preserve_visual_interaction = preserve && std::get_if<bool>(&preserve->data) && std::get<bool>(preserve->data);

        std::map<std::string,std::string> arguments;
        if (const auto* raw = member(args, "arguments")) {
            const auto* fields = std::get_if<Object>(&raw->data);
            if (!fields || fields->size() > 16) return protocol_failure("Invalid preview arguments");
            for (const auto& [name, raw_value] : *fields) {
                const auto* value = std::get_if<std::string>(&raw_value.data);
                if (!value || value->size() > 64) return protocol_failure("Invalid preview argument value");
                arguments.emplace(name, *value);
            }
        }
        MachineSnapshot machine;
        if (const auto* snapshot = member(args, "machine")) {
            const auto event = core_event_value(Object{{"kind", "machine_snapshot"}, {"snapshot", *snapshot}}, config.limits, nullptr);
            if (!event.ok) return failure_json(event.error);
            machine = std::get<CoreMachineSnapshot>(event.value.data).snapshot;
        }
        HostMeasurement measurement;
        config.measurement_port = &measurement;
        auto frame = render_screen_edit_preview(bytes_value(*pack), config, arguments, machine, preserve_visual_interaction);
        if (!frame.ok) return failure_json(frame.error);
        const auto json = core_effect_json(Render{std::move(frame.value)});
        if (!json.ok) return failure_json(json.error);
        const auto* value = member(json.value, "frame");
        return value ? success_json(*value) : protocol_failure("Preview frame was not encoded");
    });
    // args: {handle (measurement callback id chosen by JS), config: TS RuntimeConfig without measurement_port, registry: registered id|object|absent}
    table.add("create_runtime", [](const JsonValue& args) {
        const auto* config_value = member(args, "config");
        if (!config_value) return protocol_failure("create_runtime needs config");
        const auto& config_json = *config_value;
        RuntimeConfig config;
        if (const auto* limits = member(config_json, "limits")) config.limits = limits_value(*limits);
        const auto* viewport_json_value = member(config_json, "viewport");
        auto viewport = viewport_value(viewport_json_value ? *viewport_json_value : JsonValue());
        if (!viewport.ok) return failure_json(viewport.error);
        config.viewport = viewport.value;
        if (const auto* toasts = member(config_json, "request_toasts")) if (const auto* flag = std::get_if<bool>(&toasts->data)) config.request_toasts = *flag;
        const auto* theme = member(config_json, "theme");
        auto tokens = detail::validate_theme(theme ? *theme : JsonValue(), config.limits);
        if (!tokens.ok) return failure_json(tokens.error);
        config.theme = std::move(tokens.value);
        if (const auto* capabilities = member(config_json, "capabilities"); capabilities && std::holds_alternative<Object>(capabilities->data)) {
            for (const auto& [name, enabled] : std::get<Object>(capabilities->data)) {
                if (const auto* flag = std::get_if<bool>(&enabled.data)) config.capabilities[name] = *flag;
            }
        }
        if (const auto initial = number_member(config_json, "initial_session_id")) config.initial_session_id = U32(*initial);
        if (const auto* locale = member(config_json, "locale"); locale && std::holds_alternative<Object>(locale->data)) {
            auto decoded = std::make_shared<Locale>();
            decoded->rtl = string_member(*locale, "direction", "ltr") == "rtl";
            if (const auto* strings = member(*locale, "strings"); strings && std::holds_alternative<Object>(strings->data)) {
                for (const auto& [source, translated] : std::get<Object>(strings->data)) {
                    if (const auto* text = std::get_if<std::string>(&translated.data)) decoded->strings[source] = *text;
                }
            }
            config.locale = std::move(decoded);
        }
        const auto controls = string_member(config_json, "controls", "none");
        for (std::size_t i = 0; i < std::size(kControlSchemes); ++i) {
            if (controls == kControlSchemes[i]) config.controls = ControlScheme(i);
        }
        RuntimeEntry entry;
        entry.measurement = std::make_unique<HostMeasurement>();
        const int handle = next_handle++;
        entry.measurement->handle = handle;
        config.measurement_port = entry.measurement.get();
        config.registry = registry_argument(args, entry.owned_registry);
        auto created = create_runtime(config);
        if (!created.ok) return failure_json(created.error);
        entry.runtime = std::move(created.value);
        entry.limits = config.limits;
        entry.registry = config.registry;
        runtimes()[handle] = std::move(entry);
        return success_json(double(handle));
    });
    table.add("runtime_dispatch", [](const JsonValue& args) {
        auto* entry = find_runtime(args);
        if (!entry) return protocol_failure("Unknown runtime handle");
        const auto* event_value = member(args, "event");
        auto event = core_event_value(event_value ? *event_value : JsonValue(), entry->limits, entry->registry);
        if (!event.ok) {
            // Like the TS runtime, an invalid theme is reported as a diagnostic effect, not a failed dispatch.
            if (event_value && string_member(*event_value, "kind") == "theme_changed" && event.error.code != "engine_protocol") {
                return success_json(Array{Object{{"kind", "diagnostic"}, {"error", error_json(event.error)}}});
            }
            return failure_json(event.error);
        }
        auto effects = entry->runtime->dispatch(event.value);
        if (!effects.ok) return failure_json(effects.error);
        Array out;
        for (const auto& effect : effects.value) {
            auto encoded = core_effect_json(effect);
            if (!encoded.ok) return failure_json(encoded.error);
            out.push_back(std::move(encoded.value));
        }
        return success_json(std::move(out));
    });
    table.add("runtime_snapshot", [](const JsonValue& args) {
        auto* entry = find_runtime(args);
        if (!entry) return protocol_failure("Unknown runtime handle");
        return success_json(runtime_snapshot_json(entry->runtime->get_snapshot()));
    });
    table.add("runtime_dispose", [](const JsonValue& args) {
        auto* entry = find_runtime(args);
        if (!entry) return protocol_failure("Unknown runtime handle");
        entry->runtime->dispose();
        // The final snapshot outlives the handle: TS callers may still read a disposed runtime's state.
        auto final_snapshot = runtime_snapshot_json(entry->runtime->get_snapshot());
        runtimes().erase(int(number_member(args, "handle").value_or(0)));
        return success_json(std::move(final_snapshot));
    });
}
}
