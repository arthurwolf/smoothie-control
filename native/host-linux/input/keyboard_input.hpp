// Linux keyboard input: evdev key events -> named keys and typed text (US or French AZERTY layout), plus the device scan.
// KeyTranslator is pure (unit-tested); EvdevKeyboards opens every keyboard under /dev/input and picks up hot-plugged ones.
#pragma once
#include <cstdint>
#include <linux/input.h>
#include <string>
#include <vector>
namespace smoothie_control::linux_host {
/// One key edge. `name` follows the browser's KeyboardEvent.key for non-printing keys ("ArrowUp", "Enter", "Escape", "Backspace",
/// "Delete", "Home", "End", "PageUp", "PageDown", "Tab", "ContextMenu", "F1".."F12"); printable keys have name == text (" " for space).
struct HostKey {
    std::string name, text;
    bool pressed = true, repeat = false, shift = false, control = false, alt = false;
};
class KeyTranslator {
    std::string layout_;
    bool shift_[2] = {false, false}, control_[2] = {false, false}, alt_ = false, altgr_ = false, caps_ = false;
    bool discard_report_ = false, need_fresh_press_ = false;
public:
    /// layout: "us" (default) or "fr". An unknown name falls back to "us".
    explicit KeyTranslator(std::string layout = "us");
    void feed(const input_event& event, std::vector<HostKey>& out);
    const std::string& layout() const { return layout_; }
};
/// Opens every readable /dev/input/event* device that has letter keys and Enter (a keyboard). Non-blocking.
class EvdevKeyboards {
    struct Device { std::string path; int fd; KeyTranslator translator; };
    std::vector<Device> devices_;
    std::string layout_;
    std::string root_;
public:
    explicit EvdevKeyboards(std::string layout = "us", std::string root = "/dev/input") : layout_(std::move(layout)), root_(std::move(root)) {}
    ~EvdevKeyboards() { close(); }
    EvdevKeyboards(const EvdevKeyboards&) = delete; EvdevKeyboards& operator=(const EvdevKeyboards&) = delete;
    /// Opens keyboards that appeared; returns true when the number of open keyboards changed (hot-plug in either direction).
    bool scan();
    std::size_t count() const { return devices_.size(); }
    bool poll(std::vector<HostKey>& out);
    void close();
};
}
