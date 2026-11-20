#pragma once
// Serial "shell" over the debug console for the SD card: list, read, write, mkdir, rm, mv, crc.
// Needed on boards whose only link is a UART bridge (CrowPanel 5-inch), where USB mass storage
// cannot move files. Every read and write goes through ContentFiles (plan Task 1.8), so edits made
// here emit ChangeEvents (origin shell for the serial console, web for POST /api/cmd) and drop
// stale compiled packs like any other writer. Every request is one line, every reply one line.
// Paths are absolute inside the card ("/data/screens/src/cnc/home.yaml"), contain no spaces and no "..".
// A put streams into a private temporary file; the file appears at its name on "close" (or on the
// next non-put command), never half-written.
#include "base.hpp"
#include "content_files.hpp"
#include <algorithm>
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
        const std::vector<std::string> args(request.begin() + 1, request.end());
        const auto& op = args[1];
        origin_ = origin;
        if (op != "put" && op != "close") {
            const auto committed = close_write();
            if (!committed.ok()) return reply_error(committed);
        }
        return dispatch(op, args);
    }
    // Publishes the file being written by put (no-op when none is open).
    Status close_write() {
        if (!put_.open()) return {};
        put_last_.clear();
        return put_.commit();
    }

    static bool valid_path(const std::string& p) {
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
        crc = ~crc;
        while (n--) { crc ^= *d++; for (int k = 0; k < 8; ++k) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u))); }
        return ~crc;
    }
    static std::string b64_encode(const uint8_t* d, size_t n) {
        static const char t[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        std::string out;
        for (size_t i = 0; i < n; i += 3) {
            uint32_t v = d[i] << 16 | (i + 1 < n ? d[i + 1] << 8 : 0) | (i + 2 < n ? d[i + 2] : 0);
            out += t[v >> 18 & 63]; out += t[v >> 12 & 63];
            out += i + 1 < n ? t[v >> 6 & 63] : '='; out += i + 2 < n ? t[v & 63] : '=';
        }
        return out;
    }
    static bool b64_decode(const std::string& s, std::vector<uint8_t>& out) {
        out.clear();
        if (s.size() % 4) return false;
        auto val = [](char c) -> int {
            if (c >= 'A' && c <= 'Z') return c - 'A';
            if (c >= 'a' && c <= 'z') return c - 'a' + 26;
            if (c >= '0' && c <= '9') return c - '0' + 52;
            if (c == '+') return 62;
            if (c == '/') return 63;
            return -1;
        };
        for (size_t i = 0; i < s.size(); i += 4) {
            int a = val(s[i]), b = val(s[i + 1]);
            const bool p2 = s[i + 2] == '=', p3 = s[i + 3] == '=';
            int c = p2 ? 0 : val(s[i + 2]), d = p3 ? 0 : val(s[i + 3]);
            if (a < 0 || b < 0 || c < 0 || d < 0 || (p2 && !p3) || ((p2 || p3) && i + 4 != s.size())) return false;
            uint32_t v = a << 18 | b << 12 | c << 6 | d;
            out.push_back(v >> 16); if (!p2) out.push_back(v >> 8 & 255); if (!p3) out.push_back(v & 255);
        }
        return true;
    }

private:
    ContentFiles& files_;
    SpaceProvider space_;
    ChangeOrigin origin_ = ChangeOrigin::shell;
    ContentWriteSession put_;      // file being written by put; committed by close
    std::vector<uint8_t> put_last_;  // last chunk, so a resent chunk is acknowledged without writing twice
    uint64_t put_last_offset_ = 0;
    ContentWriteSession copy_;     // destination of a multi-slice cp; committed after the last slice

    static bool number(const std::string& s, uint64_t& out) {
        if (s.empty() || s.size() > 12 || s.find_first_not_of("0123456789") != std::string::npos) return false;
        out = strtoull(s.c_str(), nullptr, 10); return true;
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

    std::string dispatch(const std::string& op, const std::vector<std::string>& a) {
        auto path = [&](size_t i, ContentPath& out) { if (a.size() <= i || !valid_path(a[i])) return false; out = card(a[i]); return true; };
        ContentPath p, q;
        if (op == "df") {
            uint64_t total = 0, freeb = 0;
            if (!space_ || !space_(total, freeb)) return err("unsupported");
            return "OK total=" + std::to_string(total) + " free=" + std::to_string(freeb);
        }
        if (op == "settime") {  // sets the clock once when it is unset, so new files get real dates
            uint64_t t; if (a.size() != 3 || !number(a[2], t) || t < 1700000000ull || t > 4000000000ull) return err("syntax");
            if (time(nullptr) >= 1700000000) return "OK already_set";
            struct timeval tv; tv.tv_sec = static_cast<time_t>(t); tv.tv_usec = 0;
            return settimeofday(&tv, nullptr) ? err("settime") : std::string("OK set");
        }
        if (op == "stat") {
            if (a.size() != 3 || !path(2, p)) return err("syntax");
            if (p.relative.empty()) return "OK d 0 0";
            bool directory = false; FileStamp st;
            if (auto s = files_.is_directory(p, directory); !s.ok()) return reply_error(s);
            if (auto s = files_.stat(p, st); !s.ok()) return reply_error(s);
            return std::string("OK ") + (directory ? "d 0 " : "f " + std::to_string(st.size) + " ") + std::to_string(st.mtime);
        }
        if (op == "ls") {
            if (a.size() < 3 || a.size() > 5 || !path(2, p)) return err("syntax");
            uint64_t start = 0, budget = max_reply_chars;  // optional START and reply-size budget (the HTTP console asks for bigger pages)
            if (a.size() >= 4 && !number(a[3], start)) return err("syntax");
            if (a.size() == 5 && (!number(a[4], budget) || budget < 100 || budget > max_http_reply_chars)) return err("syntax");
            std::vector<DirectoryEntry> names;
            if (auto s = files_.list(p, max_list_entries, names); !s.ok()) return reply_error(s);
            std::string out = "OK total=" + std::to_string(names.size()), body; size_t i = size_t(start);
            for (; i < names.size(); ++i) {
                const auto& n = names[i];
                std::string item = n.name + ":" + (n.is_directory ? "d:0:" : "f:" + std::to_string(n.stamp.size) + ":") + std::to_string(n.stamp.mtime) + ";";
                if (out.size() + body.size() + item.size() > budget) break;
                body += item;
            }
            if (i < names.size()) out += " next=" + std::to_string(i);
            return out + " " + body;
        }
        if (op == "cat") {
            uint64_t off, len;
            if (a.size() != 5 || !path(2, p) || !number(a[3], off) || !number(a[4], len) || len > max_chunk_bytes) return err("syntax");
            std::vector<uint8_t> buf;
            if (auto s = files_.read_range(p, off, size_t(len), buf); !s.ok()) return reply_error(s);
            return "OK " + std::to_string(buf.size()) + " " + b64_encode(buf.data(), buf.size());
        }
        if (op == "put") {
            uint64_t off;
            if (a.size() != 5 || !path(2, p) || !number(a[3], off) || p.relative.empty()) return err("syntax");
            std::vector<uint8_t> data;
            if (!b64_decode(a[4], data) || data.size() > max_chunk_bytes) return err("base64");
            if (put_.open() && !(put_.target() == p)) {
                const auto committed = close_write();
                if (!committed.ok()) return reply_error(committed);
            }
            if (off == 0) {  // (re)start the file: an earlier unfinished write of it is discarded
                put_.abort(); put_last_.clear();
                if (auto s = files_.begin_write(p, ContentWriteSession::kUnknownSize, origin_, put_); !s.ok()) return reply_error(s);
            } else if (!put_.open()) return err("offset");
            if (off + data.size() == put_.written() && off == put_last_offset_ && data == put_last_ && off != put_.written())
                return "OK " + std::to_string(put_.written());  // the same chunk again: its reply was lost
            if (off != put_.written()) return err("offset");
            if (auto s = put_.append(data.data(), data.size()); !s.ok()) { put_.abort(); put_last_.clear(); return reply_error(s); }
            put_last_ = std::move(data); put_last_offset_ = off;
            return "OK " + std::to_string(put_.written());
        }
        if (op == "cp") {  // cp SRC DST OFFSET LENGTH: copies one slice, so a long copy never occupies the scheduler for long
            uint64_t off, len;
            if (a.size() != 6 || !path(2, p) || !path(3, q) || !number(a[4], off) || !number(a[5], len) || len > max_copy_bytes || a[3] == "/") return err("syntax");
            if (p == q) return err("same_file");
            bool directory = false; FileStamp st;
            if (auto s = files_.is_directory(p, directory); !s.ok()) return reply_error(s);
            if (directory) return err("not_a_file");
            if (auto s = files_.stat(p, st); !s.ok()) return reply_error(s);
            if (off == 0) {
                copy_.abort();
                if (auto s = files_.begin_write(q, ContentWriteSession::kUnknownSize, origin_, copy_); !s.ok()) return reply_error(s);
            } else if (!copy_.open() || !(copy_.target() == q) || copy_.written() != off) return err("offset");
            uint64_t done = 0; std::vector<uint8_t> buf;
            while (done < len && off + done < st.size) {
                const size_t want = size_t(std::min<uint64_t>(4096, len - done));
                if (auto s = files_.read_range(p, off + done, want, buf); !s.ok()) { copy_.abort(); return reply_error(s); }
                if (buf.empty()) break;
                if (auto s = copy_.append(buf.data(), buf.size()); !s.ok()) { copy_.abort(); return reply_error(s); }
                done += buf.size();
            }
            if (off + done >= st.size)
                if (auto s = copy_.commit(); !s.ok()) return reply_error(s);
            return "OK copied=" + std::to_string(done) + " size=" + std::to_string(st.size);
        }
        if (op == "close") { const auto s = close_write(); return s.ok() ? std::string("OK") : reply_error(s); }
        if (op == "crc") {
            if (a.size() != 3 || !path(2, p)) return err("syntax");
            bool directory = false; FileStamp st;
            if (auto s = files_.is_directory(p, directory); !s.ok()) return reply_error(s);
            if (directory) return "ERR missing";
            if (auto s = files_.stat(p, st); !s.ok()) return reply_error(s);
            uint32_t crc = 0; uint64_t total = 0; std::vector<uint8_t> buf;
            while (total < st.size) {
                if (!files_.read_range(p, total, 4096, buf).ok()) return err("read");
                if (buf.empty()) break;
                crc = crc32_update(crc, buf.data(), buf.size()); total += buf.size();
            }
            char hex[16]; snprintf(hex, sizeof hex, "%08x", unsigned(crc));
            return "OK crc=" + std::string(hex) + " size=" + std::to_string(total);
        }
        if (op == "mkdir") {  // creates missing parents like mkdir -p
            if (a.size() != 3 || !path(2, p)) return err("syntax");
            if (p.relative.empty()) return "OK";
            const auto s = files_.make_directories(p, origin_);
            return s.ok() ? std::string("OK") : reply_error(s);
        }
        if (op == "rm" || op == "rmdir") {
            if (a.size() != 3 || !path(2, p) || p.relative.empty()) return err("syntax");
            bool directory = false;
            if (auto s = files_.is_directory(p, directory); !s.ok()) return reply_error(s);
            if (op == "rm" && directory) return err("is_directory");
            if (op == "rmdir" && !directory) return err("not_a_directory");
            const auto s = files_.remove(p, origin_);
            return s.ok() ? std::string("OK") : reply_error(s);
        }
        if (op == "mv") {
            if (a.size() != 4 || !path(2, p) || !path(3, q) || p.relative.empty() || q.relative.empty()) return err("syntax");
            const auto s = files_.rename(p, q, origin_);
            return s.ok() ? std::string("OK") : reply_error(s);
        }
        return err("unknown");
    }
};
}
