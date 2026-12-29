#include "sc_platform/builtin_content.hpp"
#include "sc_platform/builtin_demo.hpp"
#include "sc_platform/content_files.hpp"
#include "sc_platform/storage.hpp"
#include <mbedtls/sha256.h>
namespace smoothie_control::platform {
bool builtin_content_available() { return builtin_file("package.yaml") != nullptr; }
Status list_builtin_files(size_t max_files, std::vector<std::string>& paths) {
    paths.clear();
    size_t count = 0;
    const auto* files = builtin_files(count);
    if (count > max_files) return {"resource_limit", "Internal package inventory bound"};
    paths.reserve(count);
    for (size_t i = 0; i < count; ++i) paths.emplace_back(files[i].path);
    return {};
}
Status read_builtin_file(const std::string& path, size_t limit, Bytes& out, const Operation* operation,
                         std::string* sha256) {
    out.clear();
    auto valid = check_content_relative(path);
    if (!valid.ok()) return valid;
    // builtin_file compares bytes exactly, so a differently cased spelling is missing, not folded.
    const auto* member = builtin_file(path.c_str());
    if (!member) return {"storage_path_missing", "Internal package member not found"};
    if (member->bytes > limit) return {"resource_limit", "Internal package member bound"};
    if (operation && (operation->cancelled() || operation->expired()))
        return {"cancelled", "Internal package read retired"};
    // The caller supplies the output buffer. Reuse its capacity across
    // repeated reads and never expose bytes that failed verification.
    out.resize(member->bytes);
    if (!builtin_unpack(*member, out.data(), out.size())) {
        out.clear();
        return {"content_decode_failed", "Internal package decompression"};
    }
    std::array<uint8_t, 32> digest{};
    if (mbedtls_sha256(out.data(), out.size(), digest.data(), 0) != 0 || digest != member->sha256) {
        out.clear();
        return {"content_digest_mismatch", "Internal flash member integrity"};
    }
    if (sha256) *sha256 = format_sha256(digest);
    return {};
}
}
