#include "keyboard_input.hpp"
#include <algorithm>
#include <array>
#include <cerrno>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>
namespace smoothie_control::linux_host {
namespace {
struct Cap { const char* normal = nullptr; const char* shifted = nullptr; const char* altgr = nullptr; };
using Table = std::array<Cap, 128>;

void row(Table& t, int first, const char* normal, const char* shifted) {   // one character per key, ASCII only
    for (int i = 0; normal[i] != 0; ++i) {
        static thread_local char store[2 * 128][2]; static thread_local int next = 0;
        char* a = store[next++ % 256]; a[0] = normal[i]; a[1] = 0;
        char* b = store[next++ % 256]; b[0] = shifted[i]; b[1] = 0;
        t[std::size_t(first + i)].normal = a; t[std::size_t(first + i)].shifted = b;
    }
}
void keypad(Table& t) {   // number lock assumed on
    row(t, KEY_KP7, "789", "789"); row(t, KEY_KP4, "456", "456"); row(t, KEY_KP1, "123", "123");
    t[KEY_KP0] = {"0", "0"}; t[KEY_KPDOT] = {".", "."}; t[KEY_KPPLUS] = {"+", "+"}; t[KEY_KPMINUS] = {"-", "-"};
    t[KEY_KPASTERISK] = {"*", "*"}; t[KEY_KPSLASH] = {"/", "/"}; t[KEY_SPACE] = {" ", " "};
}
const Table& us_table() {
    static const Table table = [] {
        Table t{};
        row(t, KEY_1, "1234567890", "!@#$%^&*()"); t[KEY_MINUS] = {"-", "_"}; t[KEY_EQUAL] = {"=", "+"};
        row(t, KEY_Q, "qwertyuiop", "QWERTYUIOP"); t[KEY_LEFTBRACE] = {"[", "{"}; t[KEY_RIGHTBRACE] = {"]", "}"};
        row(t, KEY_A, "asdfghjkl", "ASDFGHJKL"); t[KEY_SEMICOLON] = {";", ":"}; t[KEY_APOSTROPHE] = {"'", "\""}; t[KEY_GRAVE] = {"`", "~"}; t[KEY_BACKSLASH] = {"\\", "|"};
        row(t, KEY_Z, "zxcvbnm", "ZXCVBNM"); t[KEY_COMMA] = {",", "<"}; t[KEY_DOT] = {".", ">"}; t[KEY_SLASH] = {"/", "?"};
        keypad(t); return t;
    }();
    return table;
}
const Table& fr_table() {   // French AZERTY (pc105): letters moved, digits on shift, accents and AltGr symbols
    static const Table table = [] {
        Table t{};
        t[KEY_1] = {"&", "1", nullptr}; t[KEY_2] = {"\xc3\xa9", "2", "~"}; t[KEY_3] = {"\"", "3", "#"}; t[KEY_4] = {"'", "4", "{"}; t[KEY_5] = {"(", "5", "["};
        t[KEY_6] = {"-", "6", "|"}; t[KEY_7] = {"\xc3\xa8", "7", "`"}; t[KEY_8] = {"_", "8", "\\"}; t[KEY_9] = {"\xc3\xa7", "9", "^"}; t[KEY_0] = {"\xc3\xa0", "0", "@"};
        t[KEY_MINUS] = {")", "\xc2\xb0", "]"}; t[KEY_EQUAL] = {"=", "+", "}"};
        row(t, KEY_Q, "azertyuiop", "AZERTYUIOP"); t[KEY_LEFTBRACE] = {"^", "\xc2\xa8"}; t[KEY_RIGHTBRACE] = {"$", "\xc2\xa3", "\xe2\x82\xac"};
        row(t, KEY_A, "qsdfghjkl", "QSDFGHJKL"); t[KEY_SEMICOLON] = {"m", "M"}; t[KEY_APOSTROPHE] = {"\xc3\xb9", "%"}; t[KEY_GRAVE] = {"\xc2\xb2", nullptr}; t[KEY_BACKSLASH] = {"*", "\xc2\xb5"};
        row(t, KEY_Z, "wxcvbn", "WXCVBN"); t[KEY_M] = {",", "?"}; t[KEY_COMMA] = {";", "."}; t[KEY_DOT] = {":", "/"}; t[KEY_SLASH] = {"!", "\xc2\xa7"};
        t[KEY_102ND] = {"<", ">"}; t[KEY_E].altgr = "\xe2\x82\xac";
        keypad(t); return t;
    }();
    return table;
}
const char* named_key(unsigned code) {
    switch (code) {
        case KEY_ESC: return "Escape"; case KEY_BACKSPACE: return "Backspace"; case KEY_TAB: return "Tab";
        case KEY_ENTER: case KEY_KPENTER: return "Enter";
        case KEY_UP: return "ArrowUp"; case KEY_DOWN: return "ArrowDown"; case KEY_LEFT: return "ArrowLeft"; case KEY_RIGHT: return "ArrowRight";
        case KEY_HOME: return "Home"; case KEY_END: return "End"; case KEY_PAGEUP: return "PageUp"; case KEY_PAGEDOWN: return "PageDown";
        case KEY_DELETE: return "Delete"; case KEY_INSERT: return "Insert"; case KEY_COMPOSE: return "ContextMenu";
        case KEY_F1: return "F1"; case KEY_F2: return "F2"; case KEY_F3: return "F3"; case KEY_F4: return "F4"; case KEY_F5: return "F5";
        case KEY_F6: return "F6"; case KEY_F7: return "F7"; case KEY_F8: return "F8"; case KEY_F9: return "F9"; case KEY_F10: return "F10";
        case KEY_F11: return "F11"; case KEY_F12: return "F12";
        default: return nullptr;
    }
}
bool is_letter(const char* text) { return text && text[0] && !text[1] && ((text[0] >= 'a' && text[0] <= 'z') || (text[0] >= 'A' && text[0] <= 'Z')); }
}

KeyTranslator::KeyTranslator(std::string layout) : layout_(layout == "fr" ? "fr" : "us") {}

bool KeyTranslator::set_layout(const std::string& layout) {
    if (layout != "us" && layout != "fr") return false;
    if (layout == layout_) return true;
    layout_ = layout;
    suppress_held_keys();
    return true;
}

void KeyTranslator::suppress_held_keys() {
    suppressed_ |= down_;
    shift_[0] = shift_[1] = control_[0] = control_[1] = alt_ = altgr_ = caps_ = false;
    need_fresh_press_ = true;
}

bool KeyTranslator::retire_discontinuity() {
    if (!discontinuity_) return false;
    discontinuity_ = false;
    shift_[0] = shift_[1] = control_[0] = control_[1] = alt_ = altgr_ = caps_ = false;
    down_.reset();
    suppressed_.reset();
    need_fresh_press_ = true;
    return true;
}

void KeyTranslator::feed(const input_event& ev, std::vector<HostKey>& out) {
    if (ev.type == EV_SYN && ev.code == SYN_DROPPED) {
        discontinuity_ = true;
        shift_[0] = shift_[1] = control_[0] = control_[1] = alt_ = altgr_ = caps_ = false;
        down_.reset();
        suppressed_.reset();
        discard_report_ = need_fresh_press_ = true;
        return;
    }
    if (discard_report_) {
        if (ev.type == EV_SYN && ev.code == SYN_REPORT) discard_report_ = false;
        return;
    }
    if (ev.type != EV_KEY || ev.code >= 128 || ev.value < 0 || ev.value > 2) return;
    if (suppressed_.test(ev.code)) {
        if (ev.value == 0) { suppressed_.reset(ev.code); down_.reset(ev.code); }
        return;
    }
    if (need_fresh_press_ && ev.value != 1) return;
    // A repeat or release is trustworthy only after this device delivered that key's press.
    if (ev.value != 1 && !down_.test(ev.code)) return;
    need_fresh_press_ = false;
    if (ev.value == 1) down_.set(ev.code);
    else if (ev.value == 0) down_.reset(ev.code);
    const bool down = ev.value != 0, repeat = ev.value == 2;
    switch (ev.code) {
        case KEY_LEFTSHIFT: shift_[0] = down; return; case KEY_RIGHTSHIFT: shift_[1] = down; return;
        case KEY_LEFTCTRL: control_[0] = down; return; case KEY_RIGHTCTRL: control_[1] = down; return;
        case KEY_LEFTALT: alt_ = down; return;
        case KEY_RIGHTALT: if (layout_ == "fr") altgr_ = down; else alt_ = down; return;
        case KEY_CAPSLOCK: if (ev.value == 1) caps_ = !caps_; return;
        default: break;
    }
    HostKey key; key.pressed = down; key.repeat = repeat;
    key.shift = shift_[0] || shift_[1]; key.control = control_[0] || control_[1]; key.alt = alt_;
    if (const char* name = named_key(ev.code)) { key.name = name; out.push_back(std::move(key)); return; }
    const Cap& cap = (layout_ == "fr" ? fr_table() : us_table())[ev.code];
    if (!cap.normal) return;
    const char* chosen = cap.normal;
    if (altgr_ && cap.altgr) chosen = cap.altgr;
    else if (is_letter(cap.normal)) chosen = (key.shift != caps_) && cap.shifted ? cap.shifted : cap.normal;
    else if (key.shift && cap.shifted) chosen = cap.shifted;
    key.name = chosen;
    if (!key.control && !key.alt) key.text = chosen;   // Control/Alt combinations are shortcuts, not text
    out.push_back(std::move(key));
}

bool EvdevKeyboards::set_layout(const std::string& layout) {
    if (layout != "us" && layout != "fr") return false;
    if (layout == layout_) return true;
    layout_ = layout;
    for (auto& device : devices_) device.translator.set_layout(layout);
    return true;
}

bool EvdevKeyboards::scan() {
    const std::size_t before = devices_.size();
    if (DIR* dir = ::opendir(root_.c_str())) {
        while (const dirent* entry = ::readdir(dir)) {
            if (std::strncmp(entry->d_name, "event", 5) != 0) continue;
            const std::string path = root_ + "/" + entry->d_name;
            if (std::any_of(devices_.begin(), devices_.end(), [&](const Device& d) { return d.path == path; })) continue;
            const int fd = ::open(path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
            if (fd < 0) continue;
            unsigned char keys[KEY_MAX / 8 + 1] = {};
            const bool has = ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keys), keys) >= 0;
            auto test = [&](unsigned code) { return (keys[code / 8] >> (code % 8)) & 1; };
            if (has && test(KEY_A) && test(KEY_ENTER) && test(KEY_SPACE))
                devices_.push_back({path, fd, KeyTranslator(layout_), test(KEY_F2) && test(KEY_F3), use_monotonic_events(fd)});
            else ::close(fd);
        }
        ::closedir(dir);
    }
    return devices_.size() != before;
}

bool EvdevKeyboards::poll(std::vector<HostKey>& out) {
    const auto first_key = out.size();
    bool interrupted = false;
    for (auto it = devices_.begin(); it != devices_.end();) {
        input_event events[64];
        bool gone = false;
        for (unsigned batch = 0; batch < 8; ++batch) {
            const auto count = ::read(it->fd, events, sizeof events);
            if (count < 0 && errno == EINTR) continue;
            if (count < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) break;
            if (count <= 0 || count % sizeof(input_event) != 0) {
                gone = true;
                break;
            }
            for (std::size_t i = 0; i < std::size_t(count) / sizeof(input_event); ++i) {
                const auto before = out.size();
                it->translator.feed(events[i], out);
                if (before != out.size()) out.back().observed_at = input_stamp(events[i], it->monotonic);
            }
        }
        const bool lost_sync = it->translator.retire_discontinuity();
        if (gone || lost_sync) interrupted = true;
        if (gone) {
            ::close(it->fd);
            it = devices_.erase(it);
        } else ++it;
    }
    if (interrupted) {
        // Device iteration order cannot establish which press followed the
        // change. In particular a two-keyboard F2 must not become a shortcut.
        out.resize(first_key);
        for (auto& device : devices_) device.translator.suppress_held_keys();
    }
    return interrupted;
}

void EvdevKeyboards::close() { for (auto& d : devices_) ::close(d.fd); devices_.clear(); }
}
