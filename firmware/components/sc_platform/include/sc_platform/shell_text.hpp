#pragma once
// Human-readable front end for the console commands.
//
// The debug protocol replies in a compact machine format ("OK total=3 a:d:0:1;"). ShellText turns a typed command
// such as "ls -lh /interfaces" into the output a person expects from the real tool, by issuing the machine commands
// through a Runner. Appending "--machine" to any command bypasses this layer (the caller does that), so programs
// keep the exact machine format. Pure C++ so it is unit-tested on the host.
#include "sc_platform/sd_shell.hpp"
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace smoothie_control::platform {
class ShellText {
public:
    // Takes a machine command line ("fs ls /a"), returns its reply body ("OK ..." or "ERR ...").
    using Runner = std::function<std::string(const std::string&)>;
    explicit ShellText(Runner run) : raw_(std::move(run)) {}

    std::string execute(const std::string& line) {
        calls_ = 0; limited_ = false;
        auto out = execute_one(line);
        if (limited_) out += std::string(out.empty() ? "" : "\n") + "(stopped: too much work for one request; run the same command again to continue)";
        return out;
    }

    std::string execute_one(const std::string& line) {
        std::vector<std::string> t = split(line);
        if (!t.empty() && t[0] == "fs") t.erase(t.begin());
        if (t.empty()) return "";
        const std::string cmd = t[0];
        t.erase(t.begin());
        Args a = parse(t);
        if (cmd == "help" || cmd == "?") return a.words.empty() ? help() : command_help(a.words[0]);
        if (cmd == "man") return a.longs.count("help") ? command_help("man") : man(a);
        if (cmd == "apropos") { Args k = a; k.flags.insert('k'); return a.longs.count("help") ? command_help("apropos") : man(k); }
        if (a.longs.count("help") || (a.flags.count('h') && t.size() == 1 && cmd != "ls" && cmd != "df" && cmd != "free")) {
            if (find_doc(cmd)) return command_help(cmd);
        }
        if (cmd == "ls" || cmd == "dir") return ls(a);
        if (cmd == "df") return df(a);
        if (cmd == "stat") return stat_cmd(a);
        if (cmd == "cat") return cat(a);
        if (cmd == "mkdir") return simple("mkdir", "fs mkdir ", a, 1, false);
        if (cmd == "rmdir") return simple("rmdir", "fs rmdir ", a, 1, false);
        if (cmd == "rm") return rm(a);
        if (cmd == "mv") return mv(a);
        if (cmd == "cp") return cp(a);
        if (cmd == "crc" || cmd == "cksum") return cksum(a);
        if (cmd == "free") return memory();
        if (cmd == "uptime") return uptime();
        if (cmd == "put") return "put: takes base64 data; use the Files tab to upload, or add --machine";
        if (cmd == "reboot") { const auto r = run_("fs reboot"); return starts(r, "OK") ? "Rebooting..." : generic("reboot", r); }
        if (const auto d = device(cmd, t); d.first) return d.second;
        // anything else: run it as typed and make the reply readable
        std::string full = cmd;
        for (const auto& w : t) full += " " + w;
        const bool fs_verb = is_fs_verb(cmd);
        return generic(cmd, run_((fs_verb ? "fs " : "") + full));
    }

    // Machine-format counterpart of execute(): every command a person can type also answers here in the compact
    // "OK key=value ..." / "ERR code" format. Commands the board itself knows pass through unchanged (the optional
    // "fs" prefix is added or removed as needed); the ones ShellText implements on the host (free, uptime, help, man,
    // apropos, and the aliases dir/crc/cksum) are synthesised in that same format.
    std::string execute_machine(const std::string& line) {
        std::vector<std::string> t = split(line);
        if (!t.empty() && t[0] == "fs") t.erase(t.begin());
        if (t.empty()) return "";
        const std::string cmd = t[0];
        t.erase(t.begin());
        if (cmd == "free" || cmd == "uptime") {
            const auto r = run_("info");
            if (!starts(r, "OK")) return r;
            const auto m = kv(body_of(r));
            auto field = [&](const char* k) { return std::string(k) + "=" + std::to_string(num(m, k)); };
            return cmd == "uptime" ? "OK " + field("uptime_us")
                                   : "OK " + field("int8_free") + " " + field("int8_min") + " " + field("int8_largest") + " " + field("ext8_free");
        }
        if (cmd == "help" || cmd == "?") {
            if (t.empty()) {
                std::string names;
                for (const auto& d : doc_list()) names += (names.empty() ? "" : " ") + std::string(d.name);
                return "OK " + names;
            }
            const Doc* d = find_doc(t[0]);
            return d ? std::string("OK usage=") + d->usage : "ERR unknown_command";
        }
        if (cmd == "man" || cmd == "apropos") {
            Args a = parse(t);
            a.longs.insert("machine");
            if (cmd == "apropos") a.flags.insert('k');
            return man(a);
        }
        std::string full = cmd;
        for (const auto& w : t) full += " " + w;
        static const char* const fs_verbs[] = {"ls", "dir", "df", "stat", "cat", "put", "cp", "mkdir", "rmdir", "rm", "mv", "crc", "cksum", "close", "settime", "reboot", "ota", "ota-status", "ota-reboot"};
        for (const char* v : fs_verbs) if (cmd == v) {
            if (cmd == "dir") full.replace(0, 3, "ls");
            else if (cmd == "cksum") full.replace(0, 5, "crc");
            return run_("fs " + full);
        }
        return run_(full);
    }

    static std::vector<std::string> doc_names() { std::vector<std::string> n; for (const auto& d : doc_list()) n.push_back(d.name); return n; }
    // ---- formatting helpers (public for tests) ----
    static std::string human_size(uint64_t n, bool ls_style = true) {
        if (n < 1024) return std::to_string(n) + (ls_style ? "" : "B");
        static const char u[] = "KMGTP";
        double v = double(n) / 1024.0; int i = 0;
        while (v >= 1024.0 && i < 4) { v /= 1024.0; ++i; }
        char b[32];
        if (v < 10.0) snprintf(b, sizeof b, "%.1f%c", v, u[i]);
        else snprintf(b, sizeof b, "%.0f%c", v, u[i]);
        return b;
    }
    static std::string date_text(int64_t t, int64_t now) {
        std::time_t tt = static_cast<std::time_t>(t);
        struct tm tmv; gmtime_r(&tt, &tmv);
        char b[32];
        const bool recent = now > 0 && t <= now + 86400 && now - t < 182LL * 86400;
        strftime(b, sizeof b, recent ? "%b %e %H:%M" : "%b %e  %Y", &tmv);
        return b;
    }

private:
    struct Args { std::set<char> flags; std::set<std::string> longs; std::vector<std::string> words; };
    struct Entry { std::string name; bool dir = false; uint64_t size = 0; int64_t mtime = 0; };

    // One HTTP request runs on the board's single web-server task, so a command may issue only this many
    // machine requests; a bigger job stops with a note and is simply run again (rm -rf, cp -r and ls -R resume).
    static constexpr unsigned max_calls = 36;
    Runner raw_;
    unsigned calls_ = 0;
    bool limited_ = false;
    std::string run_(const std::string& l) { if (++calls_ > max_calls) { limited_ = true; return "ERR limit"; } return raw_(l); }

    static std::vector<std::string> split(const std::string& s) {
        std::istringstream in(s); std::vector<std::string> v; std::string w;
        while (in >> w) v.push_back(w);
        return v;
    }
    static bool starts(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }
    static bool is_fs_verb(const std::string& c) {
        static const char* const v[] = {"ota", "ota-status", "ota-reboot", "settime", "close"};
        for (auto* x : v) if (c == x) return true;
        return false;
    }
    static Args parse(const std::vector<std::string>& t) {
        Args a; bool opts = true;
        for (const auto& w : t) {
            if (opts && w == "--") { opts = false; continue; }
            if (opts && w.size() > 2 && w[0] == '-' && w[1] == '-') a.longs.insert(w.substr(2));
            else if (opts && w.size() > 1 && w[0] == '-') for (size_t i = 1; i < w.size(); ++i) a.flags.insert(w[i]);
            else a.words.push_back(w);
        }
        return a;
    }
    static std::string body_of(const std::string& r) { return r.size() > 3 ? r.substr(3) : std::string(); }
    static std::string err_text(const std::string& r) {  // "ERR code [errno=N]" to a message
        std::string code = r.size() > 4 ? r.substr(4) : "error";
        const auto e = code.find("errno=");
        if (e != std::string::npos) return strerror(atoi(code.c_str() + e + 6));
        if (code == "missing") return "No such file or directory";
        if (code == "syntax") return "invalid arguments (try: help)";
        if (code == "same_file") return "source and destination are the same file";
        if (code == "not_a_file" || code == "is_directory") return "Is a directory";
        if (code == "not_a_directory") return "Not a directory";
        if (code == "content_exists") return "File exists";
        if (code == "offset") return "write out of order (restart the upload)";
        if (code == "unsupported") return "not supported on this board";
        if (code == "busy") return "board busy, try again";
        if (code == "limit") return "stopped early";
        if (code == "base64") return "bad data";
        return code;
    }
    static std::string fail(const std::string& cmd, const std::string& what, const std::string& r) {
        return cmd + ": " + (what.empty() ? "" : what + ": ") + err_text(r);
    }
    static std::string base(const std::string& p) { const auto i = p.rfind('/'); return i == std::string::npos ? p : p.substr(i + 1); }
    static std::string join(const std::string& d, const std::string& n) { return (d.empty() || d == "/" ? std::string() : d) + "/" + n; }
    static std::string clean(std::string p) {
        if (p.empty() || p[0] != '/') p = "/" + p;
        std::string o; for (char c : p) { if (c == '/' && !o.empty() && o.back() == '/') continue; o += c; }
        if (o.size() > 1 && o.back() == '/') o.pop_back();
        return o;
    }

    // ---- machine queries ----
    bool stat_of(const std::string& p, Entry& e, std::string* error = nullptr) {
        const auto r = run_("fs stat " + p);
        if (!starts(r, "OK")) { if (error) *error = r; return false; }
        std::istringstream in(body_of(r)); std::string k; uint64_t size = 0; int64_t mt = 0;
        in >> k >> size >> mt;
        e.name = base(p); e.dir = k == "d"; e.size = size; e.mtime = mt;
        return true;
    }
    bool list_dir(const std::string& p, std::vector<Entry>& out, std::string& error) {
        unsigned start = 0;
        for (int guard = 0; guard < 200; ++guard) {
            const auto r = run_("fs ls " + p + " " + std::to_string(start) + " 3600");
            if (!starts(r, "OK")) { error = r; return false; }
            const auto sp = r.rfind(' ');
            const std::string head = r.substr(0, sp == std::string::npos ? r.size() : sp);
            const std::string body = sp == std::string::npos ? "" : r.substr(sp + 1);
            if (body.find(':') != std::string::npos) {
                size_t pos = 0;
                while (pos < body.size()) {
                    auto semi = body.find(';', pos); if (semi == std::string::npos) semi = body.size();
                    const auto item = body.substr(pos, semi - pos); pos = semi + 1;
                    std::vector<std::string> q; size_t s = 0;
                    for (size_t i = 0; i <= item.size(); ++i) if (i == item.size() || item[i] == ':') { q.push_back(item.substr(s, i - s)); s = i + 1; }
                    if (q.size() < 3) continue;
                    Entry e; e.name = q[0]; e.dir = q[1] == "d"; e.size = strtoull(q[2].c_str(), nullptr, 10);
                    e.mtime = q.size() > 3 ? strtoll(q[3].c_str(), nullptr, 10) : 0;
                    out.push_back(e);
                }
            }
            const auto nx = head.find("next=");
            if (nx == std::string::npos) return true;
            start = static_cast<unsigned>(strtoul(head.c_str() + nx + 5, nullptr, 10));
        }
        return true;
    }

    // ---- ls ----
    static std::string colour(const Entry& e, bool on, bool classify) {
        std::string n = e.name;
        if (!on) return n + (classify && e.dir ? "/" : "");
        std::string ext; const auto d = n.rfind('.'); if (d != std::string::npos) { ext = n.substr(d + 1); for (auto& c : ext) c = char(tolower(c)); }
        const char* code = nullptr;
        if (e.dir) code = "1;34";
        else if (ext == "bin" || ext == "zip" || ext == "gz" || ext == "tar" || ext == "elf") code = "1;31";
        else if (ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "bmp" || ext == "gif") code = "1;35";
        else if (ext == "yaml" || ext == "yml" || ext == "json") code = "36";
        return code ? std::string("\x1b[") + code + "m" + n + "\x1b[0m" + (classify && e.dir ? "/" : "") : n + (classify && e.dir ? "/" : "");
    }
    static size_t visible_len(const Entry& e, bool classify) { return e.name.size() + (classify && e.dir ? 1 : 0); }
    static bool ci_less(const std::string& a, const std::string& b) {
        const size_t n = std::min(a.size(), b.size());
        for (size_t i = 0; i < n; ++i) { const int x = tolower((unsigned char)a[i]), y = tolower((unsigned char)b[i]); if (x != y) return x < y; }
        return a.size() < b.size();
    }
    std::string render(std::vector<Entry> v, const Args& a, int64_t now) {
        const bool all = a.flags.count('a') || a.flags.count('A');
        if (!all) v.erase(std::remove_if(v.begin(), v.end(), [](const Entry& e) { return !e.name.empty() && e.name[0] == '.'; }), v.end());
        std::stable_sort(v.begin(), v.end(), [&](const Entry& x, const Entry& y) {
            if (a.flags.count('S')) return x.size != y.size ? x.size > y.size : ci_less(x.name, y.name);
            if (a.flags.count('t')) return x.mtime != y.mtime ? x.mtime > y.mtime : ci_less(x.name, y.name);
            return ci_less(x.name, y.name);
        });
        if (a.flags.count('r')) std::reverse(v.begin(), v.end());
        const bool col = a.longs.count("color") || a.longs.count("color=always");
        const bool cls = a.flags.count('F');
        const bool human = a.flags.count('h');
        std::string out;
        if (a.flags.count('l')) {
            uint64_t blocks = 0; size_t w = 1;
            std::vector<std::string> sz;
            for (const auto& e : v) { blocks += (e.size + 1023) / 1024; sz.push_back(human ? human_size(e.size) : std::to_string(e.size)); w = std::max(w, sz.back().size()); }
            out += "total " + std::to_string(blocks) + "\n";
            for (size_t i = 0; i < v.size(); ++i) {
                out += v[i].dir ? "drwxr-xr-x " : "-rwxr-xr-x ";
                out += std::string(w - sz[i].size(), ' ') + sz[i] + " ";
                out += (v[i].mtime > 0 ? date_text(v[i].mtime, now) : std::string("            ")) + " ";
                out += colour(v[i], col, cls) + "\n";
            }
            if (!out.empty()) out.pop_back();
            return out;
        }
        if (a.flags.count('1') || v.empty()) {
            for (const auto& e : v) out += colour(e, col, cls) + "\n";
            if (!out.empty()) out.pop_back();
            return out;
        }
        size_t longest = 0; for (const auto& e : v) longest = std::max(longest, visible_len(e, cls));
        const size_t cw = longest + 2, cols = std::max<size_t>(1, 80 / cw), rows = (v.size() + cols - 1) / cols;
        for (size_t r = 0; r < rows; ++r) {
            for (size_t c = 0; c < cols; ++c) {
                const size_t i = c * rows + r; if (i >= v.size()) break;
                out += colour(v[i], col, cls);
                if (c + 1 < cols && (c + 1) * rows + r < v.size()) out += std::string(cw - visible_len(v[i], cls), ' ');
            }
            out += "\n";
        }
        if (!out.empty()) out.pop_back();
        return out;
    }
    std::string ls(const Args& a) {
        const int64_t now = static_cast<int64_t>(time(nullptr));
        std::vector<std::string> paths = a.words; if (paths.empty()) paths.push_back("/");
        std::string out; int budget = 400; bool first = true;
        std::function<void(const std::string&, bool)> one = [&](const std::string& raw, bool header) {
            const std::string p = clean(raw);
            Entry self; std::string e;
            if (!stat_of(p, self, &e)) { out += (out.empty() ? "" : "\n") + fail("ls", "cannot access '" + raw + "'", e); return; }
            std::string block;
            std::vector<Entry> items;
            if (self.dir && !a.flags.count('d')) {
                if (!list_dir(p, items, e)) { out += (out.empty() ? "" : "\n") + fail("ls", "cannot open directory '" + raw + "'", e); return; }
            } else { self.name = a.flags.count('d') || !self.dir ? p : self.name; items.push_back(self); }
            if (header) block += p + ":\n";
            const auto body = render(items, a, now);
            block += body;
            if (!first) {
                out += "\n\n";
            }
            first = false;
            out += block;
            if (a.flags.count('R') && self.dir && !a.flags.count('d'))
                for (const auto& it : items) if (it.dir && budget-- > 0) { out += "\n\n"; first = true; one(join(p, it.name), true); first = false; }
        };
        for (const auto& p : paths) one(p, paths.size() > 1 || a.flags.count('R'));
        if (budget <= 0) out += "\nls: output truncated (more than 400 folders)";
        return out;
    }

    // ---- other file commands ----
    std::string df(const Args& a) {
        const auto r = run_("fs df");
        if (!starts(r, "OK")) return fail("df", "", r);
        uint64_t total = 0, freeb = 0;
        const auto t = r.find("total="), f = r.find("free=");
        if (t != std::string::npos) total = strtoull(r.c_str() + t + 6, nullptr, 10);
        if (f != std::string::npos) freeb = strtoull(r.c_str() + f + 5, nullptr, 10);
        const uint64_t used = total - freeb;
        const bool h = a.flags.count('h');
        auto cell = [&](uint64_t n) { return h ? human_size(n) : std::to_string(n / 1024); };
        char b[200];
        snprintf(b, sizeof b, "Filesystem      %s  Used Avail Use%% Mounted on\nsdcard      %10s %5s %5s %3d%% /", h ? "  Size" : "1K-blocks", cell(total).c_str(), cell(used).c_str(), cell(freeb).c_str(), total ? int((used * 100 + total - 1) / total) : 0);
        return b;
    }
    std::string stat_cmd(const Args& a) {
        if (a.words.empty()) return "stat: missing operand";
        std::string out; const int64_t now = static_cast<int64_t>(time(nullptr)); (void)now;
        for (const auto& w : a.words) {
            const auto p = clean(w); Entry e; std::string er;
            if (!stat_of(p, e, &er)) { out += (out.empty() ? "" : "\n") + fail("stat", "cannot stat '" + w + "'", er); continue; }
            char tm[32] = "unknown"; if (e.mtime > 978307200) { std::time_t t = static_cast<std::time_t>(e.mtime); struct tm g; gmtime_r(&t, &g); strftime(tm, sizeof tm, "%Y-%m-%d %H:%M:%S", &g); }
            out += (out.empty() ? "" : "\n") + std::string("  File: ") + p + "\n  Size: " + std::to_string(e.size) + "\tType: " + (e.dir ? "directory" : "regular file") + "\nModify: " + tm + " UTC";
        }
        return out;
    }
    bool read_all(const std::string& p, std::string& data, size_t limit, std::string& error, bool& too_big) {
        Entry e; if (!stat_of(p, e, &error)) return false;
        if (e.dir) { error = "ERR not_a_file"; return false; }
        if (e.size > limit) { too_big = true; return false; }
        for (uint64_t off = 0; off < e.size;) {
            const auto r = run_("fs cat " + p + " " + std::to_string(off) + " 1152");
            if (!starts(r, "OK")) { error = r; return false; }
            const auto sp = r.find(' ', 3);
            std::vector<uint8_t> chunk; if (sp == std::string::npos || !SdShell::b64_decode(r.substr(sp + 1), chunk) || chunk.empty()) { error = "ERR base64"; return false; }
            data.append(chunk.begin(), chunk.end()); off += chunk.size();
        }
        return true;
    }
    std::string cat(const Args& a) {
        if (a.words.empty()) return "cat: missing file operand";
        std::string out;
        for (const auto& w : a.words) {
            std::string data, er; bool big = false;
            if (!read_all(clean(w), data, 32768, er, big)) { out += (out.empty() ? "" : "\n") + (big ? "cat: " + w + ": larger than 32 KiB; download it from the Files tab" : fail("cat", w, er)); continue; }
            size_t odd = 0; for (unsigned char c : data) if (c == 0 || (c < 9) || (c > 13 && c < 32 && c != 27)) ++odd;
            if (odd > 0 && odd * 20 > data.size()) { out += (out.empty() ? "" : "\n") + std::string("cat: ") + w + ": binary file; download it from the Files tab"; continue; }
            if (a.flags.count('n')) {
                std::string n; unsigned ln = 1; size_t s = 0;
                while (s < data.size()) { auto nl = data.find('\n', s); const bool last = nl == std::string::npos; if (last) nl = data.size(); char b[16]; snprintf(b, sizeof b, "%6u  ", ln++); n += b + data.substr(s, nl - s) + (last ? "" : "\n"); s = nl + 1; }
                data = n;
            }
            while (!data.empty() && (data.back() == '\n' || data.back() == '\r')) data.pop_back();
            out += (out.empty() ? "" : "\n") + data;
        }
        return out;
    }
    std::string simple(const char* name, const char* prefix, const Args& a, size_t need, bool) {
        if (a.words.size() < need) return std::string(name) + ": missing operand";
        std::string out;
        for (const auto& w : a.words) { const auto r = run_(prefix + clean(w)); if (!starts(r, "OK")) out += (out.empty() ? "" : "\n") + fail(name, "cannot " + std::string(name) + " '" + w + "'", r); }
        return out;
    }
    bool remove_tree(const std::string& p, std::string& error, int& budget) {
        Entry e; if (!stat_of(p, e, &error)) return false;
        if (e.dir) {
            std::vector<Entry> items; if (!list_dir(p, items, error)) return false;
            for (const auto& it : items) { if (--budget < 0) { error = "ERR too_many"; return false; } if (!remove_tree(join(p, it.name), error, budget)) return false; }
            const auto r = run_("fs rmdir " + p); if (!starts(r, "OK")) { error = r; return false; }
            return true;
        }
        const auto r = run_("fs rm " + p); if (!starts(r, "OK")) { error = r; return false; }
        return true;
    }
    std::string rm(const Args& a) {
        if (a.words.empty()) return "rm: missing operand";
        const bool rec = a.flags.count('r') || a.flags.count('R'), force = a.flags.count('f');
        std::string out;
        for (const auto& w : a.words) {
            const auto p = clean(w); Entry e; std::string er;
            if (!stat_of(p, e, &er)) { if (!force) out += (out.empty() ? "" : "\n") + fail("rm", "cannot remove '" + w + "'", er); continue; }
            if (e.dir && !rec) { out += (out.empty() ? "" : "\n") + std::string("rm: cannot remove '") + w + "': Is a directory (use -r)"; continue; }
            int budget = 500; std::string re;
            if (!remove_tree(p, re, budget)) out += (out.empty() ? "" : "\n") + (re == "ERR too_many" ? "rm: '" + w + "': more than 500 entries; delete in parts" : fail("rm", "cannot remove '" + w + "'", re));
        }
        return out;
    }
    std::string mv(const Args& a) {
        if (a.words.size() != 2) return "mv: usage: mv SOURCE DEST";
        std::string src = clean(a.words[0]), dst = clean(a.words[1]); Entry d;
        if (stat_of(dst, d) && d.dir) dst = join(dst, base(src));
        const auto r = run_("fs mv " + src + " " + dst);
        return starts(r, "OK") ? "" : fail("mv", "cannot move '" + a.words[0] + "'", r);
    }
    bool copy_file(const std::string& src, const std::string& dst, uint64_t& total_budget, std::string& error) {
        Entry e; if (!stat_of(src, e, &error)) return false;
        if (e.size > total_budget) { error = "ERR too_large"; return false; }
        total_budget -= e.size;
        uint64_t off = 0;
        do {
            const auto r = run_("fs cp " + src + " " + dst + " " + std::to_string(off) + " 32768");
            if (!starts(r, "OK")) { error = r; return false; }
            const auto c = r.find("copied="); const uint64_t n = c == std::string::npos ? 0 : strtoull(r.c_str() + c + 7, nullptr, 10);
            if (n == 0) break;
            off += n;
        } while (off < e.size);
        return true;
    }
    bool copy_tree(const std::string& src, const std::string& dst, uint64_t& budget, int& files, std::string& error) {
        Entry e; if (!stat_of(src, e, &error)) return false;
        if (!e.dir) { if (--files < 0) { error = "ERR too_many"; return false; } return copy_file(src, dst, budget, error); }
        const auto m = run_("fs mkdir " + dst); if (!starts(m, "OK")) { error = m; return false; }
        std::vector<Entry> items; if (!list_dir(src, items, error)) return false;
        for (const auto& it : items) if (!copy_tree(join(src, it.name), join(dst, it.name), budget, files, error)) return false;
        return true;
    }
    std::string cp(const Args& a) {
        if (a.words.size() != 2) return "cp: usage: cp [-r] SOURCE DEST";
        const std::string src = clean(a.words[0]); std::string dst = clean(a.words[1]);
        Entry s, d; std::string er;
        if (!stat_of(src, s, &er)) return fail("cp", "cannot stat '" + a.words[0] + "'", er);
        if (s.dir && !a.flags.count('r') && !a.flags.count('R')) return "cp: -r not specified; omitting directory '" + a.words[0] + "'";
        if (stat_of(dst, d) && d.dir) dst = join(dst, base(src));
        if (src == dst) return "cp: '" + a.words[0] + "' and '" + a.words[1] + "' are the same file";
        if (s.dir && (dst + "/").rfind(src + "/", 0) == 0) return "cp: cannot copy a directory into itself";
        uint64_t budget = 1u << 20; int files = 200;
        if (!copy_tree(src, dst, budget, files, er)) return er == "ERR too_large" || er == "ERR too_many" ? "cp: more than 1 MiB or 200 files; use the Files tab (drag and drop) for big copies" : fail("cp", "cannot copy '" + a.words[0] + "'", er);
        return "";
    }
    std::string cksum(const Args& a) {
        if (a.words.empty()) return "cksum: missing operand";
        std::string out;
        for (const auto& w : a.words) {
            const auto r = run_("fs crc " + clean(w));
            if (!starts(r, "OK")) { out += (out.empty() ? "" : "\n") + fail("cksum", w, r); continue; }
            const auto c = r.find("crc="), s = r.find("size=");
            if (c == std::string::npos || s == std::string::npos) { out += (out.empty() ? "" : "\n") + std::string("cksum: ") + w + ": unexpected reply from the board"; continue; }
            out += (out.empty() ? "" : "\n") + r.substr(c + 4, 8) + " " + r.substr(s + 5) + " " + w;
        }
        return out;
    }

    // ---- system ----
    static std::map<std::string, std::string> kv(const std::string& body) {
        std::map<std::string, std::string> m;
        for (const auto& w : split(body)) { const auto e = w.find('='); if (e != std::string::npos) m[w.substr(0, e)] = w.substr(e + 1); }
        return m;
    }
    static uint64_t num(const std::map<std::string, std::string>& m, const char* k) { const auto i = m.find(k); return i == m.end() ? 0 : strtoull(i->second.c_str(), nullptr, 10); }
    std::string memory() {
        const auto r = run_("info"); if (!starts(r, "OK")) return fail("free", "", r);
        const auto m = kv(body_of(r));
        auto row = [&](const char* name, uint64_t free_b, const std::string& extra) { return std::string(name) + human_size(free_b, false) + " free" + extra; };
        return row("Internal RAM  ", num(m, "int8_free"), "   (lowest ever " + human_size(num(m, "int8_min"), false) + ", largest block " + human_size(num(m, "int8_largest"), false) + ")") +
               "\n" + row("PSRAM         ", num(m, "ext8_free"), "");
    }
    std::string uptime() {
        const auto r = run_("info"); if (!starts(r, "OK")) return fail("uptime", "", r);
        const uint64_t s = num(kv(body_of(r)), "uptime_us") / 1000000;
        char b[64]; snprintf(b, sizeof b, "up %llu:%02llu:%02llu", (unsigned long long)(s / 3600), (unsigned long long)(s / 60 % 60), (unsigned long long)(s % 60));
        return b;
    }
    // ---- manual pages (/data/man/NAME.txt on the card) and per-command usage ----
    struct Doc { const char* name; const char* usage; const char* desc; };
    static const std::vector<Doc>& doc_list() {
        static const std::vector<Doc> docs = {
            {"help", "help [COMMAND]", "list the commands, or show one command's usage"},
            {"man", "man [SECTION] NAME | man -k WORD | man -l | man NAME --from=OFFSET", "show a manual page from the card"},
            {"apropos", "apropos WORD", "search manual page descriptions (same as man -k)"},
            {"ls", "ls [-1alhSrtdFR] [--color] [PATH...]", "list files and folders"},
            {"df", "df [-h]", "show free space on the card"},
            {"stat", "stat PATH...", "show size, type and modification date"},
            {"cat", "cat [-n] FILE...", "show a text file (up to 32 KiB)"},
            {"mkdir", "mkdir DIR...", "create folders (with parents)"},
            {"rmdir", "rmdir DIR...", "remove empty folders"},
            {"rm", "rm [-rf] PATH...", "delete files or folders"},
            {"mv", "mv SOURCE DEST", "move or rename"},
            {"cp", "cp [-r] SOURCE DEST", "copy files or folders (up to 1 MiB)"},
            {"cksum", "cksum FILE...", "print CRC32 and size"},
            {"put", "put PATH OFFSET BASE64", "upload data (machine form only; use the Files tab)"},
            {"free", "free [-h]", "show internal RAM and PSRAM free (sizes are always human readable)"},
            {"uptime", "uptime", "show time since boot"},
            {"reboot", "reboot", "restart the board"},
            {"info", "info", "show board and firmware information"},
            {"health", "health", "show health counters"},
            {"network", "network", "show Wi-Fi and network state"},
            {"settings", "settings", "show persisted settings"},
            {"storage", "storage [status]", "show interface storage, or (status) the screen pack, compiler and checker counters"},
            {"compile", "compile PATH", "compile one screen now (PATH below data/screens/src/, e.g. cnc/home.yaml)"},
            {"checked", "checked clear", "forget which screens were checked, so every screen is checked again"},
            {"hello", "hello", "check the debug link"},
            {"enable", "enable 0|1", "allow or block simulated input"},
            {"input", "input KIND...", "send simulated input"},
            {"snapshot", "snapshot", "capture the display"},
            {"capture", "capture 0|1", "hold or release the display for a screenshot"},
            {"bmp", "bmp GENERATION OFFSET COUNT", "read snapshot pixels as BMP data"},
            {"pixels", "pixels GENERATION OFFSET COUNT", "read snapshot pixels as RGB565 hex"},
            {"trace", "trace 0|1|navigation", "start or stop the event trace"},
            {"log", "log CURSOR", "read one trace record"},
            {"buttons", "buttons", "show button and gesture state"},
            {"asset-status", "asset-status", "show background asset loading state"},
            {"scan", "scan", "scan for Wi-Fi networks"},
            {"stages", "stages", "show how long each boot stage took"},
            {"netstat", "netstat", "show the lwIP TCP connections the board holds"},
            {"ota", "ota PATH SHA256", "install firmware from the card"},
            {"ota-status", "ota-status", "show the firmware update state"},
            {"ota-reboot", "ota-reboot", "reboot into the new firmware"},
            {"settime", "settime SECONDS", "set the board clock"},
            {"close", "close", "close an open upload file"},
        };
        return docs;
    }
    static const Doc* find_doc(std::string n) {
        if (n == "dir") n = "ls"; else if (n == "crc") n = "cksum";
        for (const auto& d : doc_list()) if (n == d.name) return &d;
        return nullptr;
    }
    static std::string command_help(const std::string& n) {
        const Doc* d = find_doc(n);
        if (!d) return "help: no help for '" + n + "' (type help)";
        return std::string("usage: ") + d->usage + "\n" + d->desc + "\nSee also: man " + d->name;
    }
    static constexpr uint64_t man_page_bytes = 32768;
    static constexpr size_t man_search_pages = 10, man_list_pages = 24;
    static bool is_digits(const std::string& s) { return !s.empty() && std::all_of(s.begin(), s.end(), [](char c) { return c >= '0' && c <= '9'; }); }
    static bool man_name_ok(const std::string& n) {
        if (n.empty() || n.size() > 48 || n[0] == '.') return false;
        for (char c : n) if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-')) return false;
        return n.find("..") == std::string::npos;
    }
    static std::string man_desc(const std::string& text, std::string* full = nullptr) {  // the line after NAME
        std::istringstream in(text); std::string l; bool seen = false;
        while (std::getline(in, l)) {
            while (!l.empty() && (l.back() == '\r' || l.back() == ' ')) l.pop_back();
            size_t b = l.find_first_not_of(' '); if (b == std::string::npos) continue;
            l = l.substr(b);
            if (!seen) { seen = l == "NAME"; continue; }
            if (full) *full = l;
            const auto d = l.find(" - ");
            return d == std::string::npos ? l : l.substr(d + 3);
        }
        if (full) full->clear();
        return "";
    }
    // Lists page names; reads at most `cap` first lines starting at page `from`. Returns "name  description" rows.
    std::string man_scan(const std::vector<std::string>& needles, size_t from, size_t cap, const std::string& again) {
        std::vector<Entry> items; std::string e;
        if (!list_dir("/data/man", items, e)) return "man: cannot read /data/man: " + err_text(e) + "\n(is /data/man on the card?)";
        std::vector<std::string> names;
        for (const auto& it : items) if (!it.dir && it.name.size() > 4 && it.name.compare(it.name.size() - 4, 4, ".txt") == 0) names.push_back(it.name.substr(0, it.name.size() - 4));
        std::sort(names.begin(), names.end());
        if (names.empty()) return "man: no pages in /data/man (is it on the card?)";
        std::string out; size_t read = 0, i = from;
        for (; i < names.size() && read < cap; ++i, ++read) {
            const auto r = run_("fs cat /data/man/" + names[i] + ".txt 0 512");
            std::string head, full;
            if (starts(r, "OK")) { const auto sp = r.find(' ', 3); std::vector<uint8_t> c; if (sp != std::string::npos && SdShell::b64_decode(r.substr(sp + 1), c)) head.assign(c.begin(), c.end()); }
            const std::string d = man_desc(head, &full);
            if (!needles.empty()) {
                std::string hay = names[i] + " " + full; for (auto& c : hay) c = char(tolower((unsigned char)c));
                bool hit = false; for (auto n : needles) { for (auto& c : n) c = char(tolower((unsigned char)c)); if (hay.find(n) != std::string::npos) hit = true; }
                if (!hit) continue;
            }
            out += names[i] + std::string(names[i].size() < 16 ? 16 - names[i].size() : 2, ' ') + (d.empty() ? "(no description)" : d) + "\n";
        }
        if (out.empty() && !needles.empty()) out = "nothing appropriate\n";
        if (i < names.size()) out += "(checked " + std::to_string(i - from) + " of " + std::to_string(names.size()) + " pages; continue: " + again + " --from=" + std::to_string(i) + ")\n";
        if (!out.empty()) out.pop_back();
        return out;
    }
    std::string man(const Args& a) {
        std::vector<std::string> w = a.words;
        size_t from = 0;
        for (const auto& l : a.longs) if (l.rfind("from=", 0) == 0) from = size_t(strtoull(l.c_str() + 5, nullptr, 10));
        const bool machine = a.longs.count("machine") > 0;
        if (a.flags.count('k')) {
            if (w.empty()) return "apropos: what do you want to search for? (man -k WORD)";
            std::string again = "man -k"; for (const auto& x : w) again += " " + x;
            return man_scan(w, from, man_search_pages, again);
        }
        if (a.flags.count('l')) return man_scan({}, from, man_list_pages, "man -l");
        if (w.size() >= 2 && is_digits(w[0])) w.erase(w.begin());
        if (w.empty()) {
            std::vector<Entry> items; std::string e, names;
            if (list_dir("/data/man", items, e)) {
                std::vector<std::string> n;
                for (const auto& it : items) if (!it.dir && it.name.size() > 4 && it.name.compare(it.name.size() - 4, 4, ".txt") == 0) n.push_back(it.name.substr(0, it.name.size() - 4));
                std::sort(n.begin(), n.end());
                for (const auto& x : n) names += (names.empty() ? "" : "  ") + x;
            }
            return "What manual page do you want? Try: man man, man ls\n" + (names.empty() ? std::string("(no pages found: is /data/man on the card?)") : "Available pages: " + names);
        }
        std::string name = w[0]; for (auto& c : name) c = char(tolower((unsigned char)c));
        if (!man_name_ok(name)) return "man: invalid page name '" + w[0] + "' (use letters, digits, . _ -)";
        const std::string path = "/data/man/" + name + ".txt";
        Entry e; std::string er;
        if (!stat_of(path, e, &er)) return er == "ERR missing" ? "No manual entry for " + name + "\n(is /data/man on the card? try: man -l)" : fail("man", name, er);
        if (e.dir) return "No manual entry for " + name + "\n(is /data/man on the card? try: man -l)";
        if (from > 0 && from >= e.size) return "man: " + name + ": offset " + std::to_string(from) + " is past the end (" + std::to_string(e.size) + " bytes)";
        std::string data; uint64_t off = from;
        while (off < e.size && data.size() < man_page_bytes) {
            const auto len = std::min<uint64_t>(1152, man_page_bytes - data.size());
            const auto r = run_("fs cat " + path + " " + std::to_string(off) + " " + std::to_string(len));
            if (!starts(r, "OK")) { if (data.empty()) return fail("man", name, r); break; }
            const auto sp = r.find(' ', 3);
            std::vector<uint8_t> chunk; if (sp == std::string::npos || !SdShell::b64_decode(r.substr(sp + 1), chunk) || chunk.empty()) { if (data.empty()) return fail("man", name, "ERR base64"); break; }
            data.append(chunk.begin(), chunk.end()); off += chunk.size();
        }
        data.erase(std::remove(data.begin(), data.end(), '\r'), data.end());
        std::string foot;
        if (!machine && from + data.size() < e.size) {
            const auto nl = data.rfind('\n');
            if (nl != std::string::npos) data.resize(nl + 1);
            foot = "\n-- more: man " + name + " --from=" + std::to_string(from + data.size()) + " (" + std::to_string(e.size) + " bytes in all) --";
        }
        if (!machine) while (!data.empty() && data.back() == '\n') data.pop_back();
        return data + foot;
    }
    std::string help() {
        return "File commands (paths start with /, flags work like the real tools):\n"
               "  ls [-1alhSrtdFR] [--color] [PATH...]   list files        cat [-n] FILE...   show a text file\n"
               "  cp [-r] SRC DST   copy (up to 1 MiB)     mv SRC DST         move or rename\n"
               "  rm [-rf] PATH...  delete                 mkdir DIR...       create folders (with parents)\n"
               "  rmdir DIR...      remove empty folders   stat PATH...       size, type and date\n"
               "  df [-h]           free space             cksum FILE...      CRC32 and size\n"
               "  man NAME          manual page (man -l lists them, man -k WORD searches)   help NAME   usage of one command\n"
               "System commands:\n"
               "  free  uptime  info  health  network  settings  hello  buttons  scan  reboot\n"
               "  ota PATH SHA256 / ota-status / ota-reboot   install firmware from the card\n"
               "Debug link (screenshots, simulated input, tracing):\n"
               "  enable 0|1   input KIND...   snapshot   capture 0|1   trace 0|1|navigation   log N   asset-status   (type a name for usage)\n"
               "Terminal: cd, pwd, clear, history, Tab completes, up/down recalls, Ctrl-L clears.\n"
               "Add --machine to any command for the compact format programs parse. 'fs' before a command is optional.";
    }

    // ---- device / debug-link commands (hello enable trace log capture snapshot pixels bmp input buttons settings asset-status) ----
    static std::string usage_of(const std::string& cmd) {
        if (cmd == "enable") return "usage: enable 0|1        (allow or block simulated input)";
        if (cmd == "trace") return "usage: trace 0|1|navigation   (start/stop the event trace)";
        if (cmd == "log") return "usage: log CURSOR        (read one trace record; start with 0)";
        if (cmd == "capture") return "usage: capture 0|1      (hold the display for a screenshot)";
        if (cmd == "pixels") return "usage: pixels GENERATION OFFSET COUNT   (RGB565 hex, raw)";
        if (cmd == "bmp") return "usage: bmp GENERATION OFFSET COUNT   (BMP bytes in base64, raw)";
        if (cmd == "input") return "usage: input activate|back|next|previous|cancel|up|down-direction|left|right\n"
                                   "       input down|move|up-pointer X Y     input scroll DX DY     input adjust N\n"
                                   "       input joystick X Y   input key NAME   input text WORDS   input button-down|button-up boot|pwr\n"
                                   "       (needs: enable 1)";
        return "";
    }
    static std::string sections(const std::string& body) {  // "a=1 b=2 | g0 x=1 | g1 ..." to blocks
        std::string out; size_t start = 0;
        while (start <= body.size()) {
            auto bar = body.find(" | ", start); const auto part = body.substr(start, bar == std::string::npos ? std::string::npos : bar - start);
            const auto words = split(part); std::vector<std::pair<std::string, std::string>> rows; std::string head;
            for (size_t i = 0; i < words.size(); ++i) {
                const auto e = words[i].find('=');
                if (e == std::string::npos || e == 0) { if (rows.empty() && head.empty() && i == 0) head = words[i]; else if (!rows.empty()) rows.back().second += " " + words[i]; else head += " " + words[i]; }
                else rows.emplace_back(words[i].substr(0, e), words[i].substr(e + 1));
            }
            if (!out.empty()) out += "\n\n";
            if (!head.empty()) out += "[" + head + "]\n";
            out += table(rows);
            if (bar == std::string::npos) break;
            start = bar + 3;
        }
        return out;
    }
    std::pair<bool, std::string> device(const std::string& cmd, const std::vector<std::string>& t) {
        static const char* const known[] = {"netstat", "stages", "scan", "hello", "enable", "trace", "log", "capture", "snapshot", "pixels", "bmp", "input", "buttons", "settings", "asset-status", "storage", "compile", "checked"};
        bool is = false; for (const char* k : known) if (cmd == k) is = true;
        if (!is) return {false, ""};
        std::string full = cmd; for (const auto& w : t) full += " " + w;
        const auto r = run_(full);
        const auto body = r.size() > 3 ? r.substr(3) : std::string();
        if (starts(r, "ERR")) {
            const auto code = r.size() > 4 ? r.substr(4) : std::string();
            if (code == "unsupported" || code == "syntax") { const auto u = usage_of(cmd); return {true, u.empty() ? cmd + ": not supported on this board" : u}; }
            if (code == "disabled") return {true, cmd + ": simulated input is off (run: enable 1)"};
            if (code == "unavailable") return {true, cmd + ": not available in this build"};
            if (code == "not_ready") return {true, cmd + ": the display is not ready yet, try again"};
            if (code == "stale") return {true, cmd + ": that snapshot is out of date, take a new one (snapshot)"};
            if (code == "range") return {true, cmd + ": a value is out of range" + (usage_of(cmd).empty() ? std::string() : "\n" + usage_of(cmd))};
            return {true, cmd + ": " + err_text(r)};
        }
        if (cmd == "hello") {
            const auto w = split(body); std::string in, tr, av, px;
            for (const auto& x : w) { if (starts(x, "input=")) in = x.substr(6); else if (starts(x, "trace=")) tr = x.substr(6); else if (starts(x, "trace_available=")) av = x.substr(16); else if (starts(x, "pixels=")) px = x.substr(7); }
            return {true, std::string("debug link ok\n") + "simulated input   " + (in == "1" ? "on" : "off") + "\ntrace             " + (tr == "1" ? "recording" : "off") + (av == "1" ? " (available)" : " (not in this build)") + "\nscreenshots       " + (px == "1" ? "available" : "not available")};
        }
        if (cmd == "scan" || cmd == "stages" || cmd == "netstat") return {true, table(kvrows(body))};
        if (cmd == "enable") return {true, t.size() && t[0] == "1" ? "simulated input is on" : "simulated input is off"};
        if (cmd == "trace") return {true, t.size() && t[0] == "1" ? "trace recording" : t.size() && t[0] == "0" ? "trace stopped" : "navigation trace started"};
        if (cmd == "capture") return {true, t.size() && t[0] == "1" ? "display held for capture" : "display released"};
        if (cmd == "snapshot") { const auto w = split(body); return {true, w.size() == 3 ? "snapshot " + w[0] + ": " + w[1] + "x" + w[2] + " pixels captured (read it with bmp " + w[0] + " OFFSET COUNT, or use the Screenshot tab)" : body}; }
        if (cmd == "pixels" || cmd == "bmp") return {true, std::to_string(body.size()) + " characters of " + (cmd == "bmp" ? "base64 BMP data" : "hex pixel data") + " (add --machine to get them)"};
        if (cmd == "log") {
            const auto w = split(body);
            if (w.size() >= 2 && w[0] == "lost") return {true, "trace records before #" + w[1] + " were overwritten; continue with: log " + w[1]};
            if (w.size() >= 2 && w[0] == "end") return {true, "no newer record yet; next is #" + w[1]};
            if (w.size() == 5) return {true, "#" + w[0] + "  t=" + w[1] + " us  " + w[2] + "  duration=" + w[3] + "  value=" + w[4]};
            return {true, body};
        }
        if (cmd == "input") return {true, "input sent"};
        if (cmd == "buttons") return {true, sections(body)};
        if (cmd == "asset-status") return {true, table(kvrows(body))};
        if (cmd == "storage" && !t.empty()) return {true, table(kvrows(body))};
        if (cmd == "compile") return {true, "compile queued: " + (t.empty() ? std::string() : t[0]) + " (see storage status)"};
        if (cmd == "checked") return {true, "checked screens forgotten; every screen is checked again in the background"};
        if (cmd == "settings") {
            std::string out; for (const auto& w : split(body)) {
                const auto e = w.find('=');
                if (e == std::string::npos || e == 0) { if (!out.empty() && out.back() == '\n') out.pop_back(); out += " " + w + "\n"; continue; }
                const auto k = w.substr(0, e), v = w.substr(e + 1);
                if (k == "diag") out += "diagnostic: " + v + "\n"; else out += k + " = " + v + "\n";
            }
            if (!out.empty()) out.pop_back();
            return {true, out};
        }
        return {true, body};
    }
    static std::vector<std::pair<std::string, std::string>> kvrows(const std::string& body) {
        std::vector<std::pair<std::string, std::string>> rows;
        for (const auto& w : split(body)) { const auto e = w.find('='); if (e != std::string::npos && e) rows.emplace_back(w.substr(0, e), w.substr(e + 1)); }
        return rows;
    }

    // ---- generic reply to readable text ----
    struct Json {
        const std::string& s;
        explicit Json(const std::string& text) : s(text) {}
        size_t i = 0; std::vector<std::pair<std::string, std::string>> out;
        void ws() { while (i < s.size() && isspace((unsigned char)s[i])) ++i; }
        std::string str() { std::string r; ++i; while (i < s.size() && s[i] != '"') { if (s[i] == '\\' && i + 1 < s.size()) ++i; r += s[i++]; } ++i; return r; }
        bool value(const std::string& key) {
            ws(); if (i >= s.size()) return false;
            if (s[i] == '{') { ++i; ws(); if (i < s.size() && s[i] == '}') { ++i; return true; }
                for (;;) { ws(); if (i >= s.size() || s[i] != '"') return false; const auto k = str(); ws(); if (i >= s.size() || s[i] != ':') return false; ++i; if (!value(key.empty() ? k : key + "." + k)) return false; ws(); if (i < s.size() && s[i] == ',') { ++i; continue; } if (i < s.size() && s[i] == '}') { ++i; return true; } return false; } }
            if (s[i] == '[') { ++i; unsigned n = 0; ws(); if (i < s.size() && s[i] == ']') { ++i; return true; }
                for (;;) { if (!value(key + "[" + std::to_string(n++) + "]")) return false; ws(); if (i < s.size() && s[i] == ',') { ++i; continue; } if (i < s.size() && s[i] == ']') { ++i; return true; } return false; } }
            if (s[i] == '"') { out.emplace_back(key, str()); return true; }
            const size_t b = i; while (i < s.size() && s[i] != ',' && s[i] != '}' && s[i] != ']' && !isspace((unsigned char)s[i])) ++i;
            out.emplace_back(key, s.substr(b, i - b)); return i > b;
        }
    };
    static std::string table(const std::vector<std::pair<std::string, std::string>>& rows) {
        size_t w = 0; for (const auto& r : rows) w = std::max(w, r.first.size());
        std::string out; for (const auto& r : rows) out += r.first + std::string(w - r.first.size() + 2, ' ') + r.second + "\n";
        if (!out.empty()) out.pop_back();
        return out;
    }
    std::string generic(const std::string& cmd, const std::string& r) {
        if (r.empty()) return cmd + ": command not found (type help)";
        if (starts(r, "ERR")) {
            if (r == "ERR unsupported") return cmd + ": command not found (type help)";
            return cmd + ": " + err_text(r);
        }
        std::string body = r.size() > 3 ? r.substr(3) : "";
        if (body.empty()) return "";
        if (body[0] == '{' || body[0] == '[') { Json j(body); if (j.value("")) return table(j.out); return body; }
        const auto words = split(body);
        bool all_kv = !words.empty(); for (const auto& w : words) if (w.find('=') == std::string::npos || w[0] == '=') all_kv = false;
        if (all_kv) { std::vector<std::pair<std::string, std::string>> rows; for (const auto& w : words) { const auto e = w.find('='); rows.emplace_back(w.substr(0, e), w.substr(e + 1)); } return table(rows); }
        return body;
    }
};
}
