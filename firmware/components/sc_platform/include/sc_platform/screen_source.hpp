#pragma once
// ScreenSource: the device's screen and theme reads through compiled packs, and live reload of the displayed screen
// (plan docs/plan/2026-11-20-compiled-screens-plain-folders.md Task 4.6). Pure C++ over ContentStore and PackLoader, so
// it is unit-tested on the host.
//
// load() runs on the storage worker. A screen read becomes ScreenReady (decoded pack, the "compiling" placeholder or the
// compile-error screen with its screen.* state filled in); the interface's package theme becomes ThemeReady. Everything
// else takes the YAML route (`legacy`: read the bytes, reply ContentLoaded): other themes and theme parents (only the
// package theme is compiled as a theme), sources that are not found (the YAML read reports the same error), and screens
// with saved per-argument overrides (data/screens/overrides/, read by ContentEditService).
//
// A compile that finishes after the placeholder was shown keeps its result for one open and asks for a reload of the
// placeholder; the reload's read then takes that result instead of compiling again (an error screen would otherwise
// recompile forever). A read with screen arguments gets no placeholder (the placeholder has no parameters), nor does the
// read of a live reload (the old screen stays until the new one is ready): they wait for the compile.
//
// Live reload: the last few screens delivered from packs are remembered with their source and dependency keys. A change
// event touching one of them (ContentFiles listener, any thread; the compiler's, sweeper's and screen editor's own
// writes excepted: the editor reloads its screen itself), or the background checker's same-stamp hash mismatch
// (touch()), arms a reload of that screen `debounce_ms` after the last such change. due() (scheduler thread) returns the
// reload when that screen is the one displayed.
#include "sc_platform/pack_loader.hpp"
#include <deque>
#include <set>

namespace smoothie_control::platform {
class ScreenSource {
public:
    using CoreEventData = decltype(CoreEvent::data);
    /** Queues one core event for the scheduler; called from the storage worker or the compile worker. */
    using Emit = std::function<void(CoreEventData)>;
    /** Reads the YAML and replies ContentLoaded/ContentFailed (the pre-pack route); called on the storage worker. */
    using Legacy = std::function<void()>;
    /** A pack screen was delivered (its header names the source, dependencies and links); for the background checker. */
    using Delivered = std::function<void(const ContentPath& source, const PackHeader& header)>;
    struct Options {
        uint64_t debounce_ms = 300;
        size_t remembered_screens = 8;
        size_t kept_results = 2;
    };
    struct Read {
        RequestKey key;
        smoothie_control::ContentPath core_path;  // as the runtime named it
        std::string interface_id;
        ContentPath source;                       // root-relative, below data/screens/src/
        bool theme = false;
        bool no_placeholder = false;  // the read names screen arguments (the placeholder has no parameters)
    };
    struct Reload {
        U32 session_id = 0, screen_instance_id = 0;
    };
    struct Counters {
        uint32_t pack_screens = 0, pack_themes = 0, placeholders = 0, compile_errors = 0, kept_results_used = 0, legacy = 0,
                 reloads = 0;
    };

    ScreenSource(ContentStore& store, PackLoader& loader, Options options);
    ScreenSource(ContentStore& store, PackLoader& loader);
    ScreenSource(const ScreenSource&) = delete;
    ScreenSource& operator=(const ScreenSource&) = delete;

    /** The interface whose package theme may be read as a theme pack (nullopt: none). */
    void set_interface(std::string interface_id, std::optional<ContentPath> package_theme);
    void set_delivered_listener(Delivered listener) { delivered_ = std::move(listener); }
    void load(const Read& read, Emit emit, Legacy legacy);
    /** ContentFiles listener. */
    void on_change(const ChangeEvent& event, uint64_t now_ms) { on_change(event, now_ms, CheckedSet::classify(event)); }
    void on_change(const ChangeEvent& event, uint64_t now_ms, CheckedSet::Effect effect);
    /** The background checker found `source` changed although its stamps did not. */
    void touch(const ContentPath& source, uint64_t now_ms);
    /** The reload to dispatch now (CoreReloadScreen), if one is due for the displayed screen. */
    std::optional<Reload> due(const RuntimeSnapshot& displayed, uint64_t now_ms);
    /** Whether due() has anything to look at now: lets the scheduler skip building a runtime snapshot each turn. */
    bool any_due(uint64_t now_ms) const;
    Counters counters() const;

private:
    struct Remembered {
        std::string interface_id;
        smoothie_control::ContentPath core_path;
        ContentRoot root = ContentRoot::sd;
        uint64_t source_key = 0;
        std::vector<uint64_t> dependency_keys;
    };
    struct PendingReload {
        std::string interface_id;
        smoothie_control::ContentPath core_path;
        std::optional<std::string> screen_id;  // a reload only replaces this definition id (the placeholder)
        uint64_t due_at = 0;                   // when armed
    };
    struct Kept {
        ContentPath source;
        LoadedContent content;
    };
    ContentStore& store_;
    PackLoader& loader_;
    Options options_;
    Delivered delivered_;
    mutable std::mutex mutex_;
    std::string interface_id_;
    std::optional<ContentPath> package_theme_;
    std::deque<Remembered> remembered_;
    std::deque<Kept> kept_;
    std::vector<PendingReload> armed_;  // reloads waiting for their debounce
    std::set<std::pair<std::string, std::string>> reloading_;  // (interface, core path) returned by due(), not read yet
    // Per root: whether data/screens/overrides exists (nullopt: not looked at since the last change there).
    std::array<std::optional<bool>, 3> overrides_present_;
    std::array<uint64_t, 3> override_revisions_{};
    Counters counters_;

    bool has_override(const ContentPath& source);
    // `placeholder_id`: this is the compile's result, after the placeholder screen with that id was emitted.
    void deliver(const Read& read, LoadedContent content, std::optional<std::string> placeholder_id, const Emit& emit,
                 const Legacy& legacy);
    void remember(Remembered entry);
    void arm_locked(PendingReload entry);
    void arm_affected_locked(ContentRoot root, CheckedSet::Effect effect, uint64_t now_ms);
    void count(uint32_t Counters::*field);
};
}  // namespace smoothie_control::platform
