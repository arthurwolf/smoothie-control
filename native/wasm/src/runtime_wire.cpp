// Runtime boundary wire forms (see runtime_wire.hpp). Field presence follows the TS contract types: optional
// TS fields are emitted only when the native value is set or differs from the TS "absent" default.
#include "runtime_wire.hpp"
#include "../../core/src/internal.hpp"
#include <smoothie_control/screen_pack.hpp>

namespace smoothie_control::wire {
namespace {
template<class E, std::size_t N> std::optional<E> enum_value(const std::string& text, const char* const (&names)[N]) {
    for (std::size_t i = 0; i < N; ++i) {
        if (text == names[i]) return E(i);
    }
    return std::nullopt;
}
template<class E, std::size_t N> const char* enum_name(E value, const char* const (&names)[N]) {
    const auto index = std::size_t(value);
    return index < N ? names[index] : "";
}

constexpr const char* kPrimitiveKinds[] = {"container", "text", "image", "icon", "button", "value", "progress", "toggle",
                                           "number_input", "text_input", "list", "canvas", "svg"};
constexpr const char* kInputKinds[] = {"pointer_down", "pointer_move", "pointer_up", "pointer_cancel", "focus_next", "focus_previous", "activate",
                                       "back", "adjust", "key", "text", "composition_start", "composition_update", "composition_end", "joystick",
                                       "focus", "select_item", "scroll", "focus_move"};
constexpr const char* kInputSources[] = {"touch", "pointer", "encoder", "button", "keyboard", "joystick", "platform"};
constexpr const char* kDirections[] = {"up", "down", "left", "right"};
constexpr const char* kDrawKinds[] = {"rect", "rounded_rect", "line", "polyline", "circle", "arc", "text", "image", "ring", "ellipse", "triangle", "gradient_rect"};
constexpr const char* kLifecycles[] = {"created", "loading", "ready", "visible", "suspended", "closing", "disposed", "failed"};
constexpr const char* kControlSchemes[] = {"none", "encoder", "cross", "two_button"};

ScError unsupported(const std::string& what) { return ScError{"engine_protocol", "Unsupported at the engine boundary: " + what}; }
template<class T> Result<T> fail(ScError error) { return Result<T>::failure(std::move(error)); }

double number_or(const JsonValue& value, const char* key, double fallback) { return number_member(value, key).value_or(fallback); }

JsonValue rect_json(const Rect& rect) { return Object{{"x", rect.x}, {"y", rect.y}, {"width", rect.width}, {"height", rect.height}}; }

JsonValue insets_json(const Insets& insets) { return Object{{"top", insets.top}, {"right", insets.right}, {"bottom", insets.bottom}, {"left", insets.left}}; }

JsonValue style_json(const NodeStyle& style) {
    Object out;
    put_optional(out, "foreground", style.foreground);
    put_optional(out, "background", style.background);
    put_optional(out, "border_color", style.border_color);
    put_optional(out, "border_width", style.border_width);
    put_optional(out, "radius", style.radius);
    put_optional(out, "text_role", style.text_role);
    put_optional(out, "opacity", style.opacity);
    if (!style.edges.empty()) {
        Array rings;
        for (const auto& ring : style.edges) rings.push_back(Object{{"top_left", ring.top_left}, {"bottom_right", ring.bottom_right}, {"width", ring.width}});
        out["edges"] = std::move(rings);
    }
    put_optional(out, "backdrop_blur", style.backdrop_blur);
    if (style.brackets) out["brackets"] = Object{{"size", style.brackets->size}, {"width", style.brackets->width}, {"inset", style.brackets->inset}, {"color", style.brackets->color}};
    if (!style.text_shadows.empty()) {
        Array shadows;
        for (const auto& shadow : style.text_shadows)
            shadows.push_back(Object{{"x", shadow.x}, {"y", shadow.y}, {"blur", shadow.blur}, {"spread", shadow.spread}, {"color", shadow.color}});
        out["text_shadows"] = std::move(shadows);
    }
    if (!style.shadows.empty()) {
        Array shadows;
        for (const auto& shadow : style.shadows)
            shadows.push_back(Object{{"x", shadow.x}, {"y", shadow.y}, {"blur", shadow.blur}, {"spread", shadow.spread}, {"color", shadow.color}});
        out["shadows"] = std::move(shadows);
    }
    return out;
}

JsonValue point_json(const Point& point) { return Object{{"x", point.x}, {"y", point.y}}; }

JsonValue draw_json(const DrawPrimitive& item) {
    using K = DrawPrimitive::Kind;
    Object out{{"kind", enum_name(item.kind, kDrawKinds)}};
    const auto points = [&] {
        Array list;
        for (const auto& point : item.points) list.push_back(point_json(point));
        return list;
    };
    const auto angles = [&] {
        // Arcs always carry angles; native sets has_angles only on rings, where angles are optional.
        if (!item.has_angles && item.kind != K::arc) return;
        out["start_angle"] = item.start_angle;
        out["end_angle"] = item.end_angle;
    };
    switch (item.kind) {
    case K::rect:
    case K::rounded_rect:
        out.insert({{"x", item.x}, {"y", item.y}, {"width", item.width}, {"height", item.height}, {"color", item.color}});
        if (item.kind == K::rounded_rect) out["radius"] = item.radius;
        break;
    case K::line:
    case K::polyline:
        out.insert({{"points", points()}, {"color", item.color}, {"width", item.width}});
        if (item.closed) out["closed"] = true;
        break;
    case K::circle:
    case K::arc:
        out.insert({{"x", item.x}, {"y", item.y}, {"radius", item.radius}, {"color", item.color}});
        angles();
        break;
    case K::ring:
        out.insert({{"x", item.x}, {"y", item.y}, {"radius", item.radius}, {"thickness", item.thickness}, {"color", item.color}});
        angles();
        break;
    case K::ellipse:
        out.insert({{"x", item.x}, {"y", item.y}, {"rx", item.rx}, {"ry", item.ry}, {"color", item.color}});
        break;
    case K::triangle:
        out.insert({{"points", points()}, {"color", item.color}});
        break;
    case K::gradient_rect:
        out.insert({{"x", item.x}, {"y", item.y}, {"width", item.width}, {"height", item.height}, {"from", item.from}, {"to", item.to}, {"direction", item.direction}});
        break;
    case K::text:
        out.insert({{"x", item.x}, {"y", item.y}, {"text", item.text}, {"color", item.color}});
        if (!item.text_role.empty()) out["text_role"] = item.text_role;
        if (!item.anchor.empty()) out["anchor"] = item.anchor;
        if (!item.baseline.empty()) out["baseline"] = item.baseline;
        break;
    case K::image:
        out.insert({{"x", item.x}, {"y", item.y}, {"width", item.width}, {"height", item.height}, {"asset", item.asset}});
        break;
    }
    return out;
}

JsonValue render_node_json(const RenderNode& node) {
    Object interaction{{"enabled", node.interaction.enabled}, {"focused", node.interaction.focused}, {"pressed", node.interaction.pressed},
                       {"busy", node.interaction.busy}, {"unknown", node.interaction.unknown}};
    put_optional(interaction, "disabled_reason", node.interaction.disabled_reason);
    put_optional(interaction, "error_reason", node.interaction.error_reason);
    Object a11y{{"label", node.a11y.label.value_or("")}};
    put_optional(a11y, "description", node.a11y.description);
    put_optional(a11y, "role", node.a11y.role);
    Object out{{"id", node.id}, {"kind", enum_name(node.kind, kPrimitiveKinds)}, {"bounds", rect_json(node.bounds)}, {"clip", rect_json(node.clip)},
               {"style", style_json(node.style)}, {"interaction", std::move(interaction)}, {"a11y", std::move(a11y)}};
    if (node.font_size > 0) out["font_size"] = node.font_size;
    if (node.label_box) out["label_box"] = rect_json(*node.label_box);
    if (node.icon_box) out["icon_box"] = rect_json(*node.icon_box);
    if (node.shadow_clip) out["shadow_clip"] = rect_json(*node.shadow_clip);
    put_optional(out, "text", node.text);
    if (node.value) out["value"] = *node.value;
    if (node.asset) out["asset"] = Object{{"interface_id", node.asset->interface_id}, {"path", node.asset->path}};
    // TS emits `draw` for every canvas/svg node and the list fields for every list node, even when empty.
    const bool drawable = node.kind == PrimitiveKind::canvas || node.kind == PrimitiveKind::svg;
    if (drawable || !node.draw.empty()) {
        Array draw;
        for (const auto& item : node.draw) draw.push_back(draw_json(item));
        out["draw"] = std::move(draw);
    }
    if (node.kind == PrimitiveKind::list || !node.list_keys.empty()) {
        Array keys;
        for (const auto& key : node.list_keys) keys.emplace_back(key);
        out["list_keys"] = std::move(keys);
    }
    if (node.kind == PrimitiveKind::list || !node.list_items.empty()) {
        Array items;
        for (const auto& item : node.list_items) {
            Object entry{{"key", item.key}, {"text", item.text}};
            if (item.value) entry["value"] = *item.value;
            items.emplace_back(std::move(entry));
        }
        out["list_items"] = std::move(items);
    }
    put_optional(out, "selected_key", node.selected_key);
    put_optional(out, "min", node.min);
    put_optional(out, "max", node.max);
    put_optional(out, "step", node.step);
    if (node.max_length) out["max_length"] = double(*node.max_length);
    put_optional(out, "placeholder", node.placeholder);
    if (node.secret) out["secret"] = true;
    put_optional(out, "charset", node.charset);
    if (node.decoration) out["decoration"] = true;
    if (node.content_inset_right != 0) out["content_inset_right"] = node.content_inset_right;
    if (node.interactive) out["interactive"] = true;
    put_optional(out, "text_wrap", node.text_wrap);
    if (node.text_max_lines) out["text_max_lines"] = double(*node.text_max_lines);
    put_optional(out, "text_overflow", node.text_overflow);
    put_optional(out, "text_align", node.text_align);
    if (node.text_rotation) out["text_rotation"] = double(node.text_rotation);
    if (node.icon_stack) out["icon_stack"] = true;
    return out;
}

JsonValue render_frame_json(const RenderFrame& frame) {
    Array nodes;
    for (const auto& node : frame.nodes) nodes.push_back(render_node_json(node));
    Array dirty;
    for (const auto& rect : frame.dirty_regions) dirty.push_back(rect_json(rect));
    Object out{{"revision", double(frame.revision)}, {"viewport", viewport_json(frame.viewport)}, {"nodes", std::move(nodes)}, {"dirty_regions", std::move(dirty)}};
    put_optional(out, "focus_id", frame.focus_id);
    put_optional(out, "focus_color", frame.focus_color);
    if (frame.screen_instance_id) out["screen_instance_id"] = double(*frame.screen_instance_id);
    if (frame.plugin_session_id) out["plugin_session_id"] = double(*frame.plugin_session_id);
    if (frame.scene_revision) out["scene_revision"] = double(*frame.scene_revision);
    return out;
}

JsonValue input_event_json(const InputEvent& event);
Result<ScError> error_value(const JsonValue* value) {
    if (!value || !std::holds_alternative<Object>(value->data)) return fail<ScError>(unsupported("error must be an object"));
    ScError error{string_member(*value, "code"), string_member(*value, "message"), bool_member(*value, "retryable")};
    if (const auto* path = member(*value, "path"); path && std::holds_alternative<std::string>(path->data)) error.path = std::get<std::string>(path->data);
    if (const auto line = number_member(*value, "source_line")) error.source_line = U32(*line);
    if (const auto column = number_member(*value, "source_column")) error.source_column = U32(*column);
    if (const auto* details = member(*value, "details"); details && std::holds_alternative<Object>(details->data)) error.details = std::get<Object>(details->data);
    return Result<ScError>::success(std::move(error));
}

constexpr const char* kDeliveryStates[] = {"not_sent", "partially_sent", "sent_unacknowledged", "acknowledged", "outcome_unknown"};
constexpr const char* kValidity[] = {"known", "unknown", "stale"};
constexpr const char* kConnections[] = {"disconnected", "connecting", "connected", "closing", "error"};
constexpr const char* kServices[] = {"core", "plugin", "platform"};

const Object* object_of(const JsonValue* value) { return value ? std::get_if<Object>(&value->data) : nullptr; }
const Array* array_of(const JsonValue* value) { return value ? std::get_if<Array>(&value->data) : nullptr; }
JsonValue member_or_null(const JsonValue& value, const char* key) {
    const auto* found = member(value, key);
    return found ? *found : JsonValue();
}

/** TS `Result<JsonValue>`. */
Result<Result<JsonValue>> json_result_value(const JsonValue* value) {
    if (!value) return fail<Result<JsonValue>>(unsupported("missing result"));
    if (bool_member(*value, "ok")) return Result<Result<JsonValue>>::success(Result<JsonValue>::success(member_or_null(*value, "value")));
    auto error = error_value(member(*value, "error"));
    if (!error.ok) return fail<Result<JsonValue>>(error.error);
    return Result<Result<JsonValue>>::success(Result<JsonValue>::failure(std::move(error.value)));
}
JsonValue json_result_json(const Result<JsonValue>& result) { return result.ok ? success_json(result.value) : failure_json(result.error); }

DeliveryState delivery_value(const JsonValue& value, const char* key) {
    return enum_value<DeliveryState>(string_member(value, key), kDeliveryStates).value_or(DeliveryState::outcome_unknown);
}

Measurement measurement_value(const JsonValue& value) {
    Measurement out;
    if (const auto number = number_member(value, "value")) out.value = *number;
    out.unit = string_member(value, "unit");
    out.observed_at = std::uint64_t(number_or(value, "observed_at", 0));
    out.validity = enum_value<Measurement::Validity>(string_member(value, "validity"), kValidity).value_or(Measurement::Validity::unknown);
    return out;
}
std::optional<Measurement> optional_measurement(const JsonValue& value, const char* key) {
    const auto* found = member(value, key);
    if (!object_of(found)) return std::nullopt;
    return measurement_value(*found);
}
void measurement_map(const JsonValue& value, const char* key, std::map<std::string, Measurement>& out) {
    if (const auto* object = object_of(member(value, key))) {
        for (const auto& [name, item] : *object) out[name] = measurement_value(item);
    }
}
std::optional<std::string> optional_string(const JsonValue& value, const char* key) {
    const auto* found = member(value, key);
    if (!found) return std::nullopt;
    if (const auto* text = std::get_if<std::string>(&found->data)) return *text;
    return std::nullopt;
}

/** Inverse of detail::machine_json (TS MachineSnapshot); the runtime preflights the result. */
MachineSnapshot machine_snapshot_value(const JsonValue& value) {
    MachineSnapshot s;
    s.session_id = U32(number_or(value, "session_id", 0));
    s.connection_state = enum_value<MachineSnapshot::ConnectionState>(string_member(value, "connection_state"), kConnections).value_or(MachineSnapshot::ConnectionState::disconnected);
    s.machine_state = string_member(value, "machine_state", "unknown");
    s.timestamp = std::uint64_t(number_or(value, "timestamp", 0));
    if (const auto* raw = member(value, "status_observed_at")) {
        if (const auto* observed = std::get_if<double>(&raw->data);
            observed && detail::safe_integer(*observed) && *observed >= 0)
            s.status_observed_at = std::uint64_t(*observed);
    }
    if (const auto* caps = object_of(member(value, "capabilities"))) {
        for (const auto& [name, flag] : *caps) {
            if (const auto* b = std::get_if<bool>(&flag.data)) s.capabilities[name] = *b;
        }
    }
    if (const auto* records = array_of(member(value, "probe_history")); records && records->size() <= 80) {
        auto& history = s.probe_history.emplace();
        for (const auto& row : *records) {
            const auto id = [&](const char* key) {
                const auto n = number_or(row, key, -1);
                return detail::safe_integer(n) && n > 0 && n <= 4294967295. ? U32(n) : U32(0);
            };
            auto& h = history.emplace_back();
            h.routine = string_member(row, "routine");
            h.machine = string_member(row, "machine");
            h.session = id("session"); h.run = id("run"); h.epoch = id("epoch");
            h.configuration = id("configuration"); h.tool = id("tool"); h.calibration = id("calibration");
            h.system = id("system");
            const auto time = number_or(row, "timestamp", 0);
            if (detail::safe_integer(time) && time > 0) h.timestamp = std::uint64_t(time);
            h.report = string_member(row, "report");
            h.x = number_member(row, "x"); h.y = number_member(row, "y");
        }
    }
    if (const auto* progress = member(value, "probing")) {
        ProbeProgress update;
        update.routine = string_member(*progress, "routine");
        update.stage = string_member(*progress, "stage");
        update.review = string_member(*progress, "review");
        update.verified = bool_member(*progress, "verified");
        const auto run = number_or(*progress, "run", 0);
        const auto session = number_or(*progress, "session", 0);
        auto read = [&](const char* key, std::vector<double>& values, std::size_t limit) {
            const auto* list = array_of(member(*progress, key));
            if (!list || list->size() > limit) return false;
            for (const auto& entry : *list) {
                const auto* value = std::get_if<double>(&entry.data);
                if (!value) return false;
                values.push_back(*value);
            }
            return true;
        };
        if (detail::safe_integer(run) && run > 0 && run <= 4294967295. && session == s.session_id &&
            read("position", update.position, 3) && read("leg_start", update.leg_start, 3) && read("destination", update.destination, 3) &&
            read("contacts", update.contacts, 576) && read("scan_samples", update.scan_samples, 32)) {
            update.run = U32(run);
            update.session = s.session_id;
            s.probing = std::move(update);
        }
    }
    measurement_map(value, "axes", s.axes);
    measurement_map(value, "outputs", s.outputs);
    measurement_map(value, "temperatures", s.temperatures);
    measurement_map(value, "machine_axes", s.machine_axes);
    measurement_map(value, "work_axes", s.work_axes);
    measurement_map(value, "status_work_axes", s.status_work_axes);
    measurement_map(value, "status_machine_axes", s.status_machine_axes);
    if (const auto* axes = object_of(member(value, "configured_axes"))) {
        s.configured_axes.emplace();
        for (const auto& [letter, id] : *axes) {
            if (const auto* name = std::get_if<std::string>(&id.data)) s.configured_axes->emplace(letter, *name);
        }
    }
    if (const auto* limits = object_of(member(value, "configured_axis_limits"))) {
        for (const auto& [axis, item] : *limits) {
            s.configured_axis_limits.emplace(axis, AxisLimits{
                number_member(item, "min"), number_member(item, "max"), number_member(item, "max_feed_rate")});
        }
    }
    measurement_map(value, "targets", s.targets);
    for (const auto& [key, target] : {std::pair<const char*, std::map<std::string, std::string>*>{"homed", &s.homed}, {"endstops", &s.endstops}}) {
        if (const auto* object = object_of(member(value, key))) {
            for (const auto& [name, item] : *object) {
                if (const auto* text = std::get_if<std::string>(&item.data)) (*target)[name] = *text;
            }
        }
    }
    if (const auto* job = member(value, "job")) {
        s.job.state = string_member(*job, "state", "unknown");
        s.job.path = optional_string(*job, "path");
        s.job.reported_name = optional_string(*job, "reported_name");
        s.job.progress = optional_measurement(*job, "progress");
        s.job.total = optional_measurement(*job, "total");
        s.job.percent = optional_measurement(*job, "percent");
        s.job.elapsed_s = optional_measurement(*job, "elapsed_s");
        s.job.remaining_s = optional_measurement(*job, "remaining_s");
        s.job.layer = optional_measurement(*job, "layer");
        s.job.layer_count = optional_measurement(*job, "layer_count");
    }
    if (const auto* alarms = array_of(member(value, "alarms"))) {
        for (const auto& alarm : *alarms) s.alarms.push_back({string_member(alarm, "code"), string_member(alarm, "message")});
    }
    if (const auto* p = member(value, "interface_profile")) {
        auto& profile = s.interface_profile;
        profile.status = string_member(*p, "status", "unknown");
        profile.source = string_member(*p, "source");
        for (const auto& [key, flag] : {std::pair<const char*, bool*>{"printer", &profile.printer}, {"cnc", &profile.cnc}, {"laser", &profile.laser},
                                        {"plotter", &profile.plotter}, {"lathe", &profile.lathe}, {"extruder", &profile.extruder}, {"heated_bed", &profile.heated_bed},
                                        {"spindle", &profile.spindle}, {"probe", &profile.probe}, {"fan", &profile.fan}}) {
            *flag = bool_member(*p, key);
        }
        for (const auto& [key, text] : {std::pair<const char*, std::string*>{"hotend_output", &profile.hotend_output}, {"bed_output", &profile.bed_output},
                                        {"fan_output", &profile.fan_output}, {"spindle_output", &profile.spindle_output}, {"hotend_unit", &profile.hotend_unit},
                                        {"bed_unit", &profile.bed_unit}, {"fan_unit", &profile.fan_unit}, {"spindle_unit", &profile.spindle_unit}}) {
            *text = string_member(*p, key);
        }
        if (const auto* fans = array_of(member(*p, "fan_outputs"))) {
            std::vector<FanOutput> outputs;
            outputs.reserve(fans->size());
            for (const auto& fan : *fans) outputs.push_back({string_member(fan, "id"), string_member(fan, "unit")});
            profile.fan_outputs = std::move(outputs);
        }
        if (const auto* devices = array_of(member(*p, "devices"))) {
            std::vector<DeviceEntry> entries;
            entries.reserve(devices->size());
            for (const auto& d : *devices) {
                DeviceEntry entry{string_member(d, "kind"), string_member(d, "id"), string_member(d, "label"), string_member(d, "unit"), string_member(d, "role"), {}, bool_member(d, "controllable")};
                if (const auto* tool = member(d, "tool"))
                    if (const auto* number = std::get_if<double>(&tool->data)) entry.tool = static_cast<std::uint32_t>(*number);
                entries.push_back(std::move(entry));
            }
            profile.devices = std::move(entries);
        }
        for (const auto& [key, count] : {std::pair<const char*, std::uint32_t*>{"tool_count", &profile.tool_count}, {"unmapped_count", &profile.unmapped_count}})
            if (const auto* raw = member(*p, key))
                if (const auto* number = std::get_if<double>(&raw->data)) *count = static_cast<std::uint32_t>(*number);
    }
    if (const auto* listing = member(value, "job_listing")) {
        MachineJobListing out;
        out.complete = bool_member(*listing, "complete");
        if (member(*listing, "prefix")) out.prefix = string_member(*listing, "prefix");
        if (const auto* entries = array_of(member(*listing, "entries"))) {
            for (const auto& entry : *entries) out.entries.push_back({string_member(entry, "path"), string_member(entry, "kind", "unknown"), bool_member(entry, "selectable"), string_member(entry, "bytes")});
        }
        s.job_listing = std::move(out);
    } else {
        s.job_listing.reset();
    }
    if (const auto* group = member(value, "overrides")) s.overrides = MachineOverrides{optional_measurement(*group, "feed"), optional_measurement(*group, "speed"), optional_measurement(*group, "flow")};
    if (const auto* group = member(value, "spindle")) s.spindle = MachineSpindle{optional_measurement(*group, "speed")};
    if (const auto* group = member(value, "laser")) s.laser = MachineLaser{optional_measurement(*group, "power")};
    s.tool = optional_measurement(value, "tool");
    s.work_offset = optional_measurement(value, "work_offset");
    s.probe = optional_string(value, "probe");
    s.door = optional_string(value, "door");
    s.coolant = optional_string(value, "coolant");
    s.light = optional_string(value, "light");
    if (const auto* sd = member(value, "sd_present")) {
        if (const auto* b = std::get_if<bool>(&sd->data)) s.sd_present = std::optional<bool>(*b);
        else s.sd_present = std::optional<bool>();
    }
    if (const auto* group = member(value, "power")) s.power = MachinePower{string_member(*group, "state", "unknown"), optional_measurement(*group, "voltage"), optional_measurement(*group, "current")};
    if (const auto* group = member(value, "network")) {
        MachineNetwork network;
        if (const auto* connected = member(*group, "connected"); connected && std::holds_alternative<bool>(connected->data)) network.connected = std::get<bool>(connected->data);
        network.ssid = optional_string(*group, "ssid");
        network.ip = optional_string(*group, "ip");
        network.rssi = optional_measurement(*group, "rssi");
        s.network = std::move(network);
    }
    if (const auto* fans = array_of(member(value, "fans"))) {
        std::vector<MachineFan> out;
        for (const auto& fan : *fans) {
            const auto* percent = member(fan, "percent");
            out.push_back({string_member(fan, "id"), percent ? measurement_value(*percent) : Measurement{}, optional_measurement(fan, "rpm")});
        }
        s.fans = std::move(out);
    }
    return s;
}

/**
 * A TS normalized Action back to its authored form, so the native decoder (the single validator) can decode it:
 * `value_expr` becomes `value: {expr}` and machine intent `expressions` move back into their fields.
 */
JsonValue authored_action(const JsonValue& normalized) {
    const auto* object = object_of(&normalized);
    if (!object) return normalized;
    Object out = *object;
    if (const auto found = out.find("value_expr"); found != out.end()) {
        out["value"] = Object{{"expr", found->second}};
        out.erase("value_expr");
    }
    if (const auto found = out.find("expressions"); found != out.end()) {
        if (const auto* expressions = std::get_if<Object>(&found->second.data); expressions && out.count("intent")) {
            if (auto* intent = std::get_if<Object>(&out["intent"].data)) {
                for (const auto& [field, text] : *expressions) (*intent)[field] = Object{{"expr", text}};
            }
        }
        out.erase("expressions");
    }
    if (const auto found = out.find("then"); found != out.end()) {
        if (const auto* then = std::get_if<Array>(&found->second.data)) {
            Array authored;
            for (const auto& item : *then) authored.push_back(authored_action(item));
            found->second = std::move(authored);
        }
    }
    return out;
}

Result<Action> action_value(const JsonValue* value, const Limits& limits) {
    const JsonValue list = Array{authored_action(value ? *value : JsonValue())};
    auto decoded = detail::decode_actions(&list, limits);
    if (!decoded.ok) return fail<Action>(decoded.error);
    if (decoded.value.size() != 1) return fail<Action>(unsupported("action"));
    return Result<Action>::success(std::move(decoded.value.front()));
}

JsonValue origin_json(const Origin& origin) {
    Object out{{"service", enum_name(origin.service, kServices)}, {"session_id", double(origin.session_id)}};
    if (origin.screen_instance_id) out["screen_instance_id"] = double(*origin.screen_instance_id);
    put_optional(out, "node_id", origin.node_id);
    put_optional(out, "plugin_id", origin.plugin_id);
    return out;
}

JsonValue tone_json(const Tone& tone) { return Object{{"frequency_hz", tone.frequency_hz}, {"duration_ms", tone.duration_ms}}; }

JsonValue customization_json(const ScreenCustomization& customization) {
    Object change{{"kind", customization.change.kind == ScreenCustomization::Kind::increment ? "increment" : "reorder"}};
    if (customization.change.kind == ScreenCustomization::Kind::increment) change["step"] = customization.change.step;
    else {
        Array ids;
        for (const auto& id : customization.change.ids) ids.emplace_back(id);
        change["ids"] = std::move(ids);
    }
    Object out{{"screen_id", customization.screen_id}, {"node_id", customization.node_id}, {"change", std::move(change)}};
    if (customization.variant) out["variant"] = double(*customization.variant);
    return out;
}

JsonValue plugin_request_json(const PluginRequest& request) {
    return std::visit([](const auto& item) -> JsonValue {
        using T = std::decay_t<decltype(item)>;
        if constexpr (std::is_same_v<T, PluginLoad>) {
            Array permissions;
            for (const auto& permission : item.permissions) permissions.emplace_back(permission);
            Object out{{"kind", "load"}, {"plugin_id", item.plugin_id}, {"asset", Object{{"interface_id", item.asset.interface_id}, {"path", item.asset.path}}},
                       {"permissions", std::move(permissions)}};
            if (!item.declared_limits.empty()) {
                Object limits;
                for (const auto& [name, value] : item.declared_limits) limits[name] = value;
                out["declared_limits"] = std::move(limits);
            }
            put_optional(out, "manifest_digest", item.manifest_digest);
            if (item.byte_length) out["byte_length"] = double(*item.byte_length);
            put_optional(out, "package_id", item.package_id);
            if (item.trusted) out["trusted"] = *item.trusted;
            put_optional(out, "delivery_mode", item.delivery_mode);
            return out;
        } else if constexpr (std::is_same_v<T, PluginStart>) {
            Object out{{"kind", "start"}, {"plugin_id", item.plugin_id}, {"entry", item.entry}};
            if (item.payload) out["payload"] = *item.payload;
            return out;
        } else if constexpr (std::is_same_v<T, PluginInput>) {
            Object out{{"kind", "event"}, {"session_id", double(item.session_id)}};
            if (const auto* json = std::get_if<JsonValue>(&item.event)) out["event"] = *json;
            else out["event"] = input_event_json(std::get<InputEvent>(item.event));
            if (item.scene_revision) out["scene_revision"] = double(*item.scene_revision);
            return out;
        } else if constexpr (std::is_same_v<T, PluginStop>) {
            return Object{{"kind", "stop"}, {"plugin_id", item.plugin_id}};
        } else if constexpr (std::is_same_v<T, PluginUnload>) {
            return Object{{"kind", "unload"}, {"plugin_id", item.plugin_id}};
        } else {
            Object out{{"kind", "host_response"}, {"key", request_key_json(item.key)}, {"result", json_result_json(item.result)}};
            if (item.bytes) out["bytes"] = bytes_json(*item.bytes);
            if (item.integrity_verified) out["integrity_verified"] = *item.integrity_verified;
            if (item.trusted) out["trusted"] = *item.trusted;
            put_optional(out, "package_id", item.package_id);
            put_optional(out, "delivery_mode", item.delivery_mode);
            if (item.delivery_state) out["delivery_state"] = enum_name(*item.delivery_state, kDeliveryStates);
            return out;
        }
    }, request);
}


JsonValue input_event_json(const InputEvent& event) {
    using K = InputEvent::Kind;
    Object out{{"kind", enum_name(event.kind, kInputKinds)}, {"source", enum_name(event.source, kInputSources)}, {"timestamp", double(event.timestamp)}, {"repeat", event.repeat}};
    switch (event.kind) {
    case K::pointer_down: case K::pointer_move: case K::pointer_up: case K::pointer_cancel:
        out.insert({{"id", double(event.id)}, {"x", event.x}, {"y", event.y}});
        break;
    case K::focus_move: out["direction"] = enum_name(event.direction, kDirections); break;
    case K::select_item: out.insert({{"node_id", event.node_id}, {"item_key", event.item_key}}); break;
    case K::scroll: out.insert({{"node_id", event.node_id}, {"dx", event.dx}, {"dy", event.dy}}); break;
    case K::focus: out["node_id"] = event.node_id; break;
    case K::adjust: out["delta"] = event.delta; break;
    case K::key: {
        Array modifiers;
        for (const auto& modifier : event.modifiers) modifiers.emplace_back(modifier);
        out.insert({{"key", event.key}, {"pressed", event.pressed}, {"modifiers", std::move(modifiers)}});
        break;
    }
    case K::text: case K::composition_update: case K::composition_end:
        out["text"] = event.text;
        if (event.edit_mode == InputEvent::EditMode::replace) out["edit_mode"] = "replace";
        break;
    case K::joystick: out.insert({{"x", event.x}, {"y", event.y}, {"pressed", event.pressed}}); break;
    default: break;
    }
    return out;
}


JsonValue dialog_json(const DialogDefinition& dialog) {
    Array choices;
    for (const auto& choice : dialog.choices) choices.emplace_back(Object{{"id", choice.id}, {"label", choice.label}});
    Object out{{"id", dialog.id}, {"text", dialog.text}, {"cancelable", dialog.cancelable}, {"choices", std::move(choices)}};
    if (dialog.input) {
        Object input{{"kind", dialog.input->kind == DialogInput::Kind::text ? "text" : "number"}};
        if (dialog.input->max_length) input["max_length"] = double(*dialog.input->max_length);
        put_optional(input, "min", dialog.input->min);
        put_optional(input, "max", dialog.input->max);
        out["input"] = std::move(input);
    }
    return out;
}

}

JsonValue request_key_json(const RequestKey& key) { return Object{{"session_id", double(key.session_id)}, {"request_id", double(key.request_id)}}; }

RequestKey request_key_value(const JsonValue* value) {
    if (!value) return {};
    return RequestKey{U32(number_or(*value, "session_id", 0)), U32(number_or(*value, "request_id", 0))};
}

Result<Viewport> viewport_value(const JsonValue& value) {
    Viewport viewport;
    viewport.width = number_or(value, "width", 0);
    viewport.height = number_or(value, "height", 0);
    viewport.scale = number_or(value, "scale", 1);
    viewport.density = number_or(value, "density", 1);
    viewport.pixels_per_mm = number_or(value, "pixels_per_mm", 0);
    viewport.shape = string_member(value, "shape") == "round" ? Viewport::Shape::round : Viewport::Shape::rect;
    viewport.orientation = string_member(value, "orientation") == "landscape" ? Viewport::Orientation::landscape : Viewport::Orientation::portrait;
    if (const auto* insets = member(value, "safe_insets")) {
        viewport.safe_insets = Insets{number_or(*insets, "top", 0), number_or(*insets, "right", 0), number_or(*insets, "bottom", 0), number_or(*insets, "left", 0)};
    }
    if (const auto* round = member(value, "round_layout")) {
        const auto kind = string_member(*round, "kind");
        if (kind == "safe_square") viewport.round_layout = Viewport::RoundLayout::safe_square;
        else if (kind == "chord") viewport.round_layout = Viewport::RoundLayout::chord;
        else if (kind == "fractal") {
            const auto depth = number_member(*round, "depth");
            if (!depth || *depth < 1 || *depth > 4 || std::floor(*depth) != *depth) return fail<Viewport>(sc_error("invalid_config", "Fractal round layout depth must be 1 to 4"));
            viewport.round_layout = Viewport::RoundLayout::fractal;
            viewport.round_depth = std::uint8_t(*depth);
        } else return fail<Viewport>(unsupported("round_layout " + kind));
    }
    return Result<Viewport>::success(viewport);
}

JsonValue viewport_json(const Viewport& viewport) {
    // round_layout is emitted for safe_square and fractal; chord is the absent default.
    Object out{{"width", viewport.width}, {"height", viewport.height}, {"scale", viewport.scale}, {"shape", viewport.shape == Viewport::Shape::round ? "round" : "rect"},
               {"safe_insets", insets_json(viewport.safe_insets)}, {"density", viewport.density},
               {"orientation", viewport.orientation == Viewport::Orientation::landscape ? "landscape" : "portrait"}};
    if (viewport.pixels_per_mm > 0) out["pixels_per_mm"] = viewport.pixels_per_mm;
    if (viewport.round_layout == Viewport::RoundLayout::safe_square) out["round_layout"] = Object{{"kind", "safe_square"}};
    if (viewport.round_layout == Viewport::RoundLayout::fractal) out["round_layout"] = Object{{"kind", "fractal"}, {"depth", double(viewport.round_depth)}};
    return out;
}

Result<InputEvent> input_event_value(const JsonValue& value) {
    InputEvent event;
    const auto kind = enum_value<InputEvent::Kind>(string_member(value, "kind"), kInputKinds);
    if (!kind) return fail<InputEvent>(unsupported("input kind " + string_member(value, "kind")));
    event.kind = *kind;
    event.source = enum_value<InputEvent::Source>(string_member(value, "source"), kInputSources).value_or(InputEvent::Source::platform);
    event.timestamp = std::uint64_t(number_or(value, "timestamp", 0));
    event.repeat = bool_member(value, "repeat");
    event.id = I32(number_or(value, "id", 0));
    event.x = number_or(value, "x", 0);
    event.y = number_or(value, "y", 0);
    event.delta = number_or(value, "delta", 0);
    event.key = string_member(value, "key");
    event.text = string_member(value, "text");
    event.pressed = bool_member(value, "pressed");
    if (const auto* modifiers = member(value, "modifiers"); modifiers && std::holds_alternative<Array>(modifiers->data)) {
        for (const auto& modifier : std::get<Array>(modifiers->data)) {
            if (const auto* text = std::get_if<std::string>(&modifier.data)) event.modifiers.push_back(*text);
        }
    }
    event.edit_mode = string_member(value, "edit_mode") == "replace" ? InputEvent::EditMode::replace : InputEvent::EditMode::append;
    event.node_id = string_member(value, "node_id");
    event.item_key = string_member(value, "item_key");
    event.dx = number_or(value, "dx", 0);
    event.dy = number_or(value, "dy", 0);
    if (event.kind == InputEvent::Kind::focus_move) {
        const auto direction = enum_value<InputEvent::Direction>(string_member(value, "direction"), kDirections);
        if (!direction) return fail<InputEvent>(sc_error("invalid_input", "Unknown focus direction"));
        event.direction = *direction;
    }
    return Result<InputEvent>::success(std::move(event));
}

static std::shared_ptr<const AdaptiveScreenPackReply> adaptive_pack_reply(const JsonValue& value, const Limits& limits) {
    const auto* data = member(value, "bytes");
    const auto* registry = member(value, "registry_sha256");
    const auto* raw_dependencies = member(value, "dependencies");
    const auto* dependencies = raw_dependencies ? std::get_if<Object>(&raw_dependencies->data) : nullptr;
    if (!data || !registry || !dependencies || dependencies->size() > limits.max_nodes) return {};
    AdaptiveScreenPackReply reply;
    reply.bytes = bytes_value(*data);
    reply.admission.source_path = string_member(value, "source_path");
    reply.admission.expected_pack_sha256 = string_member(value, "expected_pack_sha256");
    const auto registry_bytes = bytes_value(*registry);
    if (reply.bytes.empty() || reply.bytes.size() > limits.max_document_bytes ||
        registry_bytes.size() != reply.admission.registry_sha256.size()) return {};
    std::copy(registry_bytes.begin(), registry_bytes.end(), reply.admission.registry_sha256.begin());
    for (const auto& [path, raw] : *dependencies) {
        const auto* raw_digest = member(raw, "sha256");
        const auto size = number_or(raw, "size", -1);
        if (!raw_digest || !(size >= 0 && size <= limits.max_document_bytes && std::floor(size) == size)) return {};
        const auto digest = bytes_value(*raw_digest);
        PackStamp stamp;
        if (digest.size() != stamp.sha256.size()) return {};
        stamp.size = std::uint64_t(size);
        std::copy(digest.begin(), digest.end(), stamp.sha256.begin());
        reply.admission.dependencies.emplace(path, stamp);
    }
    return std::make_shared<const AdaptiveScreenPackReply>(std::move(reply));
}

Result<CoreEvent> core_event_value(const JsonValue& value, const Limits& limits, const ComponentRegistry* registry) {
    CoreEvent event;
    event.now_ms = std::uint64_t(number_or(value, "now_ms", 0));
    const auto kind = string_member(value, "kind");
    if (kind == "start") {
        CoreStart start{string_member(value, "interface_id"), string_member(value, "entry_screen"), {}};
        if (const auto* frame = member(value, "frame")) if (const auto* path = std::get_if<std::string>(&frame->data)) start.frame = *path;
        event.data = std::move(start);
    } else if (kind == "navigate") {
        CoreNavigate navigate{string_member(value, "target"), string_member(value, "mode") == "replace" ? Action::NavigationMode::replace : Action::NavigationMode::push};
        if (const auto* key = member(value, "key")) navigate.key = request_key_value(key);
        event.data = std::move(navigate);
    } else if (kind == "reload_edited_screen") {
        event.data = CoreReloadEditedScreen{U32(number_or(value, "session_id", 0)), U32(number_or(value, "screen_instance_id", 0)), {}};
    } else if (kind == "content_loaded") {
        const auto* bytes = member(value, "bytes");
        ContentLoaded loaded{request_key_value(member(value, "key")), string_member(value, "path"), bytes ? bytes_value(*bytes) : Bytes{}};
        if (const auto* pack = member(value, "adaptive_pack")) loaded.adaptive_pack = adaptive_pack_reply(*pack, limits);
        event.data = std::move(loaded);
    } else if (kind == "content_failed") {
        auto error = error_value(member(value, "error"));
        if (!error.ok) return fail<CoreEvent>(error.error);
        event.data = ContentFailed{request_key_value(member(value, "key")), std::move(error.value)};
    } else if (kind == "input") {
        const auto* input = member(value, "event");
        auto decoded = input_event_value(input ? *input : JsonValue());
        if (!decoded.ok) return fail<CoreEvent>(decoded.error);
        event.data = CoreInput{std::move(decoded.value)};
    } else if (kind == "viewport_changed") {
        const auto* viewport = member(value, "viewport");
        auto decoded = viewport_value(viewport ? *viewport : JsonValue());
        if (!decoded.ok) return fail<CoreEvent>(decoded.error);
        event.data = ViewportChanged{decoded.value};
    } else if (kind == "theme_changed") {
        const auto* tokens = member(value, "tokens");
        auto decoded = detail::validate_theme(tokens ? *tokens : JsonValue(), limits);
        if (!decoded.ok) {
            if (!decoded.error.path || decoded.error.path->empty()) decoded.error.path = "theme";
            return fail<CoreEvent>(decoded.error);
        }
        event.data = ThemeChanged{std::move(decoded.value)};
    } else if (kind == "controls_changed") {
        const auto scheme = enum_value<ControlScheme>(string_member(value, "scheme"), kControlSchemes);
        if (!scheme) return fail<CoreEvent>(sc_error("invalid_config", "Unknown control scheme"));
        event.data = ControlsChanged{*scheme};
    } else if (kind == "input_availability_changed") {
        const auto* touch = member(value, "touch");
        const auto* keyboard = member(value, "keyboard");
        const auto* touch_value = touch ? std::get_if<bool>(&touch->data) : nullptr;
        const auto* keyboard_value = keyboard ? std::get_if<bool>(&keyboard->data) : nullptr;
        if (!touch_value || !keyboard_value)
            return fail<CoreEvent>(sc_error("invalid_config", "Input availability must contain booleans"));
        event.data = InputAvailabilityChanged{*touch_value, *keyboard_value};
    } else if (kind == "measurements_changed") {
        event.data = MeasurementsChanged{std::uint64_t(number_or(value, "generation", 0))};
    } else if (kind == "host_root_changed") {
        HostRootChanged changed{string_member(value, "root"), member(value, "value") ? *member(value, "value") : JsonValue()};
        if (const auto* rejected = member(value, "rejected"); rejected && std::holds_alternative<Array>(rejected->data)) {
            for (const auto& item : std::get<Array>(rejected->data)) changed.rejected.push_back({string_member(item, "key"), string_member(item, "message")});
        }
        event.data = std::move(changed);
    } else if (kind == "machine_snapshot") {
        const auto* snapshot = member(value, "snapshot");
        event.data = CoreMachineSnapshot{machine_snapshot_value(snapshot ? *snapshot : JsonValue())};
    } else if (kind == "machine_completed") {
        auto result = json_result_value(member(value, "result"));
        if (!result.ok) return fail<CoreEvent>(result.error);
        event.data = CoreMachineCompleted{request_key_value(member(value, "key")), std::move(result.value), delivery_value(value, "delivery_state")};
    } else if (kind == "screen_edit_completed") {
        const auto* result = member(value, "result");
        CoreScreenEditCompleted completed{request_key_value(member(value, "key"))};
        if (result && bool_member(*result, "ok")) {
            const JsonValue commit = member_or_null(*result, "value");
            const auto* bytes = member(commit, "bytes");
            completed.result = Result<ScreenEditCommit>::success(ScreenEditCommit{string_member(commit, "interface_id"), string_member(commit, "path"),
                                                                                    bytes ? bytes_value(*bytes) : Bytes{}, bool_member(commit, "changed")});
        } else {
            auto error = error_value(result ? member(*result, "error") : nullptr);
            if (!error.ok) return fail<CoreEvent>(error.error);
            completed.result = Result<ScreenEditCommit>::failure(std::move(error.value));
        }
        event.data = std::move(completed);
    } else if (kind == "plugin_scene") {
        // The wrapper sends what the scene was decoded from (`screen_source`: {value} or {bytes, path}) when it knows
        // it; otherwise the definition itself.
        const auto* source = member(value, "screen_source");
        const auto* bytes = source ? member(*source, "bytes") : nullptr;
        const auto* authored = source ? member(*source, "value") : member(value, "screen");
        auto screen = bytes ? decode_screen(bytes_value(*bytes), limits, string_member(*source, "path"), registry)
                            : decode_screen_value(authored ? *authored : JsonValue(), limits, registry);
        if (!screen.ok) return fail<CoreEvent>(screen.error);
        PluginScene scene{U32(number_or(value, "session_id", 0)), std::move(screen.value)};
        if (const auto* key = member(value, "key")) scene.key = request_key_value(key);
        if (const auto revision = number_member(value, "scene_revision")) scene.scene_revision = std::uint64_t(*revision);
        event.data = std::move(scene);
    } else if (kind == "plugin_finished" || kind == "sound_completed") {
        auto result = json_result_value(member(value, "result"));
        if (!result.ok) return fail<CoreEvent>(result.error);
        const auto key = request_key_value(member(value, "key"));
        if (kind == "plugin_finished") event.data = PluginFinished{key, std::move(result.value)};
        else event.data = SoundCompleted{key, std::move(result.value)};
    } else if (kind == "plugin_action") {
        auto action = action_value(member(value, "action"), limits);
        if (!action.ok) return fail<CoreEvent>(action.error);
        event.data = CorePluginAction{request_key_value(member(value, "key")), U32(number_or(value, "plugin_session_id", 0)), std::move(action.value)};
    } else if (kind == "plugin_state_request") {
        CorePluginStateRequest request{request_key_value(member(value, "key")), U32(number_or(value, "plugin_session_id", 0)),
                                       string_member(value, "operation") == "set" ? PluginStateRequest::Operation::set : PluginStateRequest::Operation::get,
                                       string_member(value, "state_key")};
        if (const auto* state = member(value, "value")) request.value = *state;
        event.data = std::move(request);
    } else if (kind == "plugin_scope_retired") {
        event.data = PluginScopeRetired{U32(number_or(value, "plugin_session_id", 0)), string_member(value, "reason")};
    } else if (kind == "dialog_failed") {
        auto error = error_value(member(value, "error"));
        if (!error.ok) return fail<CoreEvent>(error.error);
        event.data = DialogFailed{request_key_value(member(value, "key")), string_member(value, "dialog_id"), std::move(error.value)};
    } else if (kind == "dialog_result") {
        event.data = DialogResult{request_key_value(member(value, "key")), string_member(value, "dialog_id"), member_or_null(value, "result")};
    } else if (kind == "gesture_action") {
        auto action = decode_gesture_action(member_or_null(value, "action"));
        if (!action.ok) return fail<CoreEvent>(action.error);
        CoreGesture gesture{std::move(action.value), std::nullopt, std::nullopt};
        if (const auto* configuration = member(value, "configuration")) {
            auto decoded = decode_gesture_configuration(*configuration);
            if (!decoded.ok) return fail<CoreEvent>(decoded.error);
            gesture.configuration = std::move(decoded.value);
        }
        if (const auto* favorites = member(value, "favorites")) {
            auto decoded = decode_favorite_configuration(*favorites);
            if (!decoded.ok) return fail<CoreEvent>(decoded.error);
            gesture.favorites = std::move(decoded.value);
        }
        event.data = std::move(gesture);
    } else if (kind == "tick") {
        event.data = Tick{};
    } else if (kind == "shutdown") {
        event.data = Shutdown{};
    } else {
        return fail<CoreEvent>(unsupported("core event " + kind));
    }
    return Result<CoreEvent>::success(std::move(event));
}

Result<JsonValue> core_effect_json(const CoreEffect& effect) {
    if (const auto* read = std::get_if<ReadContent>(&effect)) {
        Object request{{"kind", "read_content"}, {"key", request_key_json(read->key)}, {"path", read->path},
                       {"max_bytes", double(read->max_bytes)}, {"interface_id", read->interface_id}};
        if (read->screen_arguments) {
            Object arguments;
            for (const auto& [name, value] : *read->screen_arguments) arguments.emplace(name, value);
            request.emplace("screen_arguments", std::move(arguments));
        }
        put_optional(request, "cached_screen_source_sha256", read->cached_screen_source_sha256);
        return Result<JsonValue>::success(std::move(request));
    }
    if (const auto* render = std::get_if<Render>(&effect)) return Result<JsonValue>::success(Object{{"kind", "render"}, {"frame", render_frame_json(render->frame())}});
    if (const auto* diagnostic = std::get_if<Diagnostic>(&effect)) return Result<JsonValue>::success(Object{{"kind", "diagnostic"}, {"error", error_json(diagnostic->error)}});
    if (const auto* cancel = std::get_if<Cancel>(&effect)) return Result<JsonValue>::success(Object{{"kind", "cancel"}, {"key", request_key_json(cancel->key)}});
    if (const auto* write = std::get_if<SettingWrite>(&effect)) return Result<JsonValue>::success(Object{{"kind", "setting_write"}, {"key", write->key}, {"value", write->value}});
    if (const auto* edit = std::get_if<ScreenEdit>(&effect)) {
        return Result<JsonValue>::success(Object{{"kind", "screen_edit"}, {"key", request_key_json(edit->key)}, {"base_interface_id", edit->base_interface_id}, {"path", edit->path},
                                                 {"customization", customization_json(edit->customization)}});
    }
    if (const auto* edit = std::get_if<OpenScreenAiEditor>(&effect)) {
        return Result<JsonValue>::success(Object{{"kind", "open_screen_ai_editor"}, {"session_id", double(edit->session_id)},
            {"screen_instance_id", double(edit->screen_instance_id)}, {"interface_id", edit->interface_id},
            {"path", edit->path}, {"content_sha256", edit->content_sha256}, {"parameters", edit->parameters}});
    }
    if (const auto* machine = std::get_if<MachineRequestEffect>(&effect)) {
        Object request{{"kind", "machine_request"}, {"key", request_key_json(machine->key)},
                       {"intent", detail::machine_intent_json(machine->intent)}, {"origin", origin_json(machine->origin)}};
        if (machine->direct_activation) request.emplace("direct_activation", true);
        return Result<JsonValue>::success(std::move(request));
    }
    if (const auto* plugin = std::get_if<CorePluginRequest>(&effect)) {
        return Result<JsonValue>::success(Object{{"kind", "plugin_request"}, {"key", request_key_json(plugin->key)}, {"request", plugin_request_json(plugin->request)}});
    }
    if (const auto* sound = std::get_if<SoundRequest>(&effect)) {
        Object request{{"interface_id", sound->interface_id}};
        put_optional(request, "asset", sound->asset);
        if (sound->tone) request["tone"] = tone_json(*sound->tone);
        return Result<JsonValue>::success(Object{{"kind", "sound_request"}, {"key", request_key_json(sound->key)}, {"request", std::move(request)}});
    }
    if (const auto* dialog = std::get_if<PlatformDialog>(&effect)) {
        return Result<JsonValue>::success(Object{{"kind", "platform_dialog"}, {"key", request_key_json(dialog->key)}, {"dialog", dialog_json(dialog->dialog)}});
    }
    if (const auto* completed = std::get_if<RequestCompleted>(&effect)) {
        return Result<JsonValue>::success(Object{{"kind", "request_completed"}, {"key", request_key_json(completed->key)}, {"result", json_result_json(completed->result)}});
    }
    if (const auto* input = std::get_if<CorePluginInput>(&effect)) {
        return Result<JsonValue>::success(Object{{"kind", "plugin_input"}, {"plugin_session_id", double(input->plugin_session_id)},
                                                 {"scene_revision", double(input->scene_revision)}, {"event", input_event_json(input->event)}});
    }
    return fail<JsonValue>(unsupported("core effect variant " + std::to_string(effect.index())));
}

JsonValue runtime_snapshot_json(const RuntimeSnapshot& snapshot) {
    Object out{{"session_id", double(snapshot.session_id)}, {"revision", double(snapshot.revision)}, {"stack_depth", double(snapshot.stack_depth)},
               {"lifecycle", enum_name(snapshot.lifecycle, kLifecycles)}, {"shutdown", snapshot.shutdown}, {"pending_count", double(snapshot.pending_count)}};
    put_optional(out, "interface_id", snapshot.interface_id);
    put_optional(out, "screen_id", snapshot.screen_id);
    put_optional(out, "screen_path", snapshot.screen_path);
    put_optional(out, "screen_source_sha256", snapshot.screen_source_sha256);
    if (snapshot.screen_instance_id) out["screen_instance_id"] = double(*snapshot.screen_instance_id);
    put_optional(out, "focus_id", snapshot.focus_id);
    if (snapshot.last_error) out["last_error"] = error_json(*snapshot.last_error);
    if (snapshot.next_deadline_ms) out["next_deadline_ms"] = double(*snapshot.next_deadline_ms);
    return out;
}
/** Decodes a TS ScError object (public form of the decoder used by the runtime events). */
Result<ScError> sc_error_value(const JsonValue* value) { return error_value(value); }
}
