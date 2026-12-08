// Screen compiler module installation during firmware updates (plan Task 6.7); see system_files.hpp.
#include "sc_platform/system_files.hpp"
#include <mbedtls/sha256.h>
#include <algorithm>
#include <cstring>

namespace smoothie_control::platform {
namespace {
constexpr size_t kMaxModuleBytes = 2u << 20;  // the system_tool module limit (plan §3.8)
bool lower_hex(std::string_view text) { return text.find_first_not_of("0123456789abcdef") == std::string_view::npos; }
}  // namespace

void CompilerMarkerScanner::feed(const uint8_t* bytes, size_t size) {
    if (found_ || !size) return;
    const size_t prefix = sizeof(kCompilerMarkerPrefix) - 1;
    const size_t longest = prefix + 3 + 1 + 64;  // up to three ABI digits, ':' and the digest
    tail_.append(reinterpret_cast<const char*>(bytes), size);
    size_t keep_from = tail_.size() > longest ? tail_.size() - longest : 0;  // what could still begin a marker
    for (size_t at = tail_.find(kCompilerMarkerPrefix); at != std::string::npos; at = tail_.find(kCompilerMarkerPrefix, at + 1)) {
        size_t end = at + prefix, digits = 0;
        while (digits < 3 && end < tail_.size() && tail_[end] >= '0' && tail_[end] <= '9') { ++end; ++digits; }
        if (end >= tail_.size() || (digits < 3 && end + 1 + 64 > tail_.size() && tail_[end] >= '0' && tail_[end] <= '9')) {
            keep_from = std::min(keep_from, at);  // incomplete: wait for more bytes
            break;
        }
        if (!digits || tail_[end] != ':') continue;
        if (end + 1 + 64 > tail_.size()) { keep_from = std::min(keep_from, at); break; }
        const auto digest = tail_.substr(end + 1, 64);
        if (!lower_hex(digest)) continue;
        found_ = CompilerRequirement{unsigned(std::stoul(tail_.substr(at + prefix, digits))), digest};
        tail_.clear();
        return;
    }
    tail_.erase(0, keep_from);
}

namespace {
// Private: sc_platform's sha256_hex lives in storage/volume.cpp, which the update host tests do not link.
std::string module_sha256(const uint8_t* bytes, size_t size) {
    uint8_t digest[32]{};
    if (mbedtls_sha256(bytes, size, digest, 0) != 0) return {};
    static const char* hex = "0123456789abcdef";
    std::string out;
    for (auto b : digest) { out += hex[b >> 4]; out += hex[b & 15]; }
    return out;
}
}  // namespace

Result<SystemFilesOutcome> install_system_files(ContentStore& store, const CompilerRequirement& requirement,
                                                const std::optional<ContentPath>& bundle_module) {
    using R = Result<SystemFilesOutcome>;
    const ContentPath target{ContentRoot::sd, requirement.relative()};
    // At most two module-sized buffers at once (the module and, briefly, its readback); compared by digest.
    {
        std::vector<uint8_t> current;
        if (store.read(target, kMaxModuleBytes, current).ok() && module_sha256(current.data(), current.size()) == requirement.sha256)
            return R::success({false});
    }
    if (!bundle_module)
        return R::failure(sc_error("compiler_missing_in_update", "The update brings no " + requirement.relative() +
                                                                    " and the SD card holds no module with SHA-256 " + requirement.sha256));
    std::vector<uint8_t> module;
    if (auto s = store.read(*bundle_module, kMaxModuleBytes, module); !s.ok())
        return R::failure(sc_error("compiler_missing_in_update", "Cannot read the update's compiler module " + bundle_module->relative + ": " + s.code));
    if (module_sha256(module.data(), module.size()) != requirement.sha256)
        return R::failure(sc_error("system_file_digest_mismatch", "The update's compiler module " + bundle_module->relative +
                                                                     " does not have the SHA-256 the new firmware pins (" + requirement.sha256 + ")"));
    if (auto s = store.write_atomic(target, module, ChangeOrigin::import); !s.ok()) return R::failure(sc_error(s.code, s.message));
    module.clear();
    module.shrink_to_fit();
    std::vector<uint8_t> back;
    if (auto s = store.read(target, kMaxModuleBytes, back); !s.ok() || module_sha256(back.data(), back.size()) != requirement.sha256)
        return R::failure(sc_error("system_file_digest_mismatch", "The installed " + requirement.relative() + " did not read back intact"));
    return R::success({true});
}
}  // namespace smoothie_control::platform
