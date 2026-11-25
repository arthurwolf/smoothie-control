#include "machine_profile.hpp"
#include "../transport/network_transport.hpp"
#include "../transport/serial_transport.hpp"

#include <smoothie_control/core.hpp>
#include <algorithm>
#include <array>

namespace smoothie_control::linux_host {
namespace {

template<typename Profile = MachineConfig>
Result<Profile> invalid(const char* message) {
    return Result<Profile>::failure(sc_error("invalid_machine_profile", message));
}

bool valid_installation_id(std::string_view value) {
    return value.size() == 32 && value.find_first_not_of("0123456789abcdef") == std::string_view::npos;
}

} // namespace

Result<std::string> encode_machine_profile_form(std::string_view form) {
    std::array<std::string_view, 9> fields{"", "", "", "", "", "", "off", "off", ""};
    for (std::size_t i = 0; i < fields.size(); ++i) {
        const auto newline = form.find('\n');
        if ((newline == std::string_view::npos && i < 5) ||
            (newline != std::string_view::npos && i + 1 == fields.size()))
            return invalid<std::string>("Malformed controller profile form");
        fields[i] = form.substr(0, newline);
        if (fields[i].size() > 256 ||
            std::any_of(fields[i].begin(), fields[i].end(), [](unsigned char c) { return c < 32 || c == 127; }))
            return invalid<std::string>("Invalid controller profile field");
        if (newline == std::string_view::npos) break;
        form.remove_prefix(newline + 1);
    }
    const auto& [generation, transport, endpoint, baud, usb, axes, observations, pause, installation] = fields;
    if (observations != "off" && observations != "on")
        return invalid<std::string>("Select whether to observe homing and endstops");
    if (pause != "off" && pause != "on")
        return invalid<std::string>("Select whether to enable job pause");
    if (!baud.empty() && baud.find_first_not_of("0123456789") != std::string_view::npos)
        return invalid<std::string>("Enter a decimal baud rate");
    if (!installation.empty() &&
        (generation != "v2" || transport != "http" || !valid_installation_id(installation)))
        return invalid<std::string>("Installation identity requires a V2 network profile and 32 lowercase hexadecimal digits");
    const auto quote = [](std::string_view value) {
        std::string quoted = "\"";
        for (const char c : value) {
            if (c == '"' || c == '\\') quoted += '\\';
            quoted += c;
        }
        return quoted + '"';
    };
    auto document = "version: 1\ngeneration: " + quote(generation) +
        "\ntransport: " + quote(transport) + "\nendpoint: " + quote(endpoint) + "\n";
    if (transport == "serial") {
        if (!baud.empty()) document += "baud_rate: " + std::string(baud) + "\n";
        if (!usb.empty()) document += "usb_serial: " + quote(usb) + "\n";
    }
    if (!installation.empty()) document += "installation_id: " + quote(installation) + "\n";
    if (!axes.empty()) document += "axes: " + quote(axes) + "\n";
    if (observations == "on") document += "observe_endstops: true\n";
    if (pause == "on") document += "allow_job_pause: true\n";
    return Result<std::string>::success(std::move(document));
}

Result<MachineConfig> make_read_only_machine_profile(std::string_view generation,
                                                      std::string_view transport,
                                                      std::string endpoint,
                                                      unsigned baud_rate) {
    if (generation != "v1" && generation != "v2")
        return invalid("Select Smoothieware generation v1 or v2");
    if (endpoint.empty() || endpoint.size() > 256 ||
        endpoint.find_first_of("\r\n\t ") != std::string::npos ||
        endpoint.find('\0') != std::string::npos)
        return invalid("Controller endpoint is empty or invalid");

    MachineConfig config;
    auto& profile = config.profile;
    profile.id = "linux-read-only";
    profile.firmware_generation = generation == "v1"
        ? MachineProfile::Generation::v1 : MachineProfile::Generation::v2;
    if (transport == "serial") {
        if (endpoint.rfind("/dev/", 0) != 0 || endpoint.find("/../") != std::string::npos ||
            endpoint.size() <= 5 || !baud_to_speed(baud_rate))
            return invalid("Serial requires a device under /dev and a supported baud rate");
        profile.transport.port_id = std::move(endpoint);
        profile.transport.baud_rate = baud_rate;
    } else if (transport == "http" && generation == "v2") {
        ParsedUrl parsed;
        std::string error;
        if (!parse_url(endpoint, "http", parsed, error) || parsed.path != "/")
            return invalid("Network connection requires a plain HTTP origin");
        profile.transport.kind = TransportConfig::Kind::http;
        profile.transport.base_url = std::move(endpoint);
    } else {
        return invalid("Select serial or a Smoothieware v2 network endpoint");
    }
    for (const char* capability : {"query.firmware_identity", "query.status", "query.temperature",
                                  "query.job_progress", "query.job_time"})
        profile.capabilities[capability] = true;
    // Keep the full round-robin cycle within the three-second freshness window.
    config.telemetry_policy.poll_interval_ms = 650;
    if (generation == "v1") profile.capabilities["job.list"] = true;
    return Result<MachineConfig>::success(std::move(config));
}

Result<SavedMachineProfile> decode_machine_profile(const Bytes& bytes) {
    Limits limits;
    limits.max_document_bytes = 4096;
    limits.max_nodes = 16;
    limits.max_depth = 4;
    limits.max_string_bytes = 256;
    auto parsed = read_restricted_yaml(bytes, limits, "machine.yaml");
    if (!parsed.ok) return Result<SavedMachineProfile>::failure(parsed.error);
    const auto* fields = std::get_if<JsonValue::Object>(&parsed.value.data);
    if (!fields) return invalid<SavedMachineProfile>("Controller profile must be a mapping");
    for (const auto& [key, value] : *fields) {
        if (key != "version" && key != "generation" && key != "transport" &&
            key != "endpoint" && key != "baud_rate" && key != "usb_serial" && key != "axes" &&
            key != "observe_endstops" && key != "allow_job_pause" && key != "installation_id")
            return invalid<SavedMachineProfile>("Unknown controller profile field");
    }
    auto get = [&](const char* key) -> const JsonValue* {
        const auto field = fields->find(key);
        return field == fields->end() ? nullptr : &field->second;
    };
    auto text = [&](const char* key) -> std::string {
        const auto* field = get(key);
        const auto* value = field ? std::get_if<std::string>(&field->data) : nullptr;
        return value ? *value : std::string{};
    };
    const auto* schema = get("version");
    const auto* version = schema ? std::get_if<double>(&schema->data) : nullptr;
    if (!version || *version != 1) return invalid<SavedMachineProfile>("Unsupported controller profile version");
    const auto transport = text("transport");
    unsigned baud_rate = 115200;
    if (const auto* field = get("baud_rate")) {
        const auto* baud = std::get_if<double>(&field->data);
        if (transport != "serial" || !baud || !(*baud >= 1 && *baud <= 4000000) ||
            *baud != static_cast<unsigned>(*baud))
            return invalid<SavedMachineProfile>("Invalid controller serial baud rate");
        baud_rate = static_cast<unsigned>(*baud);
    }
    std::optional<std::string> expected_usb_serial;
    if (const auto* field = get("usb_serial")) {
        const auto* serial = std::get_if<std::string>(&field->data);
        if (transport != "serial" || !serial || serial->empty() || serial->size() > 256 ||
            serial->find_first_of("\r\n") != std::string::npos || serial->find('\0') != std::string::npos)
            return invalid<SavedMachineProfile>("USB serial requires a nonempty serial identity on a serial profile");
        expected_usb_serial = *serial;
    }
    auto config = make_read_only_machine_profile(text("generation"), transport, text("endpoint"), baud_rate);
    if (!config.ok) return Result<SavedMachineProfile>::failure(config.error);
    std::optional<std::string> expected_installation_id;
    if (const auto* field = get("installation_id")) {
        const auto* id = std::get_if<std::string>(&field->data);
        if (transport != "http" || config.value.profile.firmware_generation != MachineProfile::Generation::v2 ||
            !id || !valid_installation_id(*id))
            return invalid<SavedMachineProfile>("Installation identity requires a V2 network profile and 32 lowercase hexadecimal digits");
        expected_installation_id = *id;
    }
    if (const auto* field = get("axes")) {
        const auto* axes = std::get_if<std::string>(&field->data);
        if (!axes || axes->empty() || axes->size() > 6)
            return invalid<SavedMachineProfile>("Enter the configured axes using X, Y, Z, A, B or C");
        auto& profile = config.value.profile;
        for (const char axis : *axes) {
            const auto offset = std::string_view("XYZABC").find(axis);
            if (offset == std::string_view::npos)
                return invalid<SavedMachineProfile>("Enter the configured axes using X, Y, Z, A, B or C");
            const std::string id(1, static_cast<char>(axis - 'A' + 'a'));
            if (!profile.axis_map.emplace(id, std::string(1, axis)).second)
                return invalid<SavedMachineProfile>("Controller axes must be unique");
            profile.units.emplace(id, offset < 3 ? "mm" : "degree");
        }
    }
    if (const auto* field = get("observe_endstops")) {
        const auto* enabled = std::get_if<bool>(&field->data);
        if (!enabled) return invalid<SavedMachineProfile>("Endstop observation must be true or false");
        if (*enabled) {
            auto& profile = config.value.profile;
            if (profile.axis_map.empty())
                return invalid<SavedMachineProfile>("Configure axes before enabling homing and endstop observations");
            profile.capabilities["query.homing"] = true;
            profile.capabilities["query.endstops"] = true;
            config.value.telemetry_policy.poll_interval_ms = 450;
        }
    }
    if (const auto* field = get("allow_job_pause")) {
        const auto* enabled = std::get_if<bool>(&field->data);
        if (!enabled) return invalid<SavedMachineProfile>("Job pause must be true or false");
        if (*enabled) {
            if (!expected_usb_serial || config.value.profile.firmware_generation != MachineProfile::Generation::v1)
                return invalid<SavedMachineProfile>("Job pause requires Smoothieware V1 and an expected USB serial");
            config.value.profile.capabilities["job.pause"] = true;
        }
    }
    return Result<SavedMachineProfile>::success({std::move(config.value), std::move(expected_usb_serial),
                                                std::move(expected_installation_id)});
}

} // namespace smoothie_control::linux_host
