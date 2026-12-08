#pragma once
// Firmware updates install the screen compiler module the new image pins (plan
// docs/plan/2026-11-20-compiled-screens-plain-folders.md §3.8 and Task 6.7).
//
// A firmware built with CONFIG_SC_SCREEN_COMPILER_WASM carries the marker
// "SC-SCREEN-COMPILER:v<ABI>:<64 hex SHA-256>" in its read-only data. Before the staged image is selected for boot, the
// update finds that marker in the staged bytes and makes sure data/system/screen-compiler-v<ABI>.wasm on the SD card has
// exactly that digest: kept when it already does, otherwise installed from the update bundle (the module file shipped
// beside the image) with write_atomic (origin import) and read back. A missing or different module aborts the update
// before activation. Files of another ABI keep their own names, so a rollback image still finds its compiler.
#include "sc_platform/content_files.hpp"
#include <optional>
#include <string>
#include <string_view>

namespace smoothie_control::platform {
inline constexpr char kCompilerMarkerPrefix[] = "SC-SCREEN-COMPILER:v";

struct CompilerRequirement {
    unsigned abi = 0;
    std::string sha256;  // lower-case hex
    std::string relative() const { return "data/system/screen-compiler-v" + std::to_string(abi) + ".wasm"; }
};

/** Incremental scan of an image for the marker (chunks may split it). */
class CompilerMarkerScanner {
public:
    void feed(const uint8_t* bytes, size_t size);
    /** The first well-formed marker seen, if any. */
    const std::optional<CompilerRequirement>& found() const { return found_; }

private:
    std::string tail_;
    std::optional<CompilerRequirement> found_;
};


struct SystemFilesOutcome {
    bool installed = false;  // false: the card already held the module
};
/** Makes `store` hold the required module (see the header comment). `bundle_module` is the module file of the update
 *  bundle; empty when the update brought none. Errors: compiler_missing_in_update, system_file_digest_mismatch, and
 *  storage errors from the store. */
Result<SystemFilesOutcome> install_system_files(ContentStore& store, const CompilerRequirement& requirement,
                                                const std::optional<ContentPath>& bundle_module);
}  // namespace smoothie_control::platform
