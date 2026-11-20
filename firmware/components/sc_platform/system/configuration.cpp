#include "sc_platform/configuration.hpp"
#include <cmath>
#include <set>
#include <smoothie_control/core.hpp>
namespace smoothie_control::platform {
namespace {
using Object = JsonValue::Object;
const JsonValue *field(const Object &o, const char *key) {
    auto i = o.find(key);
    return i == o.end() ? nullptr : &i->second;
}
const Object *object(const JsonValue *v) {
    return v ? std::get_if<Object>(&v->data) : nullptr;
}
Status keys(const Object &o, std::initializer_list<const char *> allowed) {
    for (const auto &p : o) {
        bool found = false;
        for (auto key : allowed)
            if (p.first == key) {
                found = true;
                break;
            }
        if (!found)
            return Status::failure("configuration_unknown_field", p.first);
    }
    return {};
}
Status boolean(const Object &o, const char *key, bool &out) {
    auto v = field(o, key);
    if (!v)
        return {};
    auto p = std::get_if<bool>(&v->data);
    if (!p)
        return Status::failure("configuration_invalid", key);
    out = *p;
    return {};
}
Status number(const Object &o, const char *key, double &out, double lo, double hi, bool required = false) {
    auto v = field(o, key);
    if (!v)
        return required ? Status::failure("configuration_missing", key) : Status{};
    auto p = std::get_if<double>(&v->data);
    if (!p || !std::isfinite(*p) || *p < lo || *p > hi)
        return Status::failure("configuration_invalid", key);
    out = *p;
    return {};
}
Status integer(const Object &o, const char *key, int &out, int lo, int hi, bool required = false) {
    double d = out;
    auto s = number(o, key, d, lo, hi, required);
    if (!s.ok())
        return s;
    if (std::floor(d) != d)
        return Status::failure("configuration_invalid", key);
    out = int(d);
    return {};
}
Status text(const Object &o, const char *key, std::string &out, size_t max, bool required = false) {
    auto v = field(o, key);
    if (!v)
        return required ? Status::failure("configuration_missing", key) : Status{};
    auto p = std::get_if<std::string>(&v->data);
    if (!p || p->size() > max || p->find('\0') != std::string::npos)
        return Status::failure("configuration_invalid", key);
    out = *p;
    return {};
}
Result<HostConfiguration> bad(const Status &s) {
    return Result<HostConfiguration>::failure(sc_error(s.code, s.message));
}
Status mapping(const Object &o, const char *key, std::map<std::string, std::string> &out) {
    auto v = field(o, key);
    if (!v)
        return {};
    auto m = object(v);
    if (!m || m->size() > 16)
        return Status::failure("configuration_invalid", key);
    for (const auto &p : *m) {
        auto t = std::get_if<std::string>(&p.second.data);
        if (p.first.empty() || p.first.size() > 32 || !t || t->empty() || t->size() > 32)
            return Status::failure("configuration_invalid", key);
        out[p.first] = *t;
    }
    return {};
}
} // namespace
Result<HostConfiguration> decode_host_configuration(const Bytes &bytes) {
    Limits limits;
    limits.max_document_bytes = 16384;
    limits.max_nodes = 256;
    limits.max_depth = 8;
    limits.max_string_bytes = 1024;
    auto parsed = read_restricted_yaml(bytes, limits, "host_configuration");
    if (!parsed.ok)
        return Result<HostConfiguration>::failure(parsed.error);
    auto root = object(&parsed.value);
    if (!root)
        return bad({"configuration_invalid", "Host settings must be a mapping"});
    auto s =
        keys(*root, {"version", "serial_electrically_confirmed", "allow_machine", "allow_mutations", "allow_console",
                     "machine", "buttons", "encoder", "joystick", "touch", "sound", "allow_cooperative_trusted_plugins",
                     "trusted_plugins", "power", "density", "theme_override"});
    if (!s.ok())
        return bad(s);
    HostConfiguration c;
    c.machine.id = "unconfigured";
    int version = 0;
    s = integer(*root, "version", version, 1, 2147483647, true);
    if (!s.ok())
        return bad(s);
    if (version != 1)
        return bad({"settings_future_version", "Unsupported host configuration version preserved"});
    for (auto entry :
         {std::pair<const char *, bool *>{"serial_electrically_confirmed", &c.serial_electrically_confirmed},
          {"allow_machine", &c.allow_machine},
          {"allow_mutations", &c.allow_mutations},
          {"allow_console", &c.allow_console}}) {
        s = boolean(*root, entry.first, *entry.second);
        if (!s.ok())
            return bad(s);
    }
    s = boolean(*root, "allow_cooperative_trusted_plugins", c.allow_cooperative_trusted_plugins);
    if (!s.ok())
        return bad(s);
    if (auto value = field(*root, "trusted_plugins")) {
        auto o = object(value);
        if (!o || o->size() > 16)
            return bad({"configuration_invalid", "trusted_plugins"});
        for (const auto &p : *o) {
            auto digest = std::get_if<std::string>(&p.second.data);
            if (p.first.empty() || p.first.size() > 128 || !digest || digest->size() != 64)
                return bad({"configuration_invalid", "Trusted plugin identity/digest"});
            for (char ch : *digest)
                if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f')))
                    return bad({"configuration_invalid", "Trusted plugin SHA-256"});
            c.trusted_plugins[p.first] = *digest;
        }
    }
    if (auto v = field(*root, "machine")) {
        auto m = object(v);
        if (!m)
            return bad({"configuration_invalid", "machine"});
        s = keys(*m, {"id", "generation", "firmware_version", "transport", "axis_map", "units", "capabilities",
                      "axis_limits", "output_map"});
        if (!s.ok())
            return bad(s);
        s = text(*m, "id", c.machine.id, 64, true);
        if (!s.ok())
            return bad(s);
        std::string generation;
        s = text(*m, "generation", generation, 16, true);
        if (!s.ok())
            return bad(s);
        if (generation == "v1")
            c.machine.firmware_generation = MachineProfile::Generation::v1;
        else if (generation == "v2")
            c.machine.firmware_generation = MachineProfile::Generation::v2;
        else if (generation != "unknown")
            return bad({"configuration_invalid", "machine.generation"});
        std::string firmware;
        s = text(*m, "firmware_version", firmware, 64);
        if (!s.ok())
            return bad(s);
        if (!firmware.empty())
            c.machine.firmware_version = firmware;
        auto t = object(field(*m, "transport"));
        if (!t)
            return bad({"configuration_missing", "machine.transport"});
        s = keys(*t, {"kind", "endpoint", "baud_rate"});
        if (!s.ok())
            return bad(s);
        std::string kind, endpoint;
        s = text(*t, "kind", kind, 16, true);
        if (!s.ok())
            return bad(s);
        s = text(*t, "endpoint", endpoint, 1024);
        if (!s.ok())
            return bad(s);
        if (kind == "serial") {
            c.machine.transport.kind = TransportConfig::Kind::serial;
            c.machine.transport.port_id = "uart1";
            int baud = 115200;
            s = integer(*t, "baud_rate", baud, 1200, 1000000);
            if (!s.ok())
                return bad(s);
            c.machine.transport.baud_rate = unsigned(baud);
        } else if (kind == "http") {
            c.machine.transport.kind = TransportConfig::Kind::http;
            c.machine.transport.base_url = endpoint;
        } else if (kind == "websocket") {
            c.machine.transport.kind = TransportConfig::Kind::websocket;
            c.machine.transport.url = endpoint;
        } else
            return bad({"configuration_invalid", "machine.transport.kind"});
        s = mapping(*m, "axis_map", c.machine.axis_map);
        if (!s.ok())
            return bad(s);
        s = mapping(*m, "units", c.machine.units);
        if (!s.ok())
            return bad(s);
        if (auto caps = field(*m, "capabilities")) {
            auto o = object(caps);
            if (!o || o->size() > 32)
                return bad({"configuration_invalid", "machine.capabilities"});
            for (const auto &p : *o) {
                auto b = std::get_if<bool>(&p.second.data);
                if (!b || p.first.size() > 64)
                    return bad({"configuration_invalid", "machine.capabilities"});
                c.machine.capabilities[p.first] = *b;
            }
        }
        if (auto value = field(*m, "axis_limits")) {
            auto o = object(value);
            if (!o || o->size() > 16)
                return bad({"configuration_invalid", "machine.axis_limits"});
            for (const auto &p : *o) {
                auto a = object(&p.second);
                if (!a)
                    return bad({"configuration_invalid", "axis limit"});
                s = keys(*a, {"min", "max", "max_feed_rate"});
                if (!s.ok())
                    return bad(s);
                AxisLimits bound;
                for (auto pair : {std::pair<const char *, std::optional<double> *>{"min", &bound.min},
                                  {"max", &bound.max},
                                  {"max_feed_rate", &bound.max_feed_rate}}) {
                    if (!field(*a, pair.first))
                        continue;
                    double number_value = 0;
                    s = number(*a, pair.first, number_value, -1e9, 1e9);
                    if (!s.ok())
                        return bad(s);
                    *pair.second = number_value;
                }
                if ((bound.min && bound.max && *bound.min > *bound.max) ||
                    (bound.max_feed_rate && *bound.max_feed_rate <= 0))
                    return bad({"configuration_invalid", "axis limits range"});
                c.machine.axis_limits[p.first] = bound;
            }
        }
        if (auto value = field(*m, "output_map")) {
            auto array = std::get_if<JsonValue::Array>(&value->data);
            if (!array || array->size() > 16)
                return bad({"configuration_invalid", "machine.output_map"});
            for (const auto &item : *array) {
                auto o = object(&item);
                if (!o)
                    return bad({"configuration_invalid", "output mapping"});
                s = keys(*o, {"id", "kind", "unit", "min", "max", "on_code", "off_code", "parameter", "readable"});
                if (!s.ok())
                    return bad(s);
                OutputMapping output;
                std::string output_kind, off;
                s = text(*o, "id", output.id, 64, true);
                if (!s.ok())
                    return bad(s);
                s = text(*o, "kind", output_kind, 16, true);
                if (!s.ok())
                    return bad(s);
                if (output_kind == "spindle")
                    output.kind = OutputMapping::Kind::spindle;
                else if (output_kind == "heater")
                    output.kind = OutputMapping::Kind::heater;
                else if (output_kind == "fan")
                    output.kind = OutputMapping::Kind::fan;
                else
                    return bad({"configuration_invalid", "output kind"});
                s = text(*o, "unit", output.unit, 16, true);
                if (!s.ok())
                    return bad(s);
                s = number(*o, "min", output.min, -1e9, 1e9, true);
                if (!s.ok())
                    return bad(s);
                s = number(*o, "max", output.max, -1e9, 1e9, true);
                if (!s.ok() || output.min > output.max)
                    return bad({"configuration_invalid", "output range"});
                s = text(*o, "on_code", output.write.on_code, 64, true);
                if (!s.ok())
                    return bad(s);
                s = text(*o, "off_code", off, 64);
                if (!s.ok())
                    return bad(s);
                if (!off.empty())
                    output.write.off_code = off;
                s = text(*o, "parameter", output.write.parameter, 8);
                if (!s.ok())
                    return bad(s);
                s = boolean(*o, "readable", output.readable);
                if (!s.ok())
                    return bad(s);
                c.machine.output_map.push_back(std::move(output));
            }
        }
    }
    if (auto value = field(*root, "buttons")) {
        auto array = std::get_if<JsonValue::Array>(&value->data);
        if (!array || array->size() > 8)
            return bad({"configuration_invalid", "buttons"});
        for (const auto &item : *array) {
            auto o = object(&item);
            if (!o)
                return bad({"configuration_invalid", "button"});
            s = keys(*o, {"gpio", "active_low", "action", "direction", "repeat_ms"});
            if (!s.ok())
                return bad(s);
            ButtonConfig button;
            std::string action;
            s = integer(*o, "gpio", button.gpio, 0, 48, true);
            if (!s.ok())
                return bad(s);
            s = boolean(*o, "active_low", button.active_low);
            if (!s.ok())
                return bad(s);
            s = text(*o, "action", action, 32, true);
            if (!s.ok())
                return bad(s);
            if (action == "activate")
                button.action = InputEvent::Kind::activate;
            else if (action == "back")
                button.action = InputEvent::Kind::back;
            else if (action == "focus_next")
                button.action = InputEvent::Kind::focus_next;
            else if (action == "focus_previous")
                button.action = InputEvent::Kind::focus_previous;
            else if (action == "focus_move")
                button.action = InputEvent::Kind::focus_move;
            else
                return bad({"configuration_invalid", "button action"});
            // Cross control scheme (controls-and-indicators-v0.1 section 2): a directional button names its direction.
            std::string direction;
            s = text(*o, "direction", direction, 8, button.action == InputEvent::Kind::focus_move);
            if (!s.ok())
                return bad(s);
            if (button.action == InputEvent::Kind::focus_move) {
                if (direction == "up")
                    button.direction = InputEvent::Direction::up;
                else if (direction == "down")
                    button.direction = InputEvent::Direction::down;
                else if (direction == "left")
                    button.direction = InputEvent::Direction::left;
                else if (direction == "right")
                    button.direction = InputEvent::Direction::right;
                else
                    return bad({"configuration_invalid", "button direction"});
            } else if (!direction.empty())
                return bad({"configuration_invalid", "button direction"});
            int repeat = 0;
            s = integer(*o, "repeat_ms", repeat, 0, 10000);
            if (!s.ok() || (repeat && repeat < 80))
                return bad({"configuration_invalid", "repeat_ms"});
            button.repeat_ms = unsigned(repeat);
            c.buttons.push_back(button);
        }
    }
    if (auto value = field(*root, "encoder")) {
        auto o = object(value);
        if (!o)
            return bad({"configuration_invalid", "encoder"});
        s = keys(*o, {"a", "b", "transitions_per_detent", "mode"});
        if (!s.ok())
            return bad(s);
        EncoderConfig encoder;
        int detents = 4;
        s = integer(*o, "a", encoder.a, 0, 48, true);
        if (!s.ok())
            return bad(s);
        s = integer(*o, "b", encoder.b, 0, 48, true);
        if (!s.ok())
            return bad(s);
        s = integer(*o, "transitions_per_detent", detents, 1, 16);
        if (!s.ok())
            return bad(s);
        encoder.transitions_per_detent = unsigned(detents);
        std::string mode = "focus";
        s = text(*o, "mode", mode, 16);
        if (!s.ok())
            return bad(s);
        if (mode != "focus" && mode != "adjust")
            return bad({"configuration_invalid", "encoder.mode"});
        encoder.adjust_mode = mode == "adjust";
        c.encoder = encoder;
    }
    if (auto value = field(*root, "joystick")) {
        auto o = object(value);
        if (!o)
            return bad({"configuration_invalid", "joystick"});
        s = keys(*o, {"x_gpio", "y_gpio", "x_min", "x_center", "x_max", "y_min", "y_center", "y_max", "deadzone"});
        if (!s.ok())
            return bad(s);
        JoystickConfig joystick;
        for (auto pair : {std::pair<const char *, int *>{"x_gpio", &joystick.x_gpio},
                          {"y_gpio", &joystick.y_gpio},
                          {"x_min", &joystick.x_min},
                          {"x_center", &joystick.x_center},
                          {"x_max", &joystick.x_max},
                          {"y_min", &joystick.y_min},
                          {"y_center", &joystick.y_center},
                          {"y_max", &joystick.y_max}}) {
            s = integer(*o, pair.first, *pair.second, 0, 4095, true);
            if (!s.ok())
                return bad(s);
        }
        s = number(*o, "deadzone", joystick.deadzone, 0, 0.9, true);
        if (!s.ok())
            return bad(s);
        c.joystick = joystick;
    }
    if (auto value = field(*root, "touch")) {
        auto o = object(value);
        if (!o)
            return bad({"configuration_invalid", "touch"});
        s = keys(*o, {"xx", "xy", "x0", "yx", "yy", "y0"});
        if (!s.ok())
            return bad(s);
        for (auto pair : {std::pair<const char *, double *>{"xx", &c.touch.xx},
                          {"xy", &c.touch.xy},
                          {"x0", &c.touch.x0},
                          {"yx", &c.touch.yx},
                          {"yy", &c.touch.yy},
                          {"y0", &c.touch.y0}}) {
            s = number(*o, pair.first, *pair.second, -4096, 4096, true);
            if (!s.ok())
                return bad(s);
        }
        if (std::abs(c.touch.xx * c.touch.yy - c.touch.xy * c.touch.yx) < 1e-6)
            return bad({"configuration_invalid", "Singular touch calibration"});
    }
    if (auto value = field(*root, "power")) {
        auto o = object(value);
        if (!o)
            return bad({"configuration_invalid", "power"});
        s = keys(*o, {"idle_dim_ms", "brightness_percent", "dim_percent"});
        if (!s.ok())
            return bad(s);
        int idle = 0, brightness = 100, dim = 10;
        s = integer(*o, "idle_dim_ms", idle, 0, 86400000);
        if (!s.ok())
            return bad(s);
        s = integer(*o, "brightness_percent", brightness, 1, 100);
        if (!s.ok())
            return bad(s);
        s = integer(*o, "dim_percent", dim, 0, brightness);
        if (!s.ok())
            return bad(s);
        c.power = {uint64_t(idle), unsigned(brightness), unsigned(dim)};
    }
    if (auto value = field(*root, "sound")) {
        auto o = object(value);
        if (!o)
            return bad({"configuration_invalid", "sound"});
        s = keys(*o, {"enabled", "volume"});
        if (!s.ok())
            return bad(s);
        s = boolean(*o, "enabled", c.sound_enabled);
        if (!s.ok())
            return bad(s);
        s = number(*o, "volume", c.sound_volume, 0, 1);
        if (!s.ok())
            return bad(s);
    }
    s = number(*root, "density", c.density, 0.5, 2);
    if (!s.ok())
        return bad(s);
    if (auto value = field(*root, "theme_override")) {
        auto tokens = object(value);
        if (!tokens)
            return bad({"configuration_invalid", "theme_override must be a token patch mapping"});
        c.theme_override = *tokens;
    }
    return Result<HostConfiguration>::success(std::move(c));
}
Result<HostConfiguration> load_host_configuration(Settings &settings) {
    Bytes bytes;
    auto s = settings.read("host_config", bytes);
    if (!s.ok())
        return bad(s);
    return decode_host_configuration(bytes);
}
namespace {
Bytes machine_disabled_document() {
    static constexpr char document[] =
        "version: 1\n"
        "allow_machine: false\n"
        "allow_mutations: false\n"
        "allow_console: false\n";
    return Bytes(document, document + sizeof(document) - 1);
}
}
Result<HostConfiguration> load_local_host_configuration(
    Settings &settings, const Status &settings_initialization, HostConfigurationSource &source) {
    source = HostConfigurationSource::unavailable;
    if (!settings_initialization.ok())
        return bad(settings_initialization);
    Bytes bytes;
    const auto status = settings.read("host_config", bytes);
    if (status.ok()) {
        auto decoded = decode_host_configuration(bytes);
        if (decoded.ok)
            source = HostConfigurationSource::persisted;
        return decoded;
    }
    if (status.code != "settings_not_found")
        return bad(status);
    auto decoded = decode_host_configuration(machine_disabled_document());
    if (decoded.ok)
        source = HostConfigurationSource::builtin_local;
    return decoded;
}
Status provision_missing_machine_disabled_configuration(Settings &settings, const Status &initialization) {
    if (!initialization.ok())
        return initialization;
    Bytes existing;
    const auto status = settings.read("host_config", existing);
    if (status.ok()) {
        const auto decoded = decode_host_configuration(existing);
        return decoded.ok ? Status{} : Status{decoded.error.code, decoded.error.message};
    }
    if (status.code != "settings_not_found")
        return status;
    const auto document = machine_disabled_document();
    const auto decoded = decode_host_configuration(document);
    if (!decoded.ok)
        return {decoded.error.code, decoded.error.message};
    // Called only during initialization, before the application starts any workers.
    return settings.write("host_config", document);
}
Status save_host_configuration(Settings &settings, const Bytes &bytes, bool authorized) {
    if (!authorized)
        return {"permission_denied", "Host configuration requires operator authorization"};
    auto result = decode_host_configuration(bytes);
    if (!result.ok)
        return {result.error.code, result.error.message};
    Bytes previous;
    auto old = settings.read("host_config", previous);
    if (old.ok()) {
        auto parsed = decode_host_configuration(previous);
        if (!parsed.ok && parsed.error.code == "settings_future_version")
            return {parsed.error.code, parsed.error.message};
    }
    return settings.write("host_config", bytes);
}
} // namespace smoothie_control::platform
