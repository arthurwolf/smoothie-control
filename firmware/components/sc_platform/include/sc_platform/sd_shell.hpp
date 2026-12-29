#pragma once
// Serial "shell" over the debug console for the SD card: list, read, write, mkdir, rm, mv, crc.
// Needed on boards whose only link is a UART bridge (CrowPanel 5-inch), where USB mass storage
// cannot move files. Every read and write goes through ContentFiles (plan Task 1.8), so edits made
// here emit ChangeEvents (origin shell for the serial console, web for POST /api/cmd) and drop
// stale compiled packs like any other writer. Every request is one line, every reply one line.
// Paths are absolute inside the card ("/data/screens/src/cnc/home.yaml"), contain no spaces and no "..".
// A put streams into a private temporary file; the file appears at its name on "close" (or on the
// next non-put command). The optional first-chunk size and CRC guard publication.
#include "base.hpp"
#include "transfer_base64.hpp"
#include "content_files.hpp"
#include <algorithm>
#include <charconv>
#include <cctype>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <functional>
#include <sys/time.h>
#include <ctime>

namespace smoothie_control::platform {
class SdShell {
public:
    // Optional free-space provider (total, free bytes).
    using SpaceProvider = std::function<bool(uint64_t&, uint64_t&)>;
    static constexpr size_t max_chunk_bytes = 1536;  // the serial client sends at most 180 (256-character request line); the HTTP console sends larger chunks
    static constexpr size_t max_reply_chars = 900;  // ls reply budget (serial-safe)
    static constexpr size_t max_http_reply_chars = 3600;
    static constexpr size_t max_copy_bytes = 65536;  // one cp slice
    static constexpr size_t max_list_entries = 4096;

    explicit SdShell(ContentFiles& files, SpaceProvider space = {}) : files_(files), space_(std::move(space)) {}
    ~SdShell() { put_.abort(); copy_.abort(); }

    // Returns an empty string when the request is not an fs command.
    // args[0] is the request label supplied by the console; the command name follows it.
    // origin: ChangeOrigin::shell for the serial console, ChangeOrigin::web for the HTTP console.
    std::string command(const std::vector<std::string>& request, ChangeOrigin origin = ChangeOrigin::shell) {
        if (request.size() < 3 || request[1] != "fs") return {};
        const auto& op = request[2];
        origin_ = origin;
        if (op != "put" && op != "close") {
            const auto committed = close_write();
            if (!committed.ok()) return reply_error(committed);
        }
        return dispatch(request);
    }
    // Publishes the file being written by put (no-op when none is open).
    Status close_write() {
        if (!put_.open()) return {};
        put_last_.clear();
        if (checked_put_ && put_crc_ != expected_crc_) {
            put_.abort();
            return Status::failure("content_crc_mismatch", "Upload checksum does not match");
        }
        return put_.commit();
    }

    // SD uses FAT. Shell paths are ASCII, and a spelling that differs
    // only by case can name the very file being copied.
    static bool same_path(std::string_view left, std::string_view right) {
        if (left.size() != right.size()) return false;
        for (size_t i = 0; i < left.size(); ++i)
            if (tolower(static_cast<unsigned char>(left[i])) != tolower(static_cast<unsigned char>(right[i]))) return false;
        return true;
    }
    static bool valid_path(std::string_view p) {
        if (p.empty() || p[0] != '/' || p.size() > 120) return false;
        if (p.find("//") != std::string::npos) return false;
        for (unsigned char c : p)
            if (!(isalnum(c) || c == '/' || c == '.' || c == '_' || c == '-' || c == '+' || c == '~')) return false;
        size_t i = 0;
        while (i < p.size()) {  // reject "." and ".." components
            const auto j = p.find('/', i);
            const auto part = p.substr(i, (j == std::string::npos ? p.size() : j) - i);
            if (part == "." || part == "..") return false;
            if (j == std::string::npos) break;
            i = j + 1;
        }
        return true;
    }
    static uint32_t crc32_update(uint32_t crc, const uint8_t* d, size_t n) {
        // Four reflected CRC-32 steps per lookup, with just 64 bytes of constants.
        static constexpr uint32_t nibble[] = {
            0x00000000u, 0x1db71064u, 0x3b6e20c8u, 0x26d930acu,
            0x76dc4190u, 0x6b6b51f4u, 0x4db26158u, 0x5005713cu,
            0xedb88320u, 0xf00f9344u, 0xd6d6a3e8u, 0xcb61b38cu,
            0x9b64c2b0u, 0x86d3d2d4u, 0xa00ae278u, 0xbdbdf21cu
        };
        crc = ~crc;
        while (n--) {
            crc ^= *d++;
            crc = (crc >> 4) ^ nibble[crc & 15];
            crc = (crc >> 4) ^ nibble[crc & 15];
        }
        return ~crc;
    }
    static std::string b64_encode(const uint8_t* d, size_t n) {
        static const char t[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        std::string out;
        out.reserve((n + 2) / 3 * 4);
        for (size_t i = 0; i < n; i += 3) {
            uint32_t v = d[i] << 16 | (i + 1 < n ? d[i + 1] << 8 : 0) | (i + 2 < n ? d[i + 2] : 0);
            out += t[v >> 18 & 63]; out += t[v >> 12 & 63];
            out += i + 1 < n ? t[v >> 6 & 63] : '='; out += i + 2 < n ? t[v & 63] : '=';
        }
        return out;
    }
    static bool b64_decode(const std::string& s, std::vector<uint8_t>& out) {
        return decode_transfer_base64(s, out);
    }

private:
    ContentFiles& files_;
    SpaceProvider space_;
    ChangeOrigin origin_ = ChangeOrigin::shell;
    ContentWriteSession put_;      // file being written by put; committed by close
    std::vector<uint8_t> put_last_;  // last chunk, so a resent chunk is acknowledged without writing twice
    uint64_t put_last_offset_ = 0;
    bool checked_put_ = false;
    uint32_t put_crc_ = 0, expected_crc_ = 0;
    ContentPath copy_source_;
    FileStamp copy_stamp_;
    ContentWriteSession copy_;     // destination of a multi-slice cp; committed after the last slice

    static bool number(std::string_view s, uint64_t& out) {
        if (s.empty() || s.size() > 12) return false;
        const auto parsed = std::from_chars(s.data(), s.data() + s.size(), out);
        return parsed.ec == std::errc{} && parsed.ptr == s.data() + s.size();
    }
    static std::string err(const char* what) { return std::string("ERR ") + what; }
    static std::string reply_error(const Status& status) {
        if (status.code == "content_not_found") return "ERR missing";
        if (status.code == "content_path_invalid") return "ERR syntax";
        if (status.code == "content_is_directory") return "ERR not_a_file";
        return "ERR " + status.code;
    }
    // "/a/b" -> {sd, "a/b"}; "/" -> {sd, ""} (the card root).
    static ContentPath card(const std::string& p) {
        std::string relative = p.substr(1);
        if (!relative.empty() && relative.back() == '/') relative.pop_back();
        return {ContentRoot::sd, relative};
    }

    std::string dispatch(const std::vector<std::string>& request) {
        const auto& op = request[2];
        auto path = [&](size_t i, ContentPath& out) { if (request.size() <= i || !valid_path(request[i])) return false; out = card(request[i]); return true; };
        ContentPath p, q;
        if (op == "df") {
            uint64_t total = 0, freeb = 0;
            if (!space_ || !space_(total, freeb)) return err("unsupported");
            return "OK total=" + std::to_string(total) + " free=" + std::to_string(freeb);
        }
        if (op == "settime") {  // sets the clock once when it is unset, so new files get real dates
            uint64_t t; if (request.size() != 4 || !number(request[3], t) || t < 1700000000ull || t > 4000000000ull) return err("syntax");
            if (time(nullptr) >= 1700000000) return "OK already_set";
            struct timeval tv; tv.tv_sec = static_cast<time_t>(t); tv.tv_usec = 0;
            return settimeofday(&tv, nullptr) ? err("settime") : std::string("OK set");
        }
        if (op == "stat") {
            if (request.size() != 4 || !path(3, p)) return err("syntax");
            if (p.relative.empty()) return "OK d 0 0";
            bool directory = false; FileStamp st;
            if (auto s = files_.inspect(p, st, directory); !s.ok()) return reply_error(s);
            return std::string("OK ") + (directory ? "d 0 " : "f " + std::to_string(st.size) + " ") + std::to_string(st.mtime);
        }
        if (op == "ls") {
            if (request.size() < 4 || request.size() > 6 || !path(3, p)) return err("syntax");
            uint64_t start = 0, budget = max_reply_chars;  // optional START and reply-size budget (the HTTP console asks for bigger pages)
            if (request.size() >= 5 && !number(request[4], start)) return err("syntax");
            if (request.size() == 6 && (!number(request[5], budget) || budget < 100 || budget > max_http_reply_chars)) return err("syntax");
            if (start > max_list_entries) return err("syntax");
            size_t total = 0, next = size_t(start);
            std::string body;
            const auto result = files_.visit_page(p, max_list_entries, next, total, [&](const StampedDirectoryEntry& entry) {
                const auto item = entry.name + (entry.is_directory ? ":d:0:" : ":f:" + std::to_string(entry.stamp.size) + ":")
                                + std::to_string(entry.stamp.mtime) + ";";
                // Include the separator and continuation cursor in the reply budget.
                const size_t header = 10 + std::to_string(total).size()
                                    + (next + 1 < total ? 6 + std::to_string(next + 1).size() : 0);
                if (header + body.size() + item.size() > budget) return false;
                body += item;
                ++next;
                return true;
            });
            if (!result.ok()) return reply_error(result);
            if (next < total && next == start) return err("entry_too_long");
            std::string out = "OK total=" + std::to_string(total);
            if (next < total) out += " next=" + std::to_string(next);
            return out + " " + body;
        }
        if (op == "cat") {
            uint64_t off, len;
            if (request.size() != 6 || !path(3, p) || !number(request[4], off) || !number(request[5], len) || len > max_chunk_bytes) return err("syntax");
            std::vector<uint8_t> buf;
            if (auto s = files_.read_range(p, off, size_t(len), buf); !s.ok()) return reply_error(s);
            return "OK " + std::to_string(buf.size()) + " " + b64_encode(buf.data(), buf.size());
        }
        if (op == "put") {
            uint64_t off;
            if ((request.size() != 6 && request.size() != 7) || !path(3, p) || !number(request[4], off) || p.relative.empty()) return err("syntax");
            // put PATH 0 @SIZE:CRC DATA. Decimal fields, '-' for a declared empty file.
            // The marker is outside the base64 alphabet so a truncated header cannot
            // be mistaken for an ordinary unchecked first chunk.
            uint64_t expected = ContentWriteSession::kUnknownSize, checksum = 0;
            const bool checked = request.size() == 7;
            if (checked) {
                const std::string_view guard = request[5];
                const auto colon = guard.find(':');
                if (off || colon == std::string::npos || guard.front() != '@' ||
                    !number(guard.substr(1, colon - 1), expected) ||
                    !number(guard.substr(colon + 1), checksum) || checksum > UINT32_MAX)
                    return err("syntax");
            }
            std::vector<uint8_t> data;
            if (!(checked && expected == 0 && request.back() == "-") &&
                (request.back().size() > max_chunk_bytes / 3 * 4 || !b64_decode(request.back(), data))) return err("base64");
            if (put_.open() && !(put_.target() == p)) {
                const auto committed = close_write();
                if (!committed.ok()) return reply_error(committed);
            }
            if (off == 0) {  // (re)start the file: an earlier unfinished write of it is discarded
                put_.abort(); put_last_.clear();
                checked_put_ = checked;
                expected_crc_ = uint32_t(checksum);
                put_crc_ = 0;
                if (auto s = files_.begin_write(p, expected, origin_, put_); !s.ok()) return reply_error(s);
            } else if (!put_.open()) return err("offset");
            if (off + data.size() == put_.written() && off == put_last_offset_ && data == put_last_ && off != put_.written())
                return "OK " + std::to_string(put_.written());  // the same chunk again: its reply was lost
            if (off != put_.written()) return err("offset");
            if (auto s = put_.append(data.data(), data.size()); !s.ok()) { put_.abort(); put_last_.clear(); return reply_error(s); }
            if (checked_put_) put_crc_ = crc32_update(put_crc_, data.data(), data.size());
            put_last_ = std::move(data); put_last_offset_ = off;
            return "OK " + std::to_string(put_.written());
        }
        if (op == "cp") {  // cp SRC DST OFFSET LENGTH: copies one slice, so a long copy never occupies the scheduler for long
            uint64_t off, len;
            if ((request.size() != 7 && request.size() != 8) || !path(3, p) || !path(4, q) || !number(request[5], off) || !number(request[6], len) || !len || len > max_copy_bytes || request[4] == "/") return err("syntax");
            if (same_path(p.relative, q.relative)) return err("same_file");
            bool directory = false; FileStamp st;
            if (auto s = files_.inspect(p, st, directory); !s.ok()) return reply_error(s);
            if (directory) return err("not_a_file");
            // The console already has the source size from stat or ls.
            // Guard against a change before opening the destination. Older
            // serial clients omit this optional field.
            if (request.size() == 8) {
                std::string_view field(request[7]);
                uint64_t expected = 0;
                if (field.empty() || field.front() != '@' || !number(field.substr(1), expected)) return err("syntax");
                if (st.size != expected) {
                    if (copy_.open() && copy_.target() == q) copy_.abort();
                    return err("source_changed");
                }
            }
            if (off == 0) {
                copy_.abort();
                copy_source_ = p;
                copy_stamp_ = st;
                if (auto s = files_.begin_write(q, st.size, origin_, copy_); !s.ok()) return reply_error(s);
            } else if (!copy_.open() || !(copy_.target() == q) || copy_.written() != off) return err("offset");
            if (!(p == copy_source_) || st != copy_stamp_) {
                copy_.abort();
                return err("source_changed");
            }
            if (auto s = files_.copy_slice(p, st, copy_, size_t(len)); !s.ok()) {
                copy_.abort();
                return reply_error(s);
            }
            const auto done = copy_.written() - off;
            if (off + done >= st.size)
                if (auto s = copy_.commit(); !s.ok()) return reply_error(s);
            return "OK copied=" + std::to_string(done) + " size=" + std::to_string(st.size);
        }
        if (op == "close") { const auto s = close_write(); return s.ok() ? std::string("OK") : reply_error(s); }
        if (op == "crc") {
            // The original command checks the whole file. In sliced mode
            // the caller owns the running checksum, so a retry is stateless.
            const bool sliced = request.size() == 6;
            uint64_t offset = 0, seed = 0;
            if ((!sliced && request.size() != 4) || !path(3, p)) return err("syntax");
            if (sliced && (!number(request[4], offset) || !number(request[5], seed) ||
                           seed > UINT32_MAX || (!offset && seed))) return err("syntax");
            const auto generation = files_.generation(p.root);
            bool directory = false;
            FileStamp st;
            if (auto s = files_.inspect(p, st, directory); !s.ok()) return reply_error(s);
            if (directory) return "ERR missing";
            if (offset && offset >= st.size) return err("offset");
            const auto count = sliced ? std::min<uint64_t>(max_copy_bytes, st.size - offset) : st.size;
            uint32_t crc = uint32_t(seed);
            const auto status = files_.read_slice(p, st, offset, count, [&](const uint8_t* data, size_t length) {
                crc = crc32_update(crc, data, length);
            });
            if (!status.ok() || generation != files_.generation(p.root)) return err("read");
            char hex[9];
            snprintf(hex, sizeof hex, "%08x", unsigned(crc));
            auto result = "OK crc=" + std::string(hex) + " size=" + std::to_string(st.size);
            if (sliced) result += " next=" + std::to_string(offset + count) + " stamp=" +
                                  std::to_string(generation) + "-" + std::to_string(st.mtime);
            return result;
        }
        if (op == "mkdir") {  // creates missing parents like mkdir -p
            if (request.size() != 4 || !path(3, p)) return err("syntax");
            if (p.relative.empty()) return "OK";
            const auto s = files_.make_directories(p, origin_);
            return s.ok() ? std::string("OK") : reply_error(s);
        }
        if (op == "rm" || op == "rmdir") {
            if (request.size() != 4 || !path(3, p) || p.relative.empty()) return err("syntax");
            bool directory = false;
            if (auto s = files_.is_directory(p, directory); !s.ok()) return reply_error(s);
            if (op == "rm" && directory) return err("is_directory");
            if (op == "rmdir" && !directory) return err("not_a_directory");
            const auto s = files_.remove(p, origin_);
            return s.ok() ? std::string("OK") : reply_error(s);
        }
        if (op == "mv") {
            if (request.size() != 5 || !path(3, p) || !path(4, q) || p.relative.empty() || q.relative.empty()) return err("syntax");
            const auto s = files_.rename(p, q, origin_);
            return s.ok() ? std::string("OK") : reply_error(s);
        }
        return err("unknown");
    }
};
}
