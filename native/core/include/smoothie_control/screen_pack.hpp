#pragma once
// Compiled screen pack "SCPK" v1 (plan docs/plan/2026-11-20-compiled-screens-plain-folders.md section 3.4).
//
// One pack = one source YAML compiled for a fixed viewport or with all adaptive variants retained.
// Layout (all integers little-endian):
//   fixed header (64 bytes) | variable header | string table | body
// The string table precedes the body so a header-only read (target, source path, dependency paths, links) needs no body
// bytes. `body_sha256` covers the string table and the body (everything after the header), so a torn or truncated
// write of either is detected; restamping rewrites the header only and never changes those bytes.
//
// Decoding fails closed: every offset, count, string index, enum value, record tag and nesting level is checked against
// the pack and against `Limits` before anything is allocated, and any violation is a Result failure whose ScError code
// is a pack code (`pack_truncated`, `pack_magic`, `pack_version`, `pack_abi`, `pack_kind`, `pack_layout`, `pack_string`,
// `pack_body_digest`, `pack_record`, `pack_limits`) with the byte offset in `details["offset"]` (see `pack_error`).
// Encoding is deterministic: the same input always yields byte-identical output.
#include <smoothie_control/contracts.hpp>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace smoothie_control {
inline constexpr std::uint16_t kPackFormatVersion = 5;
/** Bump on any change to body semantics: the field lists in screen_pack.cpp mirror contracts.hpp declaration order. */
inline constexpr std::uint32_t kCompilerAbi = 5;  // 5: theme backdrop, brackets, text shadows, backdrop blur, text letter spacing/case (2026-12-11)
inline constexpr char kAdaptivePackTarget[] = "adaptive";
enum class PackKind : std::uint8_t { screen = 1, theme = 2, library = 5 };   // 3, 4 reserved (metadata stays YAML)
struct PackStamp { std::uint64_t size = 0; std::int64_t mtime = 0; std::array<std::uint8_t, 32> sha256{}; };
struct PackDependency { std::string path; PackStamp stamp; };
/** `pc_stamps` is the header's stamp_origin (true = written by a PC tool; the device hashes once, then restamps). */
struct PackHeader { PackKind kind = PackKind::screen; bool pc_stamps = false; std::array<std::uint8_t, 32> registry_sha256{}, compiler_sha256{}; std::string target; std::string source_path; PackStamp source;
                    std::vector<PackDependency> dependencies; std::vector<std::string> links; };
struct PackError { std::string code; std::uint32_t offset = 0; };
/** The theme body type: the core's decoded theme is `ThemeTokens` (the plan's name is kept as an alias). */
using ThemeDefinition = ThemeTokens;

/** Header and string table only (the body may be absent): cheap freshness checks. */
Result<PackHeader> read_pack_header(const std::uint8_t* data, std::size_t size, const Limits&);
Result<std::shared_ptr<const ScreenDefinition>> decode_screen_pack(const std::uint8_t*, std::size_t, const Limits&);
struct AdaptiveScreenPackAdmission {
    // Source and dependencies identify the host's effective package revision.
    // The expected pack digest comes from a trusted index, separately from the pack.
    ContentPath source_path;
    std::string expected_pack_sha256;
    std::array<std::uint8_t, 32> registry_sha256{};
    std::map<ContentPath, PackStamp> dependencies;
};
struct AdaptiveScreenPackReply {
    Bytes bytes;
    AdaptiveScreenPackAdmission admission;
};
Result<std::shared_ptr<const ScreenDefinition>> admit_adaptive_screen_pack(
    const Bytes& pack, const Bytes& effective_source, const AdaptiveScreenPackAdmission&, const Limits&);
Result<ThemeDefinition> decode_theme_pack(const std::uint8_t*, std::size_t, const Limits&);
/** The pack kind comes from the body type; `header.kind` is ignored. A library body has no decoded type yet (Task 3.3). */
Bytes encode_pack(const PackHeader&, const ScreenDefinition&);
Bytes encode_pack(const PackHeader&, const ThemeDefinition&);
/** New source/dependency stamps with the same string table and body (stamp_origin becomes device). Every dependency path
 *  must already be in the pack's string table; an invalid pack or an unknown path returns an empty result. */
Bytes restamp_pack(const Bytes& pack, const PackStamp& source, const std::vector<PackDependency>& deps);
/** `round-<diameter>` or `rect-<width>x<height>` (plan assumption A2). */
std::string target_key(const Viewport&);
/** The pack code and byte offset carried by a decoder failure. */
PackError pack_error(const ScError&);

/** Field-wise deep equality (shared component parts and draw lists compare by value). */
bool operator==(const ScreenDefinition&, const ScreenDefinition&);
inline bool operator!=(const ScreenDefinition& a, const ScreenDefinition& b) { return !(a == b); }
bool operator==(const ThemeTokens&, const ThemeTokens&);
inline bool operator!=(const ThemeTokens& a, const ThemeTokens& b) { return !(a == b); }
}
