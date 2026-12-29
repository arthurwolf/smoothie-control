#include "pi_touch_config.hpp"

#include <string_view>
#include <utility>

namespace smoothie_control::linux_host {
namespace {
using ReadResult = Result<std::optional<TouchIdentity>>;
using SaveResult = Result<TouchIdentity>;
constexpr std::size_t max_field = 254;
constexpr char hex[] = "0123456789abcdef";

bool valid(const TouchIdentity& id) {
    const auto field = [](const std::string& s) { return !s.empty() && s.size() <= max_field && s.find('\0') == std::string::npos; };
    return field(id.unique) && field(id.physical);
}
void append_hex(std::string& out, std::string_view bytes) {
    for (unsigned char c : bytes) { out += hex[c >> 4]; out += hex[c & 15]; }
}
void append_number(std::string& out, std::uint16_t value) {
    for (int shift = 12; shift >= 0; shift -= 4) out += hex[(value >> shift) & 15];
}
int nibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}
bool decode_field(std::string_view text, std::string& out) {
    if (text.empty() || text.size() > 2 * max_field || text.size() % 2) return false;
    for (std::size_t i = 0; i < text.size(); i += 2) {
        const int hi = nibble(text[i]), lo = nibble(text[i + 1]);
        if (hi < 0 || lo < 0 || (hi == 0 && lo == 0)) return false;
        out += char((hi << 4) | lo);
    }
    return true;
}
std::string encode(const TouchIdentity& id) {
    std::string out = "SC_TOUCH_1\n";
    for (auto number : {id.bus, id.vendor, id.product, id.version}) append_number(out, number);
    out += '\n'; append_hex(out, id.unique); out += '\n'; append_hex(out, id.physical); out += '\n';
    return out;
}
ReadResult invalid() { return ReadResult::failure(sc_error("touch_config_invalid", "Touchscreen selection is invalid")); }
ReadResult decode(const std::string& data) {
    if (data.compare(0, 9, "SC_TOUCH_") == 0 && data.compare(0, 11, "SC_TOUCH_1\n") != 0)
        return ReadResult::failure(sc_error("touch_config_unsupported", "Touchscreen selection version is unsupported"));
    if (data.compare(0, 11, "SC_TOUCH_1\n") != 0) return invalid();
    std::string_view body(data); body.remove_prefix(11);
    const auto first = body.find('\n');
    if (first != 16) return invalid();
    std::uint16_t numbers[4]{};
    for (std::size_t i = 0; i < 16; ++i) {
        const int value = nibble(body[i]); if (value < 0) return invalid();
        numbers[i / 4] = std::uint16_t((numbers[i / 4] << 4) | value);
    }
    body.remove_prefix(17);
    const auto middle = body.find('\n'); if (middle == std::string_view::npos) return invalid();
    const auto unique = body.substr(0, middle); body.remove_prefix(middle + 1);
    if (body.empty() || body.back() != '\n' || body.substr(0, body.size() - 1).find('\n') != std::string_view::npos) return invalid();
    TouchIdentity id{numbers[0], numbers[1], numbers[2], numbers[3], {}, {}};
    if (!decode_field(unique, id.unique) || !decode_field(body.substr(0, body.size() - 1), id.physical) || !valid(id)) return invalid();
    return ReadResult::success(std::move(id));
}
}

ReadResult PiTouchConfig::load(const std::string& state_dir) {
    state_ = State::blocked;
    if (!record_.load(state_dir))
        return ReadResult::failure(sc_error("touch_config_unreadable", "Could not read touchscreen selection"));
    const auto& bytes = record_.bytes();
    auto result = bytes ? decode(std::string(bytes->begin(), bytes->end())) : ReadResult::success(std::nullopt);
    if (result.ok) state_ = State::writable;
    else if (result.error.code == "touch_config_invalid") state_ = State::repairable;
    return result;
}

SaveResult PiTouchConfig::save(const std::string& state_dir, const TouchIdentity& identity, bool replace_invalid) {
    if (!valid(identity))
        return SaveResult::failure(sc_error("touch_identity_invalid", "Choose a touchscreen with a unique identity and physical path"));
    if (state_ != State::writable && !(state_ == State::repairable && replace_invalid))
        return SaveResult::failure(sc_error("touch_config_unreadable", "Check the saved touchscreen selection"));
    const auto saved = record_.save(state_dir, encode(identity));
    if (saved == Publication::failed)
        return SaveResult::failure(sc_error("touch_config_write_failed", "Check storage and reload the touchscreen selection"));
    if (saved == Publication::uncertain) {
        state_ = State::blocked;
        return SaveResult::failure(sc_error("touch_config_durability_unknown", "Touchscreen save is unconfirmed"));
    }
    state_ = State::writable;
    return SaveResult::success(identity);
}
}
