#include "compiled_document.hpp"
#include <cstring>

namespace smoothie_control::detail {
namespace {

constexpr std::uint8_t magic[] = {'S', 'C', 'D'};
constexpr std::uint8_t format_version = 1;

enum Tag : std::uint8_t { tag_null, tag_false, tag_true, tag_number, tag_string, tag_array, tag_object };
enum EndFlag : std::uint8_t { has_end_byte_offset = 1, has_end_line = 2, has_end_column = 4 };

void put_varint(Bytes &out, std::uint64_t value) {
    while (value >= 0x80) {
        out.push_back(std::uint8_t((value & 0x7f) | 0x80));
        value >>= 7;
    }
    out.push_back(std::uint8_t(value));
}

void put_text(Bytes &out, const std::string &text) {
    put_varint(out, text.size());
    out.insert(out.end(), text.begin(), text.end());
}

void put_value(Bytes &out, const JsonValue &value) {
    switch (value.data.index()) {
    case 0:
        out.push_back(tag_null);
        break;
    case 1:
        out.push_back(std::get<bool>(value.data) ? tag_true : tag_false);
        break;
    case 2: {
        std::uint64_t bits;
        const double number = std::get<double>(value.data);
        std::memcpy(&bits, &number, sizeof bits);
        out.push_back(tag_number);
        for (int shift = 0; shift < 64; shift += 8)
            out.push_back(std::uint8_t(bits >> shift));
        break;
    }
    case 3:
        out.push_back(tag_string);
        put_text(out, std::get<std::string>(value.data));
        break;
    case 4: {
        const auto &items = std::get<JsonValue::Array>(value.data);
        out.push_back(tag_array);
        put_varint(out, items.size());
        for (const auto &item : items)
            put_value(out, item);
        break;
    }
    default: {
        const auto &members = std::get<JsonValue::Object>(value.data);
        out.push_back(tag_object);
        put_varint(out, members.size());
        for (const auto &member : members) {
            put_text(out, member.first);
            put_value(out, member.second);
        }
        break;
    }
    }
}

/** Bounds-checked cursor: every read reports failure instead of running past the end. */
class Reader {
  public:
    Reader(const Bytes &bytes, std::size_t start) : bytes_(bytes), position_(start) {}

    std::size_t remaining() const { return bytes_.size() - position_; }

    bool byte(std::uint8_t &out) {
        if (position_ >= bytes_.size())
            return false;
        out = bytes_[position_++];
        return true;
    }

    bool varint(std::uint64_t &out) {
        out = 0;
        for (int shift = 0; shift < 64; shift += 7) {
            std::uint8_t next;
            if (!byte(next))
                return false;
            out |= std::uint64_t(next & 0x7f) << shift;
            if (!(next & 0x80))
                return true;
        }
        return false;
    }

    bool number(double &out) {
        if (remaining() < 8)
            return false;
        std::uint64_t bits = 0;
        for (int shift = 0; shift < 64; shift += 8)
            bits |= std::uint64_t(bytes_[position_++]) << shift;
        std::memcpy(&out, &bits, sizeof out);
        return true;
    }

    bool text(std::string &out) {
        std::uint64_t length;
        if (!varint(length) || length > remaining())
            return false;
        out.assign(bytes_.begin() + std::ptrdiff_t(position_), bytes_.begin() + std::ptrdiff_t(position_ + length));
        position_ += std::size_t(length);
        return true;
    }

    /** A count of elements that each take at least `minimum_bytes`: larger than what is left cannot be genuine. */
    bool count(std::size_t minimum_bytes, std::size_t &out) {
        std::uint64_t value;
        if (!varint(value) || value > remaining() / minimum_bytes)
            return false;
        out = std::size_t(value);
        return true;
    }

    bool u32(std::uint32_t &out) {
        std::uint64_t value;
        if (!varint(value) || value > std::numeric_limits<std::uint32_t>::max())
            return false;
        out = std::uint32_t(value);
        return true;
    }

    bool at_end() const { return position_ == bytes_.size(); }

  private:
    const Bytes &bytes_;
    std::size_t position_ = 0;
};

bool read_value(Reader &reader, JsonValue &out, std::size_t depth_left) {
    std::uint8_t tag;
    if (!reader.byte(tag))
        return false;
    switch (tag) {
    case tag_null:
        out = JsonValue(nullptr);
        return true;
    case tag_false:
    case tag_true:
        out = JsonValue(tag == tag_true);
        return true;
    case tag_number: {
        double number;
        if (!reader.number(number))
            return false;
        out = JsonValue(number);
        return true;
    }
    case tag_string: {
        std::string text;
        if (!reader.text(text))
            return false;
        out = JsonValue(std::move(text));
        return true;
    }
    case tag_array: {
        std::size_t count;
        if (depth_left == 0 || !reader.count(1, count))
            return false;
        JsonValue::Array items;
        items.reserve(count);
        for (std::size_t index = 0; index < count; ++index) {
            items.emplace_back();
            if (!read_value(reader, items.back(), depth_left - 1))
                return false;
        }
        out = JsonValue(std::move(items));
        return true;
    }
    case tag_object: {
        std::size_t count;
        if (depth_left == 0 || !reader.count(2, count))
            return false;
        JsonValue::Object members;
        for (std::size_t index = 0; index < count; ++index) {
            std::string key;
            if (!reader.text(key))
                return false;
            // Keys were written in map order, so anything else is damage, and a repeated key would drop a member.
            if (!members.empty() && !(members.rbegin()->first < key))
                return false;
            JsonValue member;
            if (!read_value(reader, member, depth_left - 1))
                return false;
            members.emplace_hint(members.end(), std::move(key), std::move(member));
        }
        out = JsonValue(std::move(members));
        return true;
    }
    default:
        return false;
    }
}

std::size_t common_prefix(const std::string &a, const std::string &b) {
    std::size_t length = 0;
    while (length < a.size() && length < b.size() && a[length] == b[length])
        ++length;
    return length;
}

bool read_locations(Reader &reader, const std::string &path, std::map<std::string, SourceLocation> &out) {
    std::size_t count;
    if (!reader.count(6, count))
        return false;
    std::string key;
    for (std::size_t index = 0; index < count; ++index) {
        std::uint64_t shared;
        std::string suffix;
        if (!reader.varint(shared) || shared > key.size() || !reader.text(suffix))
            return false;
        key.resize(std::size_t(shared));
        key += suffix;
        // Keys are strictly ascending, so a repeated or earlier one is damage.
        if (!out.empty() && !(out.rbegin()->first < key))
            return false;
        SourceLocation location;
        location.path = path;
        std::uint64_t offset;
        std::uint8_t flags;
        if (!reader.u32(location.source_line) || !reader.u32(location.source_column) || !reader.varint(offset) ||
            !reader.byte(flags) || (flags & ~(has_end_byte_offset | has_end_line | has_end_column)))
            return false;
        location.byte_offset = std::size_t(offset);
        if (flags & has_end_byte_offset) {
            if (!reader.varint(offset))
                return false;
            location.end_byte_offset = std::size_t(offset);
        }
        if (flags & has_end_line) {
            std::uint32_t line;
            if (!reader.u32(line))
                return false;
            location.end_line = line;
        }
        if (flags & has_end_column) {
            std::uint32_t column;
            if (!reader.u32(column))
                return false;
            location.end_column = column;
        }
        out.emplace_hint(out.end(), key, std::move(location));
    }
    return true;
}

} // namespace

std::optional<Bytes> compile_document(const JsonValue &value, const std::map<std::string, SourceLocation> &locations) {
    // Every location of one document names the same file, so the path is stored once.
    const std::string path = locations.empty() ? std::string() : locations.begin()->second.path;
    for (const auto &entry : locations)
        if (entry.second.path != path)
            return std::nullopt;
    Bytes out(std::begin(magic), std::end(magic));
    out.push_back(format_version);
    put_text(out, path);
    put_value(out, value);
    put_varint(out, locations.size());
    const std::string *previous = nullptr;
    static const std::string none;
    for (const auto &entry : locations) {
        const SourceLocation &location = entry.second;
        const std::size_t shared = common_prefix(previous ? *previous : none, entry.first);
        put_varint(out, shared);
        put_text(out, entry.first.substr(shared));
        put_varint(out, location.source_line);
        put_varint(out, location.source_column);
        put_varint(out, location.byte_offset);
        out.push_back(std::uint8_t((location.end_byte_offset ? has_end_byte_offset : 0) | (location.end_line ? has_end_line : 0) |
                                   (location.end_column ? has_end_column : 0)));
        if (location.end_byte_offset)
            put_varint(out, *location.end_byte_offset);
        if (location.end_line)
            put_varint(out, *location.end_line);
        if (location.end_column)
            put_varint(out, *location.end_column);
        previous = &entry.first;
    }
    return out;
}

std::optional<YamlDocument> decompile_document(const Bytes &bytes, const Limits &limits) {
    if (bytes.size() < sizeof magic + 1 || !std::equal(std::begin(magic), std::end(magic), bytes.begin()) ||
        bytes[sizeof magic] != format_version)
        return std::nullopt;
    Reader reader(bytes, sizeof magic + 1);
    std::string path;
    YamlDocument document;
    // The parser keeps documents within max_depth; a little slack only costs a re-parse if it is ever wrong.
    if (!reader.text(path) || !read_value(reader, document.value, limits.max_depth + 2) ||
        !read_locations(reader, path, document.locations) || !reader.at_end())
        return std::nullopt;
    return document;
}

} // namespace smoothie_control::detail
