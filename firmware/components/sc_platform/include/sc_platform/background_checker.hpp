#pragma once
// BackgroundChecker: idle-time verification of the active interface's packs (plan
// docs/plan/2026-11-20-compiled-screens-plain-folders.md §3.7, Task 4.5). A pure state machine: the caller calls
// poll(now_ms) on the storage worker (internal-RAM stack: it reads SD and flash) whenever the display is not animating;
// each poll does at most one slice of I/O:
//   - one stat round (a source, its pack header and its dependency stamps), or
//   - one list() of a directory, or
//   - one read_range() of at most `slice_bytes` (16 KiB) into a resumable SHA-256, or
//   - one removal (orphan pack, .sc-tmp-* file or .trash-* folder; origin sweeper), or
//   - one volume_serial() read at the start of a rotation (a change emits volume_reset through the store).
// Nothing runs during the quiet period after input, while a foreground compile is queued or running, or less than
// `min_slice_interval_ms` after the previous slice. Input aborts the current file: its partial hash is discarded and the
// file starts again from its stat.
//
// Queue of one rotation, rebuilt when the displayed screen or the interface changes, or a ChangeEvent arrives (the
// compiler's and sweeper's own writes excepted): the displayed source, its dependencies, its links, the interface entry
// screen and theme, every other source of the interface folder (depth first, names sorted), the shared/ files those
// depend on, then the orphan sweep of compiled/<target>/<folder>/ and the temporary-file cleanup.
// Quick pass (each file once per volume generation, skipped for checked files): stale or missing pack -> background
// compile; equal stamps -> mark; differing stamps or PC stamps -> hash -> equal: restamp + mark, different: compile.
// Deep pass (one rotation per `deep_period_ms`, checked files included): full SHA-256 of each source; a mismatch with
// the pack despite equal stamps (same size and mtime) invalidates the key, compiles in the background and reports the
// path to the reload listener (live reload of the displayed screen, wired in Task 4.6).
#include "sc_platform/compile_service.hpp"
#include <mbedtls/sha256.h>

namespace smoothie_control::platform {
class BackgroundChecker {
public:
    struct Options {
        uint64_t quiet_period_ms = 1000;
        uint64_t min_slice_interval_ms = 50;
        uint64_t deep_period_ms = 600000;  // CONFIG_SC_BACKGROUND_DEEP_PERIOD_S on the device
        size_t slice_bytes = 16384;        // CONFIG_SC_BACKGROUND_SLICE_BYTES on the device
        size_t max_queue = 1024;           // files of one rotation; more are left for the next rotation
    };
    struct Counters {
        uint32_t checked = 0, quick_checks = 0, deep_checks = 0, restamps = 0, compiles_ok = 0, compiles_failed = 0,
                 deep_mismatches = 0, orphans_removed = 0;
        uint64_t last_rotation_ms = 0;  // duration of the last completed rotation
    };
    enum class Step : uint8_t { idle, worked, waiting_quiet };
    using ReloadListener = std::function<void(const ContentPath& source)>;

    BackgroundChecker(ContentStore& store, CheckedSet& checked, CompileService& compiler, Viewport target,
                      std::array<uint8_t, 32> registry_sha256, Options options);
    // Default options (a default argument of a nested type with member initializers is not usable inside the class).
    BackgroundChecker(ContentStore& store, CheckedSet& checked, CompileService& compiler, Viewport target,
                      std::array<uint8_t, 32> registry_sha256);
    BackgroundChecker(const BackgroundChecker&) = delete;
    BackgroundChecker& operator=(const BackgroundChecker&) = delete;

    /** The active interface: its folder below src/ ("cnc"), entry screen and theme (paths below src/). The builtin
     *  root leaves the checker idle. */
    void set_interface(ContentRoot root, std::string folder, std::string entry_screen, std::optional<std::string> theme);
    void set_focus(const ContentPath& displayed, const PackHeader& displayed_header);
    void on_change(const ChangeEvent& event) { on_change(event, CheckedSet::classify(event)); }
    void on_change(const ChangeEvent& event, CheckedSet::Effect effect);
    void on_input();
    /** Starts a deep rotation (every source fully hashed, checked or not) at the next poll, e.g. after the user
     *  cleared the checked set ("Recheck all screens"): copies with preserved timestamps defeat the quick pass. */
    void request_deep_rotation();
    Step poll(uint64_t now_ms);
    Counters counters() const;
    void set_reload_listener(ReloadListener listener) { reload_ = std::move(listener); }

private:
    struct Hashing {
        std::string below_src;  // file being hashed
        std::array<uint8_t, 32> expected{};
        uint64_t offset = 0;
    };
    struct Work {
        explicit Work(std::string path, bool deep_pass) : below_src(std::move(path)), deep(deep_pass) {}
        Work(const Work&) = delete;
        Work& operator=(const Work&) = delete;
        ~Work() { close_sha(); }
        void close_sha() {
            if (sha_open) mbedtls_sha256_free(&sha);
            sha_open = false;
        }
        std::string below_src;
        bool deep = false;
        bool started = false;  // stat round done
        CheckTicket ticket;
        uint64_t generation = 0;
        Bytes pack;
        Bytes chunk;  // reused across read slices of this file
        PackHeader header;
        FileStamp source_stamp;
        std::vector<FileStamp> dependency_stamps;
        std::vector<Hashing> to_hash;  // source first, then dependencies
        size_t hash_index = 0;
        mbedtls_sha256_context sha{};
        bool sha_open = false;
    };
    enum class Phase : uint8_t { start, serial, files, sweep, done };

    ContentStore& store_;
    CheckedSet& checked_;
    CompileService& compiler_;
    Viewport viewport_;
    std::string target_;
    std::array<uint8_t, 32> registry_sha256_;
    std::string format_line_;
    Options options_;
    ReloadListener reload_;

    // A scheduler notification may arrive while the storage worker is in an
    // I/O slice. Only poll() changes the active root or the current rotation.
    struct Interface {
        ContentRoot root;
        std::string folder, entry;
        std::optional<std::string> theme;
    };
    std::optional<Interface> pending_interface_;
    ContentRoot root_ = ContentRoot::builtin;
    std::string folder_, entry_;
    std::optional<std::string> theme_;
    std::string focus_;
    std::vector<std::string> focus_dependencies_, focus_links_;

    // Rotation state (storage worker only, except the flags).
    Phase phase_ = Phase::done;
    bool deep_rotation_ = false;
    std::vector<std::string> queue_;  // files below src/ in order
    std::vector<size_t> by_name_;    // sorted indices into queue_, no second path copies
    size_t next_file_ = 0;
    std::vector<std::string> directories_;  // below src/, depth-first stack (back = next)
    std::vector<std::string> sweep_directories_;  // root-relative directories to sweep (back = next)
    std::vector<std::string> sweep_candidates_;   // root-relative entries to check or remove
    std::optional<Work> work_;
    std::optional<uint32_t> known_serial_;
    std::optional<uint64_t> last_deep_start_;
    uint64_t rotation_start_ = 0;
    bool deep_interrupted_ = false;

    mutable std::mutex mutex_;  // flags and counters (on_change/on_input/callbacks run on other threads)
    bool rebuild_ = false;
    bool deep_requested_ = false;
    bool input_ = false;
    uint64_t last_input_ = 0;
    bool any_input_ = false;
    std::optional<uint64_t> last_slice_;
    Counters counters_;


    enum class Slice : uint8_t { io, none, phase_end };
    void clear_rotation();
    void start_rotation(bool deep, uint64_t now_ms);
    void end_rotation(uint64_t now_ms);
    void enqueue(const std::string& below_src);
    static bool is_candidate(const std::string& below_src);
    Slice files_step();
    Slice sweep_step();
    void stat_round(Work& work);
    void hash_slice(Work& work);
    void restamp(Work& work);
    void submit_compile(const std::string& below_src);
    void finish_file() { work_.reset(); }
    void bump(uint32_t Counters::*field);
};
}  // namespace smoothie_control::platform
