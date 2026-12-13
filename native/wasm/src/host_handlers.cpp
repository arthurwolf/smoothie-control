// Host-facing helpers of the browser boundary: themes, screen YAML customization, interface settings checks,
// gesture settings and the press recognizer. Each handler calls the same native function the firmware uses.
#include "handlers.hpp"
#include "runtime_wire.hpp"
#include "../../core/src/internal.hpp"
#include "../../core/src/gesture_context.hpp"
#include "../../core/src/draw.hpp"
#include <smoothie_control/interface_settings.hpp>
#include <smoothie_control/press_recognizer.hpp>
#include <smoothie_control/screen_compiler.hpp>
#include <map>
#include <memory>

namespace smoothie_control::wire {
namespace {
// Lexical enum order of contracts/native/include/smoothie_control/gestures.hpp; TS names.
constexpr const char* kButtons[] = {"back", "down", "enter", "left", "next", "previous", "right", "up"};
constexpr const char* kGestures[] = {"single", "long", "double", "triple"};

std::optional<PressButton> button_value(const std::string& name) {
    for (std::size_t i = 0; i < std::size(kButtons); ++i) {
        if (name == kButtons[i]) return PressButton(i);
    }
    return std::nullopt;
}

JsonValue bindings_json(const GestureBindings& bindings) {
    Object out;
    for (const auto& [button, gestures] : bindings) {
        Object entries;
        for (const auto& [gesture, action] : gestures) entries[kGestures[std::size_t(gesture)]] = encode_gesture_action(action);
        out[kButtons[std::size_t(button)]] = std::move(entries);
    }
    return out;
}

JsonValue presses_json(const std::vector<RecognizedPress>& presses) {
    Array out;
    for (const auto& press : presses) {
        out.emplace_back(Object{{"button", kButtons[std::size_t(press.button)]}, {"gesture", kGestures[std::size_t(press.gesture)]}, {"timestamp", press.timestamp}});
    }
    return out;
}

JsonValue protocol_failure(const std::string& message) { return failure_json(sc_error("engine_protocol", message)); }

Result<ThemeTokens> theme_argument(const JsonValue& args, const char* key, const Limits& limits) {
    const auto* value = member(args, key);
    return detail::validate_theme(value ? *value : JsonValue(), limits);
}

Result<ScreenCustomization> customization_value(const JsonValue* value) {
    if (!value) return Result<ScreenCustomization>::failure(sc_error("edit_invalid", "Invalid customization target"));
    ScreenCustomization out;
    out.screen_id = string_member(*value, "screen_id");
    out.node_id = string_member(*value, "node_id");
    if (const auto variant = number_member(*value, "variant")) {
        if (*variant < 0 || std::floor(*variant) != *variant) return Result<ScreenCustomization>::failure(sc_error("edit_invalid", "Invalid customization target"));
        out.variant = std::size_t(*variant);
    }
    const auto* change = member(*value, "change");
    if (change && string_member(*change, "kind") == "reorder") {
        out.change.kind = ScreenCustomization::Kind::reorder;
        if (const auto* ids = member(*change, "ids"); ids && std::holds_alternative<Array>(ids->data)) {
            for (const auto& id : std::get<Array>(ids->data)) {
                if (const auto* text = std::get_if<std::string>(&id.data)) out.change.ids.push_back(*text);
            }
        }
    } else {
        out.change.step = change ? number_member(*change, "step").value_or(0) : 0;
    }
    return Result<ScreenCustomization>::success(std::move(out));
}

/** The screen a host check refers to: the bytes or authored value the wrapper recorded at decode time. */
Result<ScreenDefinition> source_screen(const JsonValue& args, std::shared_ptr<ComponentRegistry>& owned) {
    const Limits limits = member(args, "limits") ? limits_value(*member(args, "limits")) : Limits{};
    const auto* registry = registry_argument(args, owned);
    if (const auto* bytes = member(args, "bytes")) return decode_screen(bytes_value(*bytes), limits, string_member(args, "path"), registry);
    const auto* value = member(args, "value");
    return decode_screen_value(value ? *value : JsonValue(), limits, registry);
}

std::map<int, std::unique_ptr<PressRecognizer>>& recognizers() {
    static std::map<int, std::unique_ptr<PressRecognizer>> table;
    return table;
}
int next_recognizer = 1;

PressRecognizer* find_recognizer(const JsonValue& args) {
    const auto found = recognizers().find(int(number_member(args, "handle").value_or(0)));
    return found == recognizers().end() ? nullptr : found->second.get();
}

PressTiming timing_value(const JsonValue* value) {
    PressTiming timing;
    if (!value) return timing;
    timing.long_ms = number_member(*value, "long_ms").value_or(timing.long_ms);
    timing.gap_ms = number_member(*value, "gap_ms").value_or(timing.gap_ms);
    return timing;
}

/** Colour-relevant fields of a part style: what theme checks read. Lengths are not needed and not decoded. */
PartStyle part_colors_value(const JsonValue& value) {
    PartStyle style;
    for (const auto* field : {"background", "foreground", "border_color", "text_role"}) {
        if (const auto* text = member(value, field); text && std::holds_alternative<std::string>(text->data)) {
            auto& slot = std::string(field) == "background" ? style.background : std::string(field) == "foreground" ? style.foreground
                         : std::string(field) == "border_color" ? style.border_color : style.text_role;
            slot = std::get<std::string>(text->data);
        }
    }
    style.opacity = number_member(value, "opacity");
    return style;
}

JsonValue part_colors_json(const PartStyle& style) {
    Object out;
    if (style.background) out["background"] = *style.background;
    if (style.foreground) out["foreground"] = *style.foreground;
    if (style.border_color) out["border_color"] = *style.border_color;
    if (style.text_role) out["text_role"] = *style.text_role;
    if (style.opacity) out["opacity"] = *style.opacity;
    return out;
}

Result<ThemeTokens> theme_argument(const JsonValue& args) {
    const auto* theme = member(args, "theme");
    return detail::validate_theme(theme ? *theme : JsonValue(), member(args, "limits") ? limits_value(*member(args, "limits")) : Limits{});
}
}

void register_host_handlers(HandlerTable& table) {
    // Theme checks: a token (with derived fallbacks) to its colour text, or null when the theme cannot resolve it.
    table.add("theme_color", [](const JsonValue& args) {
        auto theme = theme_argument(args);
        if (!theme.ok) return failure_json(theme.error);
        const auto color = detail::theme_color(theme.value, string_member(args, "name"));
        return success_json(color ? JsonValue(*color) : JsonValue());
    });
    // The style the renderer gives a component part: registry default < theme part < theme variant (colour fields).
    table.add("part_style", [](const JsonValue& args) {
        auto theme = theme_argument(args);
        if (!theme.ok) return failure_json(theme.error);
        const auto* origin_value = member(args, "origin");
        if (!origin_value) return failure_json(sc_error("engine_protocol", "part_style needs origin"));
        ComponentOrigin origin{string_member(*origin_value, "kind"), string_member(*origin_value, "part"), std::nullopt, nullptr};
        if (const auto* variant = member(*origin_value, "variant"); variant && std::holds_alternative<std::string>(variant->data)) origin.variant = std::get<std::string>(variant->data);
        if (const auto* parts = member(*origin_value, "parts"); parts && std::holds_alternative<Object>(parts->data)) {
            auto decoded = std::make_shared<std::map<std::string, PartStyle>>();
            for (const auto& [name, style] : std::get<Object>(parts->data)) (*decoded)[name] = part_colors_value(style);
            origin.parts = decoded;
        }
        return success_json(part_colors_json(detail::part_style(&origin, theme.value)));
    });
    table.add("decode_theme", [](const JsonValue& args) {
        const Limits limits = member(args, "limits") ? limits_value(*member(args, "limits")) : Limits{};
        const auto* bytes = member(args, "bytes");
        return result_json(decode_theme(bytes ? bytes_value(*bytes) : Bytes{}, limits, string_member(args, "path")),
                           [](const ThemeTokens& tokens) { return detail::theme_json(tokens); });
    });
    table.add("decode_locale", [](const JsonValue& args) {
        const Limits limits = member(args, "limits") ? limits_value(*member(args, "limits")) : Limits{};
        const auto* bytes = member(args, "bytes");
        return result_json(decode_locale(bytes ? bytes_value(*bytes) : Bytes{}, limits, string_member(args, "path")),
                           [](const Locale& locale) {
                               Object strings;
                               for (const auto& [source, translated] : locale.strings) strings[source] = translated;
                               return JsonValue(Object{{"direction", locale.rtl ? "rtl" : "ltr"}, {"strings", std::move(strings)}});
                           });
    });
    // args: {base, package_theme?, user_override?, parents?: {path: tokens}, limits}; returns {tokens, diagnostics}.
    table.add("resolve_theme", [](const JsonValue& args) {
        ThemeResolutionConfig config;
        if (const auto* limits = member(args, "limits")) config.limits = limits_value(*limits);
        auto base = theme_argument(args, "base", config.limits);
        if (!base.ok) return failure_json(base.error);
        config.base = std::move(base.value);
        if (member(args, "package_theme")) {
            auto package_theme = theme_argument(args, "package_theme", config.limits);
            if (!package_theme.ok) return failure_json(package_theme.error);
            config.package_theme = std::move(package_theme.value);
        }
        if (const auto* override_value = member(args, "user_override"); override_value && std::holds_alternative<Object>(override_value->data)) {
            config.user_override = std::get<Object>(override_value->data);
        }
        if (const auto* parents = member(args, "parents"); parents && std::holds_alternative<Object>(parents->data)) {
            for (const auto& [path, tokens] : std::get<Object>(parents->data)) {
                auto parent = detail::validate_theme(tokens, config.limits);
                if (!parent.ok) return failure_json(parent.error);
                config.parents[path] = std::move(parent.value);
            }
        }
        const auto resolved = resolve_theme(config);
        Array diagnostics;
        for (const auto& diagnostic : resolved.diagnostics) diagnostics.push_back(error_json(diagnostic));
        return success_json(Object{{"tokens", detail::theme_json(resolved.tokens)}, {"diagnostics", std::move(diagnostics)}});
    });
    // args: {base, current, customization, limits, registry?}
    table.add("customize_screen_yaml", [](const JsonValue& args) {
        const Limits limits = member(args, "limits") ? limits_value(*member(args, "limits")) : Limits{};
        auto customization = customization_value(member(args, "customization"));
        if (!customization.ok) return failure_json(customization.error);
        std::shared_ptr<ComponentRegistry> owned;
        const auto* registry = registry_argument(args, owned);
        const auto* base = member(args, "base");
        const auto* current = member(args, "current");
        return result_json(customize_screen_yaml(base ? bytes_value(*base) : Bytes{}, current ? bytes_value(*current) : Bytes{}, customization.value, limits, registry),
                           [](const ScreenCustomizationResult& result) {
                               return JsonValue(Object{{"bytes", bytes_json(result.bytes)}, {"changed", result.changed}, {"target_pointer", result.target_pointer}});
                           });
    });
    table.add("identify_screen_parameters", [](const JsonValue& args) {
        const auto* source = member(args, "source");
        const auto* raw_arguments = member(args, "arguments");
        const auto* fields = raw_arguments ? std::get_if<Object>(&raw_arguments->data) : nullptr;
        if (!source || !fields || fields->size() > 16)
            return protocol_failure("Screen identity requires source and bounded arguments");
        std::map<std::string,std::string> arguments;
        for (const auto& [name, raw_value] : *fields) {
            const auto* value = std::get_if<std::string>(&raw_value.data);
            if (!value || value->size() > 64) return protocol_failure("Invalid screen argument value");
            arguments.emplace(name, *value);
        }
        const auto* raw_limits = member(args, "limits");
        const Limits limits = raw_limits ? limits_value(*raw_limits) : Limits{};
        std::shared_ptr<ComponentRegistry> owned;
        const auto* registry = registry_argument(args, owned);
        auto screen = decode_screen(bytes_value(*source), limits, string_member(args, "path"), registry);
        if (!screen.ok) return failure_json(screen.error);
        return result_json(identify_screen_parameters(screen.value, arguments), [](const ScreenParameterIdentity& identity) {
            return JsonValue(Object{{"canonical_tuple", identity.canonical_tuple}, {"tuple_sha256", identity.tuple_sha256},
                                    {"schema_sha256", identity.schema_sha256}});
        });
    });
    table.add("compile_screen_edit_preview", [](const JsonValue& args) {
        CompileInput input;
        input.source_path = string_member(args, "path");
        if (const auto* limits = member(args, "limits")) input.limits = limits_value(*limits);
        const auto* viewport = member(args, "viewport");
        auto target = viewport_value(viewport ? *viewport : JsonValue());
        if (!target.ok) return failure_json(target.error);
        input.target = target.value;
        std::shared_ptr<ComponentRegistry> owned;
        input.registry = registry_argument(args, owned);
        const auto* digest = member(args, "registry_sha256");
        const auto digest_bytes = digest ? bytes_value(*digest) : Bytes{};
        if (digest_bytes.size() != 32)
            return failure_json(sc_error("registry_missing", "Preview requires the component registry digest"));
        std::array<std::uint8_t, 32> registry_sha256{};
        std::copy(digest_bytes.begin(), digest_bytes.end(), registry_sha256.begin());
        input.registry_sha256 = registry_sha256;
        const auto* dependencies = member(args, "dependencies");
        const auto* files = dependencies ? std::get_if<Object>(&dependencies->data) : nullptr;
        input.read = [files, &input](std::string_view path) -> std::optional<SourceFile> {
            if (!files) return std::nullopt;
            const auto file = files->find(std::string(path));
            if (file == files->end()) return std::nullopt;
            auto bytes = bytes_value(file->second);
            if (bytes.size() > input.limits.max_document_bytes) return std::nullopt;
            const SourceStamp stamp{bytes.size(), 0};
            return SourceFile{file->first, std::move(bytes), stamp};
        };
        const auto* original = member(args, "original");
        const auto* candidate = member(args, "candidate");
        const auto preview = compile_screen_edit_preview(input, original ? bytes_value(*original) : Bytes{},
                                                         candidate ? bytes_value(*candidate) : Bytes{});
        if (!preview.ok) {
            const auto& diagnostic = preview.diagnostics.front();
            auto error = sc_error(diagnostic.code, diagnostic.message);
            error.path = diagnostic.path;
            if (diagnostic.line) error.source_line = diagnostic.line;
            if (diagnostic.column) error.source_column = diagnostic.column;
            return failure_json(error);
        }
        return success_json(bytes_json(preview.pack));
    });
    // args: {bytes, path} or {value}, plus limits, registry and target; true when the screen offers the route.
    table.add("valid_interface_settings", [](const JsonValue& args) {
        std::shared_ptr<ComponentRegistry> owned;
        auto screen = source_screen(args, owned);
        if (!screen.ok) return success_json(false);
        return success_json(valid_interface_route(screen.value, string_member(args, "target", interface_selector_path)));
    });
    table.add("interface_selector_path", [](const JsonValue&) { return success_json(std::string(interface_selector_path)); });
    table.add("default_gesture_bindings", [](const JsonValue& args) { return success_json(bindings_json(default_gesture_bindings(bool_member(args, "has_back")))); });
    table.add("effective_gesture_bindings", [](const JsonValue& args) {
        const auto* configuration = member(args, "configuration");
        auto decoded = decode_gesture_configuration(configuration ? *configuration : JsonValue());
        if (!decoded.ok) return failure_json(decoded.error);
        GestureBindings result = default_gesture_bindings(bool_member(args, "has_back"));
        for (const auto& [button, gestures] : decoded.value.bindings) {
            for (const auto& [gesture, action] : gestures) result[button][gesture] = action;
        }
        return success_json(bindings_json(result));
    });
    table.add("validate_gesture_configuration", [](const JsonValue& args) {
        const auto* value = member(args, "value");
        return success_json(decode_gesture_configuration(value ? *value : JsonValue()).ok);
    });
    table.add("validate_gesture_action", [](const JsonValue& args) {
        const auto* value = member(args, "value");
        return success_json(decode_gesture_action(value ? *value : JsonValue()).ok);
    });
    table.add("validate_favorite_configuration", [](const JsonValue& args) {
        const auto* value = member(args, "value");
        return success_json(decode_favorite_configuration(value ? *value : JsonValue()).ok);
    });
    // Browser settings list order: navigation first, parameterized actions beside their relatives. The native
    // catalogue stays in enum order because the firmware's action chooser indexes it by enum value.
    table.add("gesture_action_catalogue", [](const JsonValue&) {
        static constexpr const char* kDisplayOrder[] = {"none", "home", "parent", "history_back", "previous_screen", "open_screen", "favorites",
                                                        "context_menu", "screen_context_menu", "item_help", "gesture_help", "fine_coarse", "increment", "reorder", "reset_default",
                                                        "revert_edit", "first", "last", "machine_controls", "brightness", "brightness_presets", "run_macro"};
        const auto rows = gesture_action_catalogue();
        Array ordered;
        for (const char* key : kDisplayOrder) {
            for (const auto& row : rows) {
                if (string_member(row, "key") == key) ordered.push_back(row);
            }
        }
        return ordered.size() == rows.size() ? success_json(std::move(ordered)) : protocol_failure("Gesture display order is incomplete");
    });
    table.add("gesture_action_label", [](const JsonValue& args) {
        const auto* value = member(args, "action");
        auto action = decode_gesture_action(value ? *value : JsonValue());
        if (action.ok) return success_json(detail::gesture_action_label(action.value));
        // Like the TS label, an action with invalid parameters is still named by its kind.
        const std::string kind = value ? string_member(*value, "kind") : std::string();
        for (const auto& row : gesture_action_catalogue()) {
            if (string_member(row, "key") == kind) return success_json(string_member(row, "text"));
        }
        return success_json(std::string("Unavailable action"));
    });

    // Press recognizer handles: create {timing?} -> handle; feed {handle, edge}; tick {handle, timestamp}; deadline; cancel; dispose.
    table.add("press_create", [](const JsonValue& args) {
        auto recognizer = std::make_unique<PressRecognizer>();
        if (!recognizer->configure(timing_value(member(args, "timing")))) return failure_json(sc_error("invalid_config", "Invalid press recognition timing"));
        const int handle = next_recognizer++;
        recognizers()[handle] = std::move(recognizer);
        return success_json(double(handle));
    });
    table.add("press_feed", [](const JsonValue& args) {
        auto* recognizer = find_recognizer(args);
        if (!recognizer) return protocol_failure("Unknown press recognizer");
        const auto* edge = member(args, "edge");
        const auto button = edge ? button_value(string_member(*edge, "button")) : std::nullopt;
        if (!button) return success_json(Array{});
        ButtonTransition transition{*button, bool_member(*edge, "pressed"), number_member(*edge, "timestamp").value_or(0), bool_member(*edge, "repeat")};
        return success_json(presses_json(recognizer->feed(transition)));
    });
    table.add("press_tick", [](const JsonValue& args) {
        auto* recognizer = find_recognizer(args);
        if (!recognizer) return protocol_failure("Unknown press recognizer");
        return success_json(presses_json(recognizer->tick(number_member(args, "timestamp").value_or(0))));
    });
    table.add("press_deadline", [](const JsonValue& args) {
        auto* recognizer = find_recognizer(args);
        if (!recognizer) return protocol_failure("Unknown press recognizer");
        const auto deadline = recognizer->deadline();
        return success_json(deadline ? JsonValue(*deadline) : JsonValue());
    });
    table.add("press_cancel", [](const JsonValue& args) {
        auto* recognizer = find_recognizer(args);
        if (!recognizer) return protocol_failure("Unknown press recognizer");
        recognizer->cancel();
        return success_json(nullptr);
    });
    table.add("press_dispose", [](const JsonValue& args) {
        recognizers().erase(int(number_member(args, "handle").value_or(0)));
        return success_json(nullptr);
    });

    // args: {bytes, path} or {value} (the screen source), viewport, snapshot {screen, session, machine, capabilities, parameters},
    // limits, registry; returns 0 for the base root or 1 + the index of the selected variant.
    table.add("select_screen_variant", [](const JsonValue& args) {
        std::shared_ptr<ComponentRegistry> owned;
        auto screen = source_screen(args, owned);
        if (!screen.ok) return failure_json(screen.error);
        const auto* viewport_json_value = member(args, "viewport");
        auto viewport = viewport_value(viewport_json_value ? *viewport_json_value : JsonValue());
        if (!viewport.ok) return failure_json(viewport.error);
        detail::BindingSnapshot snapshot;
        std::map<std::string, std::string> arguments;
        if (const auto* value = member(args, "snapshot")) {
            if (const auto* parameters = member(*value, "parameters")) {
                const auto* fields = std::get_if<Object>(&parameters->data);
                if (!fields || fields->size() > 16) return protocol_failure("Invalid variant arguments");
                for (const auto& [name, field] : *fields) {
                    const auto* text = std::get_if<std::string>(&field.data);
                    if (!text || text->size() > 64) return protocol_failure("Invalid variant argument value");
                    arguments.emplace(name, *text);
                }
            }
            if (const auto* screen_state = member(*value, "screen"); screen_state && std::holds_alternative<Object>(screen_state->data)) snapshot.screen = std::get<Object>(screen_state->data);
            if (const auto* session = member(*value, "session"); session && std::holds_alternative<Object>(session->data)) snapshot.session = std::get<Object>(session->data);
            if (const auto* machine = member(*value, "machine")) snapshot.machine = *machine;
            if (const auto* capabilities = member(*value, "capabilities"); capabilities && std::holds_alternative<Object>(capabilities->data)) {
                for (const auto& [name, enabled] : std::get<Object>(capabilities->data)) {
                    if (const auto* flag = std::get_if<bool>(&enabled.data)) snapshot.capabilities[name] = *flag;
                }
            }
        }
        auto resolved = resolve_screen_arguments(screen.value, arguments);
        if (!resolved.ok) return failure_json(resolved.error);
        for (auto& [name, value] : resolved.value) snapshot.parameters.emplace(name, std::move(value));
        const auto* evaluation = member(args, "evaluation_limits");
        if (!evaluation) evaluation = member(args, "limits");
        const Limits limits = evaluation ? limits_value(*evaluation) : Limits{};
        const auto selected = detail::select_screen_variant(screen.value, viewport.value, snapshot, limits);
        if (selected && screen.value.variants[selected-1].root.id == "short-rail-frame") {
            // Generated chrome has no authored YAML variant index. Send just
            // this resolved root and keep editing tied to authored variants.
            ScreenDefinition layout;
            layout.root = std::move(screen.value.variants[selected-1].root);
            auto encoded = detail::screen_json(layout);
            return success_json(std::move(std::get<Object>(encoded.data).at("root")));
        }
        return success_json(double(selected));
    });
    // args: {viewport}; the circle and, for the fractal layout, its corner floats (display previews draw them).
    table.add("round_geometry", [](const JsonValue& args) {
        const auto* viewport_json_value = member(args, "viewport");
        auto viewport = viewport_value(viewport_json_value ? *viewport_json_value : JsonValue());
        if (!viewport.ok) return failure_json(viewport.error);
        const auto geometry = detail::round_geometry(viewport.value);
        Array floats;
        for (const auto& rect : geometry.floats) floats.emplace_back(Object{{"x", rect.x}, {"y", rect.y}, {"width", rect.width}, {"height", rect.height}});
        return success_json(Object{{"cx", geometry.cx}, {"cy", geometry.cy}, {"radius", geometry.radius}, {"floats", std::move(floats)}});
    });
}
}
