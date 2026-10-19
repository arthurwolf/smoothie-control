#pragma once
// Compact binary form of a parsed YAML document: its value tree and its source locations.
//
// Why it exists: decoding a screen is a YAML parse followed by validation. The decoded-screen cache
// (definition_cache.hpp) holds a handful of finished definitions; a screen it evicted costs a parse of
// 80-100 KB of YAML again. Reading the compact form back is a linear scan with no tokenizing,
// indentation tracking or scalar guessing, and its size is bounded by its own byte budget. Validation still runs on the restored value
// tree, so the definition is exactly what a parse would have produced, source locations included.
//
// The form is an in-memory cache entry, not a file format: it carries a version byte and every read
// is bounds checked, but nothing promises compatibility between builds. A blob that does not decode
// is simply not used and the caller parses the YAML.
#include "internal.hpp"

namespace smoothie_control::detail {

/**
 * Compact form of a parsed document. Empty when the document cannot be represented (source locations
 * that name more than one file); the caller then just does not keep it.
 */
std::optional<Bytes> compile_document(const JsonValue &value, const std::map<std::string, SourceLocation> &locations);

/**
 * The document stored in `bytes`, or empty when the bytes are truncated, malformed, nested deeper than
 * `limits` allows or carry trailing data. Never reads outside `bytes`.
 */
std::optional<YamlDocument> decompile_document(const Bytes &bytes, const Limits &limits);

} // namespace smoothie_control::detail
