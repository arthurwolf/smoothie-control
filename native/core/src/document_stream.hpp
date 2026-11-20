#pragma once
// Piecewise reading of a screen document, so decoding never holds the whole value tree.
//
// Why it exists: a parsed 75 KB screen is a JsonValue tree of about half a megabyte on the ESP32
// heap, and the typed definition is built next to it. The streaming decoder (content_decode.cpp)
// instead asks for one mapping at a time: members named in a DeferSpec whose value is a block
// collection are skipped and handed back as marks, so a node arrives without its children and each
// child is read when the decoder reaches it. Peak memory is the chain of partial ancestors plus the
// typed tree, not the source tree.
//
// Contract: a stream reports failure (false) for anything it cannot represent exactly; the caller then
// runs the whole-tree decoder, which owns every error message. A stream therefore never needs to
// produce errors itself, only to never accept what the whole-tree reader would reject or read
// differently.
#include "internal.hpp"
#include <array>
#include <memory>

namespace smoothie_control::detail {

/** Position of a value a stream skipped. Field meaning is private to the stream that made it. */
struct StreamMark {
    std::size_t at = 0, line = 0, end = 0, end_line = 0, parent = 0, depth = 0;
};
struct Deferred {
    std::string key;
    StreamMark mark;
};
/** Members to skip: the listed keys, or every member whose value is a collection (`all`). */
struct DeferSpec {
    std::array<const char *, 2> keys{};
    bool all = false;
    bool wants(const std::string &key) const;
};
/**
 * One mapping (or any other value) read from a stream. A deferred member holds an empty placeholder of
 * its collection type ([] or {}) in `value` and its mark in `deferred`. `self` re-reads the whole value.
 */
struct StreamPiece {
    JsonValue value;
    std::vector<Deferred> deferred;
    StreamMark self;
    const StreamMark *find(const char *key) const;
};
/** Position inside a deferred sequence. `count` is known before the first item is read. */
struct ItemCursor {
    std::size_t indent = 0, depth = 0, pos = 0, line = 0, end = 0, count = 0;
};

class DocumentStream {
  public:
    virtual ~DocumentStream() = default;
    /** The whole document, which must be a mapping, with `spec` members deferred. */
    virtual bool top(const DeferSpec &spec, StreamPiece &out) = 0;
    /** A deferred mapping, with `spec` members deferred in turn. */
    virtual bool mapping(const StreamMark &mark, const DeferSpec &spec, StreamPiece &out) = 0;
    /** The complete value at `mark` (a deferred value or a piece's `self`), nothing deferred. */
    virtual bool full(const StreamMark &mark, JsonValue &out) = 0;
    /** Starts reading a deferred sequence. */
    virtual bool begin_items(const StreamMark &mark, ItemCursor &cursor) = 0;
    /** The next item of the sequence; mapping items have `spec` members deferred. */
    virtual bool next_item(ItemCursor &cursor, const DeferSpec &spec, StreamPiece &out) = 0;
    /** True when every item was read and nothing else is left inside the sequence. */
    virtual bool end_items(const ItemCursor &cursor) = 0;
};

/** Stream over restricted-YAML bytes, which must outlive it. Null when the bytes are over budget or not UTF-8. */
std::unique_ptr<DocumentStream> yaml_stream(const Bytes &bytes, const Limits &limits, const std::string &path);
/** Stream over a compiled document (compiled_document.hpp); null when the blob is malformed. */
std::unique_ptr<DocumentStream> compiled_stream(const Bytes &bytes, const Limits &limits);
/**
 * The compiled form of the document `stream` reads, byte-identical to compile_document(value, {}) of the
 * whole tree, built one mapping at a time. Empty when the stream fails.
 */
std::optional<Bytes> compile_stream(DocumentStream &stream);

} // namespace smoothie_control::detail
