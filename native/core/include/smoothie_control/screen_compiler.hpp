#pragma once
// Screen compiler library `sc_compiler` (plan docs/plan/2026-11-20-compiled-screens-plain-folders.md, section 3.8 and
// Task 3.3): one source YAML under `data/screens/src/` compiled for one target viewport into an SCPK v1 pack
// (screen_pack.hpp). The same code runs in the `sc-compile` CLI, the firmware's native compile backend, the Emscripten
// build for the browser and, later, the device compiler Wasm module.
//
// Paths are relative to `src/`: `<interface-folder>/<file>.yaml` or `shared/<...>.yaml`. References inside YAML (theme,
// frame, theme `extends`, navigation targets) name source paths relative to the interface folder, or `shared/...`.
//
// What the compiler reads (every read that returns bytes, except the source itself, becomes a pack dependency with its
// stamp and SHA-256): the interface's `package.yaml` (decides whether the source is the interface theme), the screen's own
// `theme:` and `frame:` documents, and a theme's `extends:` chain. Each is read to validate the reference; a missing
// one is the diagnostic `dependency_missing`. Navigation targets are recorded as links and never read.
#include <smoothie_control/core.hpp>
#include <smoothie_control/screen_pack.hpp>
#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace smoothie_control {
/** Size and modification time (seconds) as the caller's filesystem reports them. Named SourceStamp (not FileStamp) to
 *  stay distinct from the firmware's `platform::FileStamp`. */
struct SourceStamp { std::uint64_t size = 0; std::int64_t mtime = 0; };
struct SourceFile { std::string path; Bytes bytes; SourceStamp stamp; };
/** Returns the file at `path` (relative to `src/`), or nothing when it does not exist. */
using SourceReader = std::function<std::optional<SourceFile>(std::string_view path)>;
/** `line`/`column` are 1-based; 0 when the error has no source position. */
struct CompileDiagnostic { std::string path; std::uint32_t line = 0, column = 0; std::string code, message; };
struct CompileInput {
    std::string source_path;
    Viewport target;
    SourceReader read;
    /** Required: the component registry library kinds expand from (generated_component_registry() on the device). */
    const ComponentRegistry* registry = nullptr;
    Limits limits;
    /** Written as the header's stamp_origin: true for PC tools (the device hashes once, then restamps). */
    bool pc_stamps = false;
    /** Required: SHA-256 of the SCRG bytes behind `registry` (generated_registry_sha256_bytes() for the generated one).
     *  The compiler never names the generated registry itself: the browser engine build does not link it. */
    std::optional<std::array<std::uint8_t, 32>> registry_sha256;
    /** Identity of the compiler build (the Wasm module digest on the device); absent = compiler_identity_sha256(). */
    std::optional<std::array<std::uint8_t, 32>> compiler_sha256;
    /** Retain all viewport and density variants for a resizable consumer. The fixed target is ignored. */
    bool retain_adaptive_variants = false;
};
struct CompileResult { bool ok = false; Bytes pack; PackHeader header; std::vector<CompileDiagnostic> diagnostics; };

CompileResult compile_source(const CompileInput&);
/** Checks the full authored definitions and compiles a candidate from a private source overlay.
 * The reader supplies captured dependencies. No live source or cache is written. */
bool screen_edit_preserves_behavior(ScreenDefinition original, ScreenDefinition candidate, const Limits& limits);
CompileResult compile_screen_edit_preview(const CompileInput&, const Bytes& original, const Bytes& candidate);
/** On-device screen customization (section 3.11): the customized source bytes of customize_screen_yaml. */
Result<Bytes> customize_source(const Bytes& base, const Bytes& current, const ScreenCustomization&, const Limits&, const ComponentRegistry*);

/** Default compiler identity: SHA-256 of "smoothie-control screen compiler scpk <format> abi <kCompilerAbi>". Informational
 *  only (freshness never compares it); a build-time digest of the compiler sources replaces it with the Wasm builds. */
std::array<std::uint8_t, 32> compiler_identity_sha256();
/** SHA-256 of the generated SCRG registry as 32 bytes (generated_component_registry_binary_sha256 is hex). Defined beside
 *  the generated registry (generated_registry.cpp), so only builds that link it can call it. */
std::array<std::uint8_t, 32> generated_registry_sha256_bytes();
/** Resolves a reference written inside `source_path` to a path relative to `src/`: `shared/...` stays as it is, anything
 *  else is relative to the source's interface folder. Empty when it cannot be resolved (absolute, `..`, or a relative
 *  reference inside `shared/`, which depends on the interface displaying it). */
std::string resolve_source_reference(std::string_view source_path, std::string_view reference);
/** The `compiled/FORMAT` line: "scpk <format> abi <abi> registry <registry sha256 hex>". */
std::string compiled_format_line(const std::array<std::uint8_t, 32>& registry_sha256);
}
