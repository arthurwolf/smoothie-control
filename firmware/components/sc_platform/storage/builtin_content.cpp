#include "sc_platform/builtin_content.hpp"
#include "sc_platform/builtin_demo.hpp"
#include "sc_platform/content_files.hpp"
#include "sc_platform/storage.hpp"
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
    Bytes decoded(member->bytes);
    if (!builtin_unpack(*member, decoded.data(), decoded.size()))
        return {"content_decode_failed", "Internal package decompression"};
    auto digest = sha256_hex(decoded.data(), decoded.size());
    if (digest != member->sha256) return {"content_digest_mismatch", "Internal flash member integrity"};
    out = std::move(decoded);
    if (sha256) *sha256 = std::move(digest);
    return {};
}
}
