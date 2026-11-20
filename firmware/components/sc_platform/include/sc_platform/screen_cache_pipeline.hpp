#pragma once

#include "sc_platform/screen_cache_auth.hpp"
#include "sc_platform/screen_cache_files.hpp"
#include "sc_platform/storage.hpp"
#include <smoothie_control/contracts.hpp>
#include <algorithm>
#include <functional>
#include <utility>

namespace smoothie_control::platform {
// The caller must supply the FileInfo produced by a successful, manifest-verified
// inspection. Cache records are disposable and can never replace source checks.
class ScreenCachePipeline {
public:
    using Reader = std::function<bool(const std::string&, std::size_t, Bytes&)>;
    using Writer = std::function<bool(const std::string&, const Bytes&)>;
    ScreenCachePipeline(ScreenCacheKey key, std::string engine, std::size_t budget,
                        Reader reader, Writer writer)
        : key_(key), engine_(std::move(engine)),
          budget_(std::min(budget, ScreenCacheFiles::max_entry_bytes)),
          reader_(std::move(reader)), writer_(std::move(writer)) {}

    bool load(const std::string& revision, const FileRecord& declared,
              const FileInfo& verified, Bytes& out) const try {
        out.clear();
        const auto name = record_name(revision, declared, verified);
        if (name.empty() || !reader_) return false;
        for (std::size_t i = 0; i < ScreenCacheFiles::candidates; ++i) {
            Bytes record;
            if (!reader_(name, i, record) || record.size() > budget_) continue;
            if (screen_cache_open(key_, name, record, out)) return true;
        }
        out.clear();
        return false;
    } catch (...) {
        out.clear();
        return false;
    }
    bool publish(const std::string& revision, const FileRecord& declared,
                 const FileInfo& verified, const Bytes& envelope) const try {
        const auto name = record_name(revision, declared, verified);
        if (name.empty() || !writer_) return false;
        Bytes record;
        return screen_cache_seal(key_, name, envelope, record) &&
               record.size() <= budget_ && writer_(name, record);
    } catch (...) {
        return false;
    }
private:
    std::string record_name(const std::string& revision, const FileRecord& declared,
                            const FileInfo& verified) const {
        if (verified.path != declared.path || verified.bytes != declared.byte_length ||
            verified.document.size() != verified.bytes || verified.sha256 != declared.sha256 ||
            declared.sha256.size() != 64 ||
            declared.sha256.find_first_not_of("0123456789abcdef") != std::string::npos)
            return {};
        return screen_cache_record_name(key_, revision, verified.path, verified.sha256, engine_);
    }
    ScreenCacheKey key_;
    std::string engine_;
    std::size_t budget_;
    Reader reader_;
    Writer writer_;
};
}
