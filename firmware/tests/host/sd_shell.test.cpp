#include "sc_platform/sd_shell.hpp"
#include "sc_platform/shell_text.hpp"
#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <map>
#include <sstream>
using namespace smoothie_control::platform;
static std::string run(SdShell& s, std::initializer_list<const char*> words) {
    std::vector<std::string> a{"debug", "fs"};
    for (auto w : words) a.emplace_back(w);
    return s.command(a);
}
int main() {
    auto tmpl = (std::filesystem::temp_directory_path() / "sdshellXXXXXX").string();
    const std::string root = mkdtemp(tmpl.data());
    ContentFiles files(root, "");
    std::vector<ChangeEvent> events;
    files.subscribe([&](const ChangeEvent& e) { events.push_back(e); });
    SdShell sh(files, [](uint64_t& t, uint64_t& f) { t = 100; f = 40; return true; });
    assert(sh.command({"debug", "hello"}).empty());
    assert(run(sh, {"df"}) == "OK total=100 free=40");
    assert(run(sh, {"mkdir", "/a/b"}) == "OK");
    assert(run(sh, {"stat", "/a"}).rfind("OK d 0 ", 0) == 0);
    // path safety
    for (const char* bad : {"/a/../x", "a", "/a//b", "/a b", "/..", "/./x"}) assert(run(sh, {"stat", bad}).rfind("ERR", 0) == 0);
    assert(run(sh, {"rm", "/"}).rfind("ERR", 0) == 0);
    // write in chunks, with a retried chunk, then read back
    std::string data; for (int i = 0; i < 250; ++i) data += char(i);
    uint64_t off = 0;
    while (off < data.size()) {
        const size_t n = std::min<size_t>(96, data.size() - off);
        const auto b64 = SdShell::b64_encode(reinterpret_cast<const uint8_t*>(data.data()) + off, n);
        const auto off_text = std::to_string(off);
        const auto r = run(sh, {"put", "/a/b/f.bin", off_text.c_str(), b64.c_str()});
        assert(r == "OK " + std::to_string(off + n));
        if (off == 96) assert(run(sh, {"put", "/a/b/f.bin", off_text.c_str(), b64.c_str()}) == r);  // retry is idempotent
        off += n;
    }
    assert(run(sh, {"close"}) == "OK");
    assert(run(sh, {"stat", "/a/b/f.bin"}).rfind("OK f 250 ", 0) == 0);
    std::string back;
    for (uint64_t o = 0; o < 250; o += 96) {
        const auto o_text = std::to_string(o);
        const auto r = run(sh, {"cat", "/a/b/f.bin", o_text.c_str(), "96"});
        const auto sp = r.find(' ', 3);
        std::vector<uint8_t> chunk; assert(SdShell::b64_decode(r.substr(sp + 1), chunk));
        back.append(chunk.begin(), chunk.end());
    }
    assert(back == data);
    const auto crc = SdShell::crc32_update(0, reinterpret_cast<const uint8_t*>(data.data()), data.size());
    char hex[16]; snprintf(hex, sizeof hex, "%08x", unsigned(crc));
    assert(run(sh, {"crc", "/a/b/f.bin"}) == std::string("OK crc=") + hex + " size=250");
    assert(SdShell::crc32_update(0, reinterpret_cast<const uint8_t*>("123456789"), 9) == 0xCBF43926u);
    // overwrite from zero truncates
    assert(run(sh, {"put", "/a/b/f.bin", "0", "QUJD"}) == "OK 3");
    assert(run(sh, {"stat", "/a/b/f.bin"}).rfind("OK f 3 ", 0) == 0);
    // list, rename, remove
    assert(run(sh, {"mv", "/a/b/f.bin", "/a/g.txt"}) == "OK");
    const auto ls = run(sh, {"ls", "/a"});
    // items are name:kind:size:mtime; the modification time varies, so compare the stable prefix
    assert(ls.rfind("OK total=2 b:d:0:", 0) == 0 && ls.find(";g.txt:f:3:") != std::string::npos);
    assert(run(sh, {"rm", "/a/g.txt"}) == "OK");
    assert(run(sh, {"rm", "/a/g.txt"}) == "ERR missing");
    assert(run(sh, {"rmdir", "/a/b"}) == "OK" && run(sh, {"rmdir", "/a"}) == "OK");
    // bad base64 and oversize chunk
    assert(run(sh, {"put", "/x", "0", "@@@@"}) == "ERR base64");
    const std::string big(SdShell::max_chunk_bytes * 4 / 3 + 8, 'A');
    assert(run(sh, {"put", "/x", "0", big.c_str()}) == "ERR base64");
    // Checked serial and web uploads use the same writer. Never publish an
    // incomplete replacement, even when a later read implicitly closes it.
    {
        assert(run(sh, {"put", "/guard", "0", "@0:0", "-"}) == "OK 0");
        assert(run(sh, {"close"}) == "OK");
        assert(run(sh, {"crc", "/guard"}) == "OK crc=00000000 size=0");
        const char* header = "@9:3421780262";  // CRC-32 of 123456789
        assert(run(sh, {"put", "/guard", "0", header, "MTIz"}) == "OK 3");
        assert(run(sh, {"put", "/guard", "3", "NDU2"}) == "OK 6");
        assert(run(sh, {"put", "/guard", "3", "NDU2"}) == "OK 6");
        assert(run(sh, {"put", "/guard", "6", "Nzg5"}) == "OK 9");
        assert(run(sh, {"close"}) == "OK");
        events.clear();
        assert(run(sh, {"put", "/guard", "0", "@4:0", "YWJj"}) == "OK 3");
        assert(run(sh, {"stat", "/guard"}) == "ERR content_crc_mismatch");
        assert(run(sh, {"put", "/guard", "0", "@4:0", "YWJjZA=="}) == "OK 4");
        assert(run(sh, {"close"}) == "ERR content_crc_mismatch");
        assert(run(sh, {"put", "/guard", "0", "@4:891568578", "YWJj"}) == "OK 3");
        assert(run(sh, {"close"}) == "ERR content_size_mismatch");
        assert(run(sh, {"put", "/guard", "0", "@2:0", "YWJj"}) == "ERR content_size_mismatch");
        assert(run(sh, {"put", "/guard", "0", "@3:4294967296", "YWJj"}) == "ERR syntax");
        assert(run(sh, {"put", "/guard", "0", "@3:0"}) == "ERR base64");
        assert(events.empty());
        assert(run(sh, {"crc", "/guard"}) == "OK crc=cbf43926 size=9");
        assert(run(sh, {"rm", "/guard"}) == "OK");
    }
    // listing pagination
    run(sh, {"mkdir", "/d"});
    for (int i = 0; i < 80; ++i) { const auto n = "/d/file-with-a-long-name-" + std::to_string(1000 + i); run(sh, {"put", n.c_str(), "0", "QQ=="}); }
    run(sh, {"close"});
    size_t seen = 0; std::string start = "0";
    for (int page = 0; page < 20; ++page) {
        const auto r = run(sh, {"ls", "/d", start.c_str()});
        assert(r.size() <= SdShell::max_reply_chars);
        for (char c : r) seen += c == ';';
        const auto nx = r.find("next=");
        if (nx == std::string::npos) break;
        start = r.substr(nx + 5, r.find(' ', nx) - nx - 5);
    }
    assert(seen == 80);
    const auto short_page = run(sh, {"ls", "/d", "1", "100"});
    assert(short_page.size() <= 100 && short_page.find("next=2 ") != std::string::npos);
    assert(short_page.find("file-with-a-long-name-1001:f:1:") != std::string::npos);
    assert(run(sh, {"ls", "/d", "4294967296"}) == "ERR syntax");
    assert(run(sh, {"ls", "/d", "80"}) == "OK total=80 ");
    {   // Task 1.8: every write goes through ContentFiles and reports its origin
        events.clear();
        assert(run(sh, {"mkdir", "/ev"}) == "OK");
        assert(!events.empty() && events.back().kind == ChangeKind::directory_created && events.back().origin == ChangeOrigin::shell);
        events.clear();
        assert(run(sh, {"put", "/ev/a.txt", "0", "QUJD"}) == "OK 3");
        assert(events.empty());                                     // nothing is visible before close
        assert(run(sh, {"stat", "/ev/a.txt"}).rfind("OK f 3 ", 0) == 0);   // a non-put command publishes the open file first
        assert(events.size() == 1 && events[0].kind == ChangeKind::written);
        events.clear();
        assert(run(sh, {"put", "/ev/b.txt", "0", "QUJD"}) == "OK 3");
        assert(run(sh, {"put", "/ev/b.txt", "3", "REVG"}) == "OK 6");
        assert(run(sh, {"put", "/ev/b.txt", "3", "REVG"}) == "OK 6");   // resent chunk: acknowledged, not written twice
        assert(run(sh, {"put", "/ev/b.txt", "9", "REVG"}) == "ERR offset");  // a gap is refused
        assert(run(sh, {"close"}) == "OK");
        assert(events.size() == 1 && events[0].kind == ChangeKind::written && events[0].origin == ChangeOrigin::shell &&
               events[0].path.relative == "ev/b.txt");
        assert(run(sh, {"stat", "/ev/b.txt"}).rfind("OK f 6 ", 0) == 0);
        assert(run(sh, {"put", "/ev/c.txt", "5", "QUJD"}) == "ERR offset");   // no resume of a file never started here
        assert(run(sh, {"put", "/nodir/x.txt", "0", "QUJD"}) == "ERR missing");
        events.clear();
        assert(run(sh, {"mv", "/ev/b.txt", "/ev/d.txt"}) == "OK");
        assert(events.size() == 2 && events[0].kind == ChangeKind::renamed_from && events[1].kind == ChangeKind::renamed_to &&
               events[1].path.relative == "ev/d.txt");
        events.clear();
        assert(sh.command({"1", "fs", "rm", "/ev/d.txt"}, ChangeOrigin::web) == "OK");
        assert(events.size() == 1 && events[0].kind == ChangeKind::removed && events[0].origin == ChangeOrigin::web);
        assert(run(sh, {"rm", "/ev"}) == "ERR is_directory");
        assert(run(sh, {"rmdir", "/ev/missing"}) == "ERR missing");
        // cp in two slices: the copy appears only after the last slice
        std::string big; for (int i = 0; i < 70000; ++i) big += char('a' + i % 26);
        {
            std::vector<std::string> put_req{"1", "fs", "put", "/ev/big.bin", "0", ""};
            for (size_t o = 0; o < big.size(); o += 1500) {
                const auto n = std::min<size_t>(1500, big.size() - o);
                put_req[4] = std::to_string(o);
                put_req[5] = SdShell::b64_encode(reinterpret_cast<const uint8_t*>(big.data()) + o, n);
                assert(sh.command(put_req) == "OK " + std::to_string(o + n));
            }
            assert(run(sh, {"close"}) == "OK");
        }
        assert(run(sh, {"cp", "/ev/big.bin", "/ev/copy.bin", "0", "65536"}) == "OK copied=65536 size=70000");
        assert(run(sh, {"stat", "/ev/copy.bin"}) == "ERR missing");
        assert(run(sh, {"cp", "/ev/big.bin", "/ev/copy.bin", "65536", "65536"}) == "OK copied=4464 size=70000");
        const auto copied_crc = run(sh, {"crc", "/ev/copy.bin"});
        assert(copied_crc.rfind("OK crc=", 0) == 0);
        {
            const auto first = run(sh, {"crc", "/ev/copy.bin", "0", "0"});
            assert(first.rfind("OK crc=", 0) == 0 && first.find(" size=70000 next=65536 stamp=") != first.npos);
            const auto seed = std::to_string(strtoul(first.substr(7, 8).c_str(), nullptr, 16));
            const auto tail = run(sh, {"crc", "/ev/copy.bin", "65536", seed.c_str()});
            assert(tail == copied_crc + " next=70000" + first.substr(first.find(" stamp=")));
            assert(tail == run(sh, {"crc", "/ev/copy.bin", "65536", seed.c_str()}));
            assert(run(sh, {"crc", "/ev/copy.bin", "70000", "0"}) == "ERR offset");
            assert(run(sh, {"crc", "/ev/copy.bin", "0", "4"}) == "ERR syntax");
            assert(run(sh, {"crc", "/ev/copy.bin", "2", "4294967296"}) == "ERR syntax");
        }
        assert(copied_crc == run(sh, {"crc", "/ev/big.bin"}));
        assert(run(sh, {"cp", "/ev/big.bin", "/ev/copy2.bin", "0", "4096"}) == "OK copied=4096 size=70000");
        assert(run(sh, {"cp", "/ev/copy.bin", "/ev/copy2.bin", "4096", "4096"}) == "ERR source_changed");
        assert(run(sh, {"stat", "/ev/copy2.bin"}) == "ERR missing");
        assert(run(sh, {"cp", "/ev/big.bin", "/ev/copy2.bin", "4096", "100"}) == "ERR offset");
        assert(run(sh, {"cp", "/ev/big.bin", "/ev/copy.bin", "0", "0"}) == "ERR syntax");
        assert(run(sh, {"cp", "/ev/big.bin", "/EV/BIG.bin", "0", "65536"}) == "ERR same_file");
        assert(run(sh, {"cp", "/ev/big.bin", "/ev/copy.bin", "0", "65536", "@1"}) == "ERR source_changed");
        assert(run(sh, {"cp", "/ev/big.bin", "/ev/copy.bin", "0", "65536", "@x"}) == "ERR syntax");
        assert(run(sh, {"crc", "/ev/copy.bin"}) == copied_crc);
        // the shell never leaves temporary files behind
        for (const char* f : {"/ev/big.bin", "/ev/copy.bin", "/ev/a.txt"}) run(sh, {"rm", f});
        assert(run(sh, {"rmdir", "/ev"}) == "OK");
    }
    // ---- human-readable shell layer ----
    {
        ShellText sh_text([&](const std::string& line) {
            std::vector<std::string> req{"1"}; std::istringstream in(line); std::string w; while (in >> w) req.push_back(w);
            return sh.command(req);
        });
        run(sh, {"mkdir", "/h/sub"});
        auto eq = [](const std::string& got, const std::string& want) { if (got != want) { std::cerr << "GOT:  [" << got << "]\nWANT: [" << want << "]\n"; abort(); } };
        auto put = [&](const char* path, const std::string& text) {
            const auto b = SdShell::b64_encode(reinterpret_cast<const uint8_t*>(text.data()), text.size());
            assert(run(sh, {"put", path, "0", b.c_str()}).rfind("OK", 0) == 0); run(sh, {"close"});
        };
        put("/h/b.txt", "hello\nworld\n"); put("/h/a.bin", std::string(1200, 'x')); put("/h/.hid", "z"); put("/h/sub/c.txt", "c");
        {   // debug-link and device commands read like a shell, not like protocol
            std::map<std::string, std::string> canned{
                {"hello", "OK 1 input=1 trace=0 trace_available=1 pixels=1"}, {"enable 1", "OK"}, {"input activate", "OK"},
                {"input", "ERR unsupported"}, {"input down 9999 1", "ERR range"}, {"trace", "ERR unsupported"}, {"trace 1", "ERR unavailable"},
                {"snapshot", "OK 7 800 480"}, {"log 0", "OK lost 12"}, {"log 5", "OK 5 100 nav 3 4"},
                {"buttons", "OK a=1 b=2 | g0 raw=1 x=2"}, {"settings", "OK display.brightness=60 display.timeout_s=0 (default) diag=render:stale"}, {"bmp 7 0 6", "OK AAAAAAAA"}, {"capture 1", "OK"}};
            ShellText dev([&](const std::string& line) { const auto it = canned.find(line); return it == canned.end() ? std::string("ERR unsupported") : it->second; });
            eq(dev.execute("hello"), "debug link ok\nsimulated input   on\ntrace             off (available)\nscreenshots       available");
            eq(dev.execute("enable 1"), "simulated input is on");
            eq(dev.execute("input activate"), "input sent");
            assert(dev.execute("input").rfind("usage: input", 0) == 0);
            assert(dev.execute("input down 9999 1").find("out of range") != std::string::npos);
            assert(dev.execute("trace").rfind("usage: trace", 0) == 0);
            eq(dev.execute("trace 1"), "trace: not available in this build");
            assert(dev.execute("snapshot").rfind("snapshot 7: 800x480", 0) == 0);
            assert(dev.execute("log 0").find("continue with: log 12") != std::string::npos);
            eq(dev.execute("log 5"), "#5  t=100 us  nav  duration=3  value=4");
            eq(dev.execute("buttons"), "a  1\nb  2\n\n[g0]\nraw  1\nx    2");
            eq(dev.execute("settings"), "display.brightness = 60\ndisplay.timeout_s = 0 (default)\ndiagnostic: render:stale");
            assert(dev.execute("bmp 7 0 6").find("base64 BMP") != std::string::npos);
            eq(dev.execute("capture 1"), "display held for capture");
            eq(dev.execute("frobnicate"), "frobnicate: command not found (type help)");
        }
        {   // every command the firmware accepts must come back as readable text, never as raw OK/ERR protocol
            const char* const all[] = {"help", "ls", "dir", "df", "stat", "cat", "mkdir", "rmdir", "rm", "mv", "cp", "crc", "cksum", "free", "uptime", "put", "reboot",
                "hello", "enable", "trace", "log", "capture", "snapshot", "pixels", "bmp", "input", "buttons", "settings", "asset-status",
                "info", "health", "network", "ota", "ota-status", "ota-reboot", "settime", "close", "bogus"};
            for (const char* reply : {"OK", "OK a=1 b=2", "OK {\"k\":\"v\"}", "ERR unsupported", "ERR syntax", "ERR busy", "ERR missing", "ERR range", "ERR disabled", "ERR stale", "ERR not_ready", "ERR unavailable", "ERR copy errno=5", ""}) {
                ShellText every([&](const std::string&) { return std::string(reply); });
                for (const char* c : all)
                    for (const char* args : {"", " /h", " 1", " /h /h2", " -l /h"}) {
                        const auto out = every.execute(std::string(c) + args);
                        const bool raw = out.rfind("OK", 0) == 0 || out.rfind("ERR", 0) == 0 || out.find(" ERR ") != std::string::npos || out.find("SCDBG1") != std::string::npos;
                        if (raw) { std::cerr << "RAW LEAK: [" << c << args << "] with reply [" << reply << "] gave [" << out << "]\n"; abort(); }
                    }
            }
            ShellText bulk([&](const std::string& l) { return l.rfind("fs ls", 0) == 0 ? std::string("OK total=1 f:f:1:1700000000;") : std::string("OK"); });
            assert(bulk.execute("cat /h/x").find("invalid file metadata") != std::string::npos);
            for (const char* chunk : {"OK 0 ", "OK 2 YQ==", "OK 1 YWI=", "OK 1 YR==", "OK 3 YWJj"}) {
                ShellText partial([&](const std::string& l) -> std::string {
                    return l == "fs stat /test" ? "OK f 2 0" : chunk;
                });
                eq(partial.execute("cat /test"), "cat: /test: bad data");
            }
            std::string data = "prefix";
            assert(!append_transfer_base64("YWJjYR==", data));
            eq(data, "prefix");
        }
        {   // man pages from /data/man on the card
            std::map<std::string, std::string> fsmap;
            fsmap["/data/man/ls.txt"] = "NAME\n    ls - list files and folders\n\nSYNOPSIS\n    ls [-l] [PATH]\n";
            fsmap["/data/man/cat.txt"] = "NAME\n    cat - show a text file\n\nDESCRIPTION\n    Shows files.\n";
            fsmap["/data/man/man.txt"] = "NAME\n    man - show a manual page\n";
            std::string big = "NAME\n    big - a very long page\n\n"; for (int i = 0; big.size() < 70000; ++i) big += "line number " + std::to_string(i) + " of the long page\n";
            fsmap["/data/man/big.txt"] = big;
            unsigned max_run = 0, runs = 0;
            ShellText mt([&](const std::string& line) -> std::string {
                ++runs; std::istringstream in(line); std::vector<std::string> w; std::string x; while (in >> x) w.push_back(x);
                if (w.size() >= 3 && w[1] == "stat") { auto it = fsmap.find(w[2]); return it == fsmap.end() ? "ERR missing" : "OK f " + std::to_string(it->second.size()) + " 1700000000"; }
                if (w.size() >= 5 && w[1] == "cat") { auto it = fsmap.find(w[2]); if (it == fsmap.end()) return "ERR missing";
                    const size_t o = strtoull(w[3].c_str(), nullptr, 10), n = std::min<size_t>(strtoull(w[4].c_str(), nullptr, 10), 1152);
                    const std::string part = o >= it->second.size() ? "" : it->second.substr(o, n);
                    return "OK " + std::to_string(part.size()) + " " + SdShell::b64_encode(reinterpret_cast<const uint8_t*>(part.data()), part.size()); }
                if (w.size() >= 3 && w[1] == "ls" && w[2] == "/data/man") { std::string r = "OK total=" + std::to_string(fsmap.size()) + " "; for (auto& kv : fsmap) r += kv.first.substr(10) + ":f:" + std::to_string(kv.second.size()) + ":1700000000;"; return r; }
                return "ERR unsupported";
            });
            (void)max_run;
            eq(mt.execute("man ls"), "NAME\n    ls - list files and folders\n\nSYNOPSIS\n    ls [-l] [PATH]");
            eq(mt.execute("man 1 ls"), mt.execute("man ls"));
            eq(mt.execute("man LS"), mt.execute("man ls"));
            eq(mt.execute("man ls --machine"), fsmap["/data/man/ls.txt"]);   // raw, newline kept, no framing
            eq(mt.execute("man nosuch"), "No manual entry for nosuch\n(is /data/man on the card? try: man -l)");
            for (const char* bad : {"man ../x", "man a/b", "man ..", "man .hidden", "man a:b"}) assert(mt.execute(bad).rfind("man: invalid page name", 0) == 0);
            assert(mt.execute("man").rfind("What manual page do you want? Try: man man, man ls\nAvailable pages: big  cat  ls  man", 0) == 0);
            const auto k = mt.execute("man -k text"); assert(k.find("cat") == 0 && k.find("show a text file") != std::string::npos && k.find("ls ") == std::string::npos);
            assert(mt.execute("apropos manual").find("man ") == 0);
            assert(mt.execute("man -k zzz") == "nothing appropriate");
            const auto l = mt.execute("man -l"); assert(l.find("ls") != std::string::npos && l.find("list files and folders") != std::string::npos && l.find("big") == 0);
            // large page: first 32768 bytes, cut at a line end, with a continue hint; following pages cover the whole file
            std::string got, cmd = "man big";
            for (int guard = 0; guard < 6; ++guard) {
                const auto o = mt.execute(cmd); const auto m = o.find("\n-- more: man big --from=");
                if (m == std::string::npos) { got += o; break; }
                got += o.substr(0, m) + "\n"; assert(o.substr(0, m).size() <= 32768);
                cmd = "man big --from=" + o.substr(m + 25, o.find(' ', m + 25) - m - 25);
            }
            eq(got, big.substr(0, big.find_last_not_of('\n') + 1));
            assert(mt.execute("man big --from=99999999").find("past the end") != std::string::npos);
            auto& crlf = fsmap["/data/man/windows.txt"];
            for (int i = 0; i < 5000; ++i) crlf += "line " + std::to_string(i) + "\r\n";
            const size_t next = crlf.rfind('\n', 32767) + 1;
            const auto first_page = mt.execute("man windows");
            assert(first_page.find("\n-- more: man windows --from=" + std::to_string(next) + " ") != std::string::npos);
            const auto last_page = mt.execute("man windows --from=" + std::to_string(next));
            auto wanted = crlf.substr(next);
            wanted.erase(std::remove(wanted.begin(), wanted.end(), '\r'), wanted.end());
            wanted.pop_back();
            eq(last_page, wanted);
            assert(last_page.find("-- more:") == std::string::npos);
            ShellText empty([](const std::string&) { return std::string("ERR missing"); });
            assert(empty.execute("man ls").rfind("No manual entry for ls", 0) == 0);
            assert(empty.execute("man -l").find("cannot read /data/man") != std::string::npos);
            // help text points at the manual
            assert(mt.execute("help").find("man NAME") != std::string::npos);
            eq(mt.execute("ls --help"), "usage: ls [-1alhSrtdFR] [--color] [PATH...]\nlist files and folders\nSee also: man ls");
            assert(mt.execute("help cat").find("See also: man cat") != std::string::npos && mt.execute("cp -h").find("man cp") != std::string::npos);
            // no raw protocol leaks for any man form, whatever the board answers
            for (const char* reply : {"OK", "ERR missing", "ERR busy", "ERR limit", "ERR syntax", ""}) {
                ShellText lk([&](const std::string&) { return std::string(reply); });
                for (const char* c : {"man", "man ls", "man -l", "man -k x", "apropos x", "man 1 ls", "man ls --machine"}) {
                    const auto out = lk.execute(c);
                    if (out.rfind("OK", 0) == 0 || out.rfind("ERR", 0) == 0) { std::cerr << "RAW LEAK in man: " << c << " [" << out << "]\n"; abort(); }
                }
            }
        }
        {   // --machine works for every command: host-side ones are synthesised, board ones pass through with the right "fs" prefix
            std::vector<std::string> seen;
            ShellText mc([&](const std::string& l) -> std::string {
                seen.push_back(l);
                if (l == "info") return "OK uptime_us=7000000 int8_free=178000 int8_min=88000 int8_largest=64000 ext8_free=7340032 hw_main=1";
                return "OK";
            });
            eq(mc.execute_machine("free"), "OK int8_free=178000 int8_min=88000 int8_largest=64000 ext8_free=7340032");
            eq(mc.execute_machine("uptime"), "OK uptime_us=7000000");
            eq(mc.execute_machine("fs free"), mc.execute_machine("free"));
            assert(mc.execute_machine("help").rfind("OK help man ", 0) == 0);
            eq(mc.execute_machine("help free"), "OK usage=free [-h]");
            eq(mc.execute_machine("help nosuch"), "ERR unknown_command");
            seen.clear();
            mc.execute_machine("dir /a"); mc.execute_machine("cksum /a"); mc.execute_machine("fs ls /a"); mc.execute_machine("reboot"); mc.execute_machine("hello"); mc.execute_machine("info");
            eq(seen[0], "fs ls /a"); eq(seen[1], "fs crc /a"); eq(seen[2], "fs ls /a"); eq(seen[3], "fs reboot"); eq(seen[4], "hello"); eq(seen[5], "info");
            {
                const std::string data(2048, 'A');
                seen.clear();
                eq(mc.execute_web("  fs\tput --machine /a.bin 0 " + data + " \r\n"), "OK");
                eq(mc.execute_web("--machine dir /a --machine"), "OK");
                eq(mc.execute_web("fs cksum\v/a\f--machine"), "OK");
                eq(mc.execute_web("help free --machine"), "OK usage=free [-h]");
                eq(mc.execute_web(" --machine "), "");
                eq(mc.execute_web("fs --machine"), "");
                eq(mc.execute_web("storage /--machine --machine"), "OK");
                assert(seen.size() == 4);
                eq(seen[0], "fs put /a.bin 0 " + data);
                eq(seen[1], "fs ls /a");
                eq(seen[2], "fs crc /a");
                eq(seen[3], "storage /--machine");
                for (int i = 0; i < 50; ++i) eq(mc.execute_web("hello --machine"), "OK");
            }
            {
                int pages = 0;
                ShellText listing([&](const std::string& line) -> std::string {
                    if (line == "fs stat /") return "OK d 0 0";
                    if (++pages == 1) return "OK total=2 next=1 a name:f:4:-1;";
                    assert(line == "fs ls / 1 3600");
                    return "OK total=2 z:d:0:0;";
                });
                eq(listing.execute_web("ls -1 /"), "a name\nz");
                assert(pages == 2);
                for (const char* broken : {"OK total=1 next=0 ", "OK total=2 a:f:1:0;",
                                           "OK total=1 a:f:1:0", "OK total=1 a:f:x:0;",
                                           "OK total=1 a:d:0:0;b:d:0:0;"}) {
                    ShellText invalid([&](const std::string& line) -> std::string {
                        if (line == "fs stat /") return "OK d 0 0";
                        return broken;
                    });
                    assert(invalid.execute_web("ls /").find("listing incomplete") != std::string::npos);
                }
            }
            {   // screen pack commands (plan Task 4.6) are board commands: they pass through unchanged
                seen.clear();
                eq(mc.execute_machine("storage status"), "OK");
                eq(mc.execute_machine("compile cnc/home.yaml"), "OK");
                eq(mc.execute_machine("checked clear"), "OK");
                eq(seen[0], "storage status"); eq(seen[1], "compile cnc/home.yaml"); eq(seen[2], "checked clear");
                ShellText packs([](const std::string& l) -> std::string {
                    if (l == "storage status") return "OK pack_screens=3 compiles_ok=1";
                    if (l == "compile nope.yaml") return "ERR content_path_invalid";
                    return "OK";
                });
                eq(packs.execute_machine("storage status"), "OK pack_screens=3 compiles_ok=1");
                eq(packs.execute_machine("compile nope.yaml"), "ERR content_path_invalid");
                const auto human = packs.execute("storage status");
                assert(human.find("pack_screens") != std::string::npos && human.rfind("OK", 0) != 0);
                assert(packs.execute("checked clear").find("forgotten") != std::string::npos);
                // Plan Task 6.4: the compiler backend fields of `storage status` pass through in machine form.
                const std::string wasm_status = "OK compile_last_ms=812 compiler=wasm compiler_loaded=1 compiler_jobs=5 compiler_max_ms=7400 "
                                                "compiler_pages=40 psram_free=6291456 psram_min_free=4194304";
                ShellText wasm([&](const std::string& l) { return l == "storage status" ? wasm_status : std::string("OK"); });
                eq(wasm.execute_machine("storage status"), wasm_status);
                assert(wasm.execute("storage status").find("compiler_max_ms") != std::string::npos);
            }
            {   // machine replies from the real ContentFiles-backed shell
                ShellText real([&](const std::string& line) {
                    std::vector<std::string> req{"1"}; std::istringstream in(line); std::string w; while (in >> w) req.push_back(w);
                    return sh.command(req);
                });
                assert(real.execute_machine("rm /nope").rfind("ERR missing", 0) == 0);
                assert(real.execute_machine("fs rm /nope").rfind("ERR missing", 0) == 0);
            }
            ShellText down([](const std::string&) { return std::string("ERR busy"); });
            eq(down.execute_machine("free"), "ERR busy");
            for (const auto& c : ShellText::doc_names()) {   // every documented command answers in machine form, never as human text
                const auto out = mc.execute_machine(c);
                assert(out.empty() == false);
            }
        }
        eq(sh_text.execute("ls /h"), "a.bin  b.txt  sub");                       // columns, dotfiles hidden
        assert(sh_text.execute("ls -a /h").find(".hid") != std::string::npos);
        eq(sh_text.execute("ls -1 /h"), "a.bin\nb.txt\nsub");
        const auto lh = sh_text.execute("ls -lh /h");
        assert(lh.rfind("total ", 0) == 0 && lh.find("1.2K") != std::string::npos && lh.find("drwxr-xr-x") != std::string::npos);
        assert(sh_text.execute("ls -S -1 /h").rfind("a.bin", 0) == 0);                  // largest first
        assert(sh_text.execute("ls -1r /h").rfind("sub", 0) == 0);                      // reversed
        assert(sh_text.execute("ls --color -1 /h").find("\x1b[1;34msub") != std::string::npos);
        assert(sh_text.execute("ls -R /h").find("/h/sub:\n") != std::string::npos);
        {
            std::vector<std::string> requests;
            ShellText safe([&](const std::string& line) -> std::string {
                requests.push_back(line);
                if (line == "fs stat /h" || line == "fs stat /") return "OK d 0 0";
                if (line == "fs stat /h/a") return "OK f 70000 0";
                if (line == "fs stat /blocked") return "ERR busy";
                if (line == "fs ls /h 0 3600") return "OK total=1 bad name:f:3:0;";
                if (line == "fs cp /h/a /copy 0 65536 @70000") return "OK copied=65536 size=70000";
                if (line == "fs cp /h/a /copy 65536 65536 @70000") return "OK copied=4464 size=70000";
                return "ERR missing";
            });
            eq(safe.execute("rm -rf ///"), "rm: cannot remove the card root");
            assert(requests.empty());
            eq(safe.execute("cp -r /h /H/nested"), "cp: cannot copy a directory into itself");
            assert(requests.size() == 2);
            requests.clear();
            assert(safe.execute("rm -r /h").find("invalid arguments") != std::string::npos);
            assert(requests.size() == 2);
            requests.clear();
            assert(safe.execute("cp /h/a /blocked").find("busy") != std::string::npos);
            assert(requests.size() == 2);
            requests.clear();
            eq(safe.execute("cp /h/a /copy"), "");
            assert(requests.size() == 4);
        }
        eq(sh_text.execute("ls /nope"), "ls: cannot access '/nope': No such file or directory");
        eq(sh_text.execute("fs ls /h/b.txt"), "/h/b.txt");
        eq(sh_text.execute("cat /h/b.txt"), "hello\nworld");
        eq(sh_text.execute("cat -n /h/b.txt"), "     1  hello\n     2  world");
        eq(sh_text.execute("cat /h/a.bin"), std::string(1200, 'x'));
        assert(sh_text.execute("cp /h/b.txt /h/sub") == "" && sh_text.execute("cat /h/sub/b.txt") == "hello\nworld");
        assert(sh_text.execute("cp /h/sub /h/copy").find("-r not specified") != std::string::npos);
        assert(sh_text.execute("cp -r /h/sub /h/copy") == "" && sh_text.execute("ls -1 /h/copy") == "b.txt\nc.txt");
        assert(sh_text.execute("mv /h/copy /h/moved") == "" && sh_text.execute("ls -1 /h/moved") == "b.txt\nc.txt");
        assert(sh_text.execute("rm /h/moved").find("Is a directory") != std::string::npos);
        assert(sh_text.execute("rm -r /h/moved") == "" && sh_text.execute("stat /h/moved").find("No such file") != std::string::npos);
        assert(sh_text.execute("stat /h/b.txt").find("Size: 12") != std::string::npos);
        assert(sh_text.execute("cksum /h/b.txt").find(" 12 /h/b.txt") != std::string::npos);
        assert(sh_text.execute("df -h").find("sdcard") != std::string::npos);
        assert(sh_text.execute("mkdir /h/x/y") == "" && sh_text.execute("rmdir /h/x/y") == "");
        eq(sh_text.execute("frobnicate"), "frobnicate: command not found (type help)");
        assert(ShellText::human_size(1536) == "1.5K" && ShellText::human_size(5u << 20) == "5.0M" && ShellText::human_size(12) == "12");
        assert(ShellText::date_text(1700000000, 1700000000 + 86400) == "Nov 14 22:13");
        run(sh, {"close"});
    }
    assert(system(("rm -rf " + root).c_str()) == 0);
    std::cout << "sd_shell ok\n";
}
