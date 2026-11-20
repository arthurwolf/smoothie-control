#include "compiled_document.hpp"
#include "document_stream.hpp"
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
    std::size_t position() const { return position_; }
    void seek(std::size_t position) { position_ = position; }
    bool peek(std::uint8_t &out) const {
        if (position_ >= bytes_.size())
            return false;
        out = bytes_[position_];
        return true;
    }
    bool skip_text() {
        std::uint64_t length;
        if (!varint(length) || length > remaining())
            return false;
        position_ += std::size_t(length);
        return true;
    }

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

std::optional<Bytes> seal_persistent_document(const Bytes &compiled, const std::string &identity,
                                              const std::string &engine, std::size_t max_bytes) {
    constexpr std::size_t hash_size = 64, overhead = 4 + 3 * hash_size;
    const auto valid_hash = [](const std::string &value) {
        return value.size() == hash_size && value.find_first_not_of("0123456789abcdef") == std::string::npos;
    };
    if (compiled.empty() || compiled.size() > max_bytes || !valid_hash(identity) || !valid_hash(engine))
        return std::nullopt;
    Bytes result;
    if (compiled.size() > result.max_size() - overhead)
        return std::nullopt;
    result.reserve(overhead + compiled.size());
    result.insert(result.end(), {'S', 'C', 'P', 1});
    result.insert(result.end(), identity.begin(), identity.end());
    result.insert(result.end(), engine.begin(), engine.end());
    result.insert(result.end(), compiled.begin(), compiled.end());
    const auto digest = sha256(result);
    result.insert(result.end(), digest.begin(), digest.end());
    return result;
}

std::optional<Bytes> open_persistent_document(const Bytes &envelope, const std::string &identity,
                                              const std::string &engine, std::size_t max_bytes) {
    constexpr std::size_t hash_size = 64, header_size = 4 + 2 * hash_size, overhead = header_size + hash_size;
    const auto valid_hash = [](const std::string &value) {
        return value.size() == hash_size && value.find_first_not_of("0123456789abcdef") == std::string::npos;
    };
    if (!valid_hash(identity) || !valid_hash(engine) || envelope.size() <= overhead ||
        envelope.size() - overhead > max_bytes || envelope[0] != 'S' || envelope[1] != 'C' ||
        envelope[2] != 'P' || envelope[3] != 1 ||
        !std::equal(identity.begin(), identity.end(), envelope.begin() + 4) ||
        !std::equal(engine.begin(), engine.end(), envelope.begin() + 4 + hash_size))
        return std::nullopt;
    const auto checksum = envelope.end() - std::ptrdiff_t(hash_size);
    const Bytes content(envelope.begin(), checksum);
    const auto digest = sha256(content);
    if (!std::equal(digest.begin(), digest.end(), checksum))
        return std::nullopt;
    return Bytes(envelope.begin() + std::ptrdiff_t(header_size), checksum);
}

namespace {

/** Walks one value without building it; the same bounds as read_value. */
bool skip_value(Reader &reader, std::size_t depth_left) {
    std::uint8_t tag;
    if (!reader.byte(tag))
        return false;
    switch (tag) {
    case tag_null:
    case tag_false:
    case tag_true:
        return true;
    case tag_number: {
        double ignored;
        return reader.number(ignored);
    }
    case tag_string:
        return reader.skip_text();
    case tag_array:
    case tag_object: {
        std::size_t count;
        if (depth_left == 0 || !reader.count(tag == tag_array ? 1 : 2, count))
            return false;
        for (std::size_t index = 0; index < count; ++index)
            if ((tag == tag_object && !reader.skip_text()) || !skip_value(reader, depth_left - 1))
                return false;
        return true;
    }
    default:
        return false;
    }
}

/** read_value, except that an object's members wanted by `spec` whose values are collections are skipped and marked. */
bool read_piece(Reader &reader, std::size_t depth_left, const DeferSpec &spec, StreamPiece &out) {
    out.deferred.clear();
    out.self = {reader.position(), 0, 0, 0, 0, depth_left};
    std::uint8_t tag;
    if (!reader.peek(tag))
        return false;
    if (tag != tag_object)
        return read_value(reader, out.value, depth_left);
    reader.byte(tag);
    std::size_t count;
    if (depth_left == 0 || !reader.count(2, count))
        return false;
    JsonValue::Object members;
    for (std::size_t index = 0; index < count; ++index) {
        std::string key;
        if (!reader.text(key) || (!members.empty() && !(members.rbegin()->first < key)))
            return false;
        std::uint8_t member_tag;
        if (!reader.peek(member_tag))
            return false;
        JsonValue member;
        if ((member_tag == tag_array || member_tag == tag_object) && spec.wants(key)) {
            StreamMark mark{reader.position(), 0, 0, 0, 0, depth_left - 1};
            if (!skip_value(reader, depth_left - 1))
                return false;
            mark.end = reader.position();
            member = member_tag == tag_array ? JsonValue(JsonValue::Array{}) : JsonValue(JsonValue::Object{});
            out.deferred.push_back({key, mark});
        } else if (!read_value(reader, member, depth_left - 1)) {
            return false;
        }
        members.emplace_hint(members.end(), std::move(key), std::move(member));
    }
    out.value = JsonValue(std::move(members));
    return true;
}

class CompiledStream final : public DocumentStream {
  public:
    CompiledStream(const Bytes &bytes, std::size_t top, std::size_t depth) : bytes_(bytes), top_(top), depth_(depth) {}
    bool top(const DeferSpec &spec, StreamPiece &out) override {
        Reader reader(bytes_, top_);
        return read_piece(reader, depth_, spec, out) && std::holds_alternative<JsonValue::Object>(out.value.data);
    }
    bool mapping(const StreamMark &mark, const DeferSpec &spec, StreamPiece &out) override {
        Reader reader(bytes_, mark.at);
        std::uint8_t tag;
        return reader.peek(tag) && tag == tag_object && read_piece(reader, mark.depth, spec, out);
    }
    bool full(const StreamMark &mark, JsonValue &out) override {
        Reader reader(bytes_, mark.at);
        return read_value(reader, out, mark.depth);
    }
    bool begin_items(const StreamMark &mark, ItemCursor &cursor) override {
        Reader reader(bytes_, mark.at);
        std::uint8_t tag;
        if (!reader.byte(tag) || tag != tag_array || mark.depth == 0 || !reader.count(1, cursor.count))
            return false;
        cursor.depth = mark.depth - 1;
        cursor.pos = reader.position();
        cursor.end = mark.end;
        return true;
    }
    bool next_item(ItemCursor &cursor, const DeferSpec &spec, StreamPiece &out) override {
        Reader reader(bytes_, cursor.pos);
        if (cursor.pos >= cursor.end || !read_piece(reader, cursor.depth, spec, out))
            return false;
        cursor.pos = reader.position();
        return cursor.pos <= cursor.end;
    }
    bool end_items(const ItemCursor &cursor) override { return cursor.pos == cursor.end; }

  private:
    const Bytes &bytes_;
    std::size_t top_, depth_;
};

bool put_piece(Bytes &out, DocumentStream &stream, const StreamPiece &piece);

bool put_deferred(Bytes &out, DocumentStream &stream, const StreamMark &mark, bool is_array) {
    static const DeferSpec all{{}, true};
    StreamPiece piece;
    if (!is_array)
        return stream.mapping(mark, all, piece) && put_piece(out, stream, piece);
    ItemCursor cursor;
    if (!stream.begin_items(mark, cursor))
        return false;
    out.push_back(tag_array);
    put_varint(out, cursor.count);
    for (std::size_t index = 0; index < cursor.count; ++index)
        if (!stream.next_item(cursor, all, piece) || !put_piece(out, stream, piece))
            return false;
    return stream.end_items(cursor);
}

bool put_piece(Bytes &out, DocumentStream &stream, const StreamPiece &piece) {
    const auto *members = std::get_if<JsonValue::Object>(&piece.value.data);
    if (!members || piece.deferred.empty()) {
        put_value(out, piece.value);
        return true;
    }
    out.push_back(tag_object);
    put_varint(out, members->size());
    for (const auto &member : *members) {
        put_text(out, member.first);
        if (const StreamMark *mark = piece.find(member.first.c_str())) {
            if (!put_deferred(out, stream, *mark, std::holds_alternative<JsonValue::Array>(member.second.data)))
                return false;
        } else {
            put_value(out, member.second);
        }
    }
    return true;
}

} // namespace

std::unique_ptr<DocumentStream> compiled_stream(const Bytes &bytes, const Limits &limits) {
    if (bytes.size() < sizeof magic + 1 || !std::equal(std::begin(magic), std::end(magic), bytes.begin()) ||
        bytes[sizeof magic] != format_version)
        return nullptr;
    Reader reader(bytes, sizeof magic + 1);
    std::string path;
    std::map<std::string, SourceLocation> locations;
    const std::size_t depth = limits.max_depth + 2; // as decompile_document
    if (!reader.text(path))
        return nullptr;
    const std::size_t top = reader.position();
    // The whole blob is checked up front, without building anything but older blobs' locations.
    if (!skip_value(reader, depth) || !read_locations(reader, path, locations) || !reader.at_end())
        return nullptr;
    return std::make_unique<CompiledStream>(bytes, top, depth);
}

std::optional<Bytes> compile_stream(DocumentStream &stream) {
    static const DeferSpec all{{}, true};
    StreamPiece top;
    if (!stream.top(all, top))
        return std::nullopt;
    Bytes out(std::begin(magic), std::end(magic));
    out.push_back(format_version);
    put_text(out, std::string());
    if (!put_piece(out, stream, top))
        return std::nullopt;
    put_varint(out, 0);
    return out;
}

} // namespace smoothie_control::detail
