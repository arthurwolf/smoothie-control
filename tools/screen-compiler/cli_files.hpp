#pragma once
#include <smoothie_control/screen_compiler.hpp>
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <sys/stat.h>

namespace smoothie_control::compiler_cli::files {
namespace fs = std::filesystem;

// The same relative path selects both an input and the pack to replace or
// remove. Validate it before either operation, including --only failures.
inline bool relative_member(std::string_view path) {
    if (path.empty() || path.front() == '/' || path.back() == '/' ||
        path.find_first_of("\\:") != path.npos || path.find('\0') != path.npos) return false;
    while (!path.empty()) {
        const auto slash = path.find('/');
        const auto name = path.substr(0, slash);
        if (name.empty() || name == "." || name == "..") return false;
        if (slash == path.npos) break;
        path.remove_prefix(slash + 1);
    }
    return true;
}

inline bool list_sources(const fs::path& root, std::vector<std::string>& out) {
    std::error_code ec;
    fs::recursive_directory_iterator it(root, ec), end;
    for (; !ec && it != end; it.increment(ec)) {
        const auto name = it->path().filename().string();
        if (name.empty() || name.front() == '.') {
            it.disable_recursion_pending();
            continue;
        }
        if (it->is_symlink(ec) || ec) return false;
        const auto extension = it->path().extension();
        if (extension != ".yaml" && extension != ".yml") continue;
        if (name == "package.yaml" || name == "interface.yaml" || name == "config.yaml") continue;
        if (!it->is_regular_file(ec)) {
            if (ec) return false;
            continue;
        }
        // The iterator already yielded a descendant. Avoid canonicalizing
        // both sides and walking every parent again for each screen.
        auto path = it->path().lexically_relative(root).generic_string();
        if (!relative_member(path)) return false;
        out.push_back(std::move(path));
    }
    if (ec) return false;
    std::sort(out.begin(), out.end());
    return true;
}

struct CloseFile {
    void operator()(std::FILE* stream) const { std::fclose(stream); }
};
using File = std::unique_ptr<std::FILE, CloseFile>;
inline std::optional<SourceFile> read_source(const fs::path& root, std::string_view path) {
    if (!relative_member(path)) return std::nullopt;
    const auto file = root / path;
    struct stat st {};
    if (::lstat(file.c_str(), &st) != 0 || !S_ISREG(st.st_mode) || st.st_size < 0 ||
        std::uint64_t(st.st_size) > Limits{}.max_package_bytes) return std::nullopt;
    File stream(std::fopen(file.c_str(), "rb"));
    if (!stream) return std::nullopt;
    Bytes bytes(static_cast<size_t>(st.st_size));
    if (!bytes.empty() && std::fread(bytes.data(), 1, bytes.size(), stream.get()) != bytes.size()) return std::nullopt;
    struct stat after {};
    if (::fstat(::fileno(stream.get()), &after) != 0 || st.st_dev != after.st_dev ||
        st.st_ino != after.st_ino || st.st_size != after.st_size || st.st_mtime != after.st_mtime)
        return std::nullopt;
    return SourceFile{std::string(path), std::move(bytes), {std::uint64_t(st.st_size), std::int64_t(st.st_mtime)}};
}

template<class Buffer>
bool unchanged(const fs::path& path, const Buffer& bytes) {
    struct stat st {};
    if (::lstat(path.c_str(), &st) != 0 || !S_ISREG(st.st_mode) || std::uint64_t(st.st_size) != bytes.size())
        return false;
    File input(std::fopen(path.c_str(), "rb"));
    if (!input) return false;
    unsigned char block[8192];
    for (size_t offset = 0; offset < bytes.size();) {
        const size_t count = std::min(sizeof(block), bytes.size() - offset);
        if (std::fread(block, 1, count, input.get()) != count ||
            std::memcmp(block, bytes.data() + offset, count) != 0) return false;
        offset += count;
    }
    return std::fgetc(input.get()) == EOF && !std::ferror(input.get());
}

template<class Buffer>
bool write_atomic(const fs::path& path, const Buffer& bytes) {
    if (unchanged(path, bytes)) return true;
    std::error_code ec;
    fs::create_directories(path.parent_path(), ec);
    if (ec) return false;
    const auto prefix = "." + path.filename().string() + ".sc-tmp.";
    for (unsigned attempt = 0; attempt < 32; ++attempt) {
        const auto temp = path.parent_path() / (prefix + std::to_string(attempt));
        auto* output = std::fopen(temp.c_str(), "wbx");
        if (!output) {
            if (errno == EEXIST) continue;
            return false;
        }
        const bool complete = bytes.empty() || std::fwrite(bytes.data(), 1, bytes.size(), output) == bytes.size();
        if (std::fclose(output) == 0 && complete) {
            fs::rename(temp, path, ec);
            if (!ec) return true;
        }
        fs::remove(temp, ec);
        return false;
    }
    return false;
}
} // namespace smoothie_control::compiler_cli::files
