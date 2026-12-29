#pragma once
// Pure helpers for the web console's raw file download endpoint (GET /f?p=<path>[&dl=1]): percent-decoding, path
// validation, single-range "Range" parsing and Content-Type lookup. No ESP-IDF dependency, so host tests cover them.
#include "sd_shell.hpp"
#include <cstdint>
#include <string>

namespace smoothie_control::platform {
namespace http_file {

// Decodes %XX escapes. '+' stays a plus (paths may contain it; encodeURIComponent writes it as %2B anyway).
// Rejects malformed escapes and any NUL byte (including %00). Returns false on failure.
inline bool percent_decode(const std::string& in, std::string& out) {
    out.clear();
    auto hex = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (size_t i = 0; i < in.size(); ++i) {
        char c = in[i];
        if (c == '%') {
            if (i + 2 >= in.size()) return false;
            const int h = hex(in[i + 1]), l = hex(in[i + 2]);
            if (h < 0 || l < 0) return false;
            c = char((h << 4) | l);
            i += 2;
        }
        if (c == '\0') return false;
        out.push_back(c);
    }
    return true;
}

// The same rule the serial/HTTP "fs" shell applies: absolute, no "//", no "." or ".." component, only
// [A-Za-z0-9/._+~-], at most 120 characters. Anything else is a 400, so this endpoint reaches exactly the files "fs cat" can.
inline bool valid_path(const std::string& p) { return SdShell::valid_path(p); }

// One download owns one reusable block. Only the scheduler accesses storage,
// and only the HTTP task sends bytes. Neither holds a mount guard across a send.
class Download {
public:
    static constexpr size_t block_size = 4096;
    explicit Download(const std::string& path) {
        if (!valid_path(path) || path == "/") return;
        source_.relative = path.substr(1);
        if (source_.relative.back() == '/') source_.relative.pop_back();
    }
    uint64_t size() const { return stamp_.size; }
    // Pair range replies with the volume and modification time that supplied them.
    std::string stamp() const { return std::to_string(generation_) + "-" + std::to_string(stamp_.mtime); }
    bool missing() const { return missing_; }
    const std::vector<uint8_t>& data() const { return data_; }

    // Before sending headers, submit once without a range to get the file stamp.
    // Later submissions must each specify an exact, bounded range.
    bool range(uint64_t offset, size_t count) {
        count_ = 0;
        if (!opened_ || !count || count > block_size || offset >= size() || count > size() - offset)
            return false;
        offset_ = offset;
        count_ = count;
        return true;
    }

    bool service(ContentFiles& files) {
        if (source_.relative.empty()) { missing_ = true; return false; }
        const auto generation = files.generation(source_.root);
        if (!opened_) {
            bool directory = false;
            const auto status = files.inspect(source_, stamp_, directory);
            missing_ = directory || status.code == "content_not_found";
            generation_ = generation;
            opened_ = status.ok() && !directory && generation == files.generation(source_.root);
            return opened_;
        }
        const auto count = count_;
        count_ = 0;
        // Leave the previous buffer sized until read_range_if overwrites it.
        // Clearing first would zero-fill each full block before reading it.
        if (!count || generation != generation_ ||
            !files.read_range_if(source_, offset_, count, data_, &stamp_).ok() ||
            data_.size() != count || generation_ != files.generation(source_.root)) {
            data_.clear();
            return false;
        }
        return true;
    }

private:
    ContentPath source_;
    FileStamp stamp_;
    uint64_t generation_ = 0, offset_ = 0;
    size_t count_ = 0;
    bool opened_ = false, missing_ = false;
    std::vector<uint8_t> data_;
};

enum class RangeKind { none, partial, unsatisfiable };
struct Range { RangeKind kind = RangeKind::none; uint64_t first = 0; uint64_t last = 0; };  // inclusive offsets when partial

// Parses one "Range" header value against a file of `size` bytes.
//  - absent/empty, not "bytes=", malformed, or multi-range ("a-b,c-d"): kind none (RFC 7233 lets a server ignore a Range
//    header it does not support; the caller answers 200 with the whole file).
//  - "a-b", "a-", "-n": partial, with last clamped to size-1 and "-n" larger than the file meaning the whole file.
//  - first >= size, "-0", or any range on an empty file: unsatisfiable (416).
inline Range parse_range(std::string_view header, uint64_t size) {
    Range r;
    constexpr std::string_view prefix = "bytes=";
    if (header.compare(0, prefix.size(), prefix) != 0) return r;
    const auto spec = header.substr(prefix.size());
    if (spec.empty() || spec.find(',') != std::string::npos) return r;
    const auto dash = spec.find('-');
    if (dash == std::string::npos || spec.find('-', dash + 1) != std::string::npos) return r;
    auto number = [](std::string_view s, uint64_t& v) {
        if (s.empty() || s.size() > 15) return false;
        v = 0;
        for (char c : s) { if (c < '0' || c > '9') return false; v = v * 10 + uint64_t(c - '0'); }
        return true;
    };
    const auto a = spec.substr(0, dash), b = spec.substr(dash + 1);
    uint64_t first = 0, last = 0;
    if (a.empty()) {  // suffix range: last n bytes
        uint64_t n;
        if (!number(b, n)) return r;
        if (n == 0 || size == 0) { r.kind = RangeKind::unsatisfiable; return r; }
        first = n >= size ? 0 : size - n;
        last = size - 1;
    } else {
        if (!number(a, first)) return r;
        if (b.empty()) last = size ? size - 1 : 0;
        else { if (!number(b, last) || last < first) return r; }  // "5-3" is invalid, so ignored
        if (first >= size) { r.kind = RangeKind::unsatisfiable; return r; }
        if (last >= size) last = size - 1;
    }
    r.kind = RangeKind::partial; r.first = first; r.last = last;
    return r;
}

struct Mime { const char* type; bool text; };
inline Mime mime_for(const std::string& path) {
    const auto dot = path.rfind('.');
    const auto slash = path.rfind('/');
    std::string ext;
    if (dot != std::string::npos && (slash == std::string::npos || dot > slash)) {
        for (size_t i = dot + 1; i < path.size(); ++i) ext.push_back(char(tolower((unsigned char)path[i])));
    }
    struct Row { const char* ext; const char* type; bool text; };
    static const Row rows[] = {
        {"png", "image/png", false}, {"jpg", "image/jpeg", false}, {"jpeg", "image/jpeg", false}, {"gif", "image/gif", false},
        {"webp", "image/webp", false}, {"bmp", "image/bmp", false}, {"svg", "image/svg+xml", false}, {"ico", "image/x-icon", false},
        {"mp4", "video/mp4", false}, {"webm", "video/webm", false}, {"mov", "video/quicktime", false}, {"ogv", "video/ogg", false},
        {"mp3", "audio/mpeg", false}, {"wav", "audio/wav", false}, {"ogg", "audio/ogg", false}, {"flac", "audio/flac", false},
        {"pdf", "application/pdf", false},
        {"html", "text/html", true}, {"htm", "text/html", true}, {"css", "text/css", true}, {"js", "text/javascript", true},
        {"json", "application/json", true}, {"yaml", "text/yaml", true}, {"yml", "text/yaml", true}, {"md", "text/markdown", true},
        {"txt", "text/plain", true}, {"log", "text/plain", true}, {"ini", "text/plain", true}, {"conf", "text/plain", true},
        {"gcode", "text/plain", true},
        {"ttf", "font/ttf", false}, {"otf", "font/otf", false}, {"woff", "font/woff", false}, {"woff2", "font/woff2", false},
    };
    for (const auto& row : rows) if (ext == row.ext) return {row.type, row.text};
    return {"application/octet-stream", false};
}
// Content-Type header value: text types get "; charset=utf-8".
inline std::string content_type(const std::string& path) {
    const auto m = mime_for(path);
    return std::string(m.type) + (m.text ? "; charset=utf-8" : "");
}
}  // namespace http_file
}  // namespace smoothie_control::platform
