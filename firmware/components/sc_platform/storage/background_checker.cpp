// BackgroundChecker (plan Task 4.5): see background_checker.hpp.
#include "sc_platform/background_checker.hpp"
#include "sc_platform/pack_freshness.hpp"

namespace smoothie_control::platform {
namespace {
constexpr size_t kMaxListEntries = 4096;
std::string source_relative_path(const std::string& below_src) { return std::string(content_layout::kSourcePrefix) + below_src; }
std::string join(const std::string& directory, const std::string& name) { return directory.empty() ? name : directory + "/" + name; }
std::string_view name_of(std::string_view path) {
    const auto slash = path.rfind('/');
    return slash == std::string::npos ? path : path.substr(slash + 1);
}
}  // namespace

BackgroundChecker::BackgroundChecker(ContentStore& store, CheckedSet& checked, CompileService& compiler, Viewport target,
                                     std::array<uint8_t, 32> registry_sha256, Options options)
    : store_(store), checked_(checked), compiler_(compiler), viewport_(target), target_(target_key(target)),
      registry_sha256_(registry_sha256), format_line_(compiled_format_line(registry_sha256)), options_(options) {
    options_.slice_bytes = std::clamp<size_t>(options_.slice_bytes, 1, Limits{}.max_document_bytes);
}

BackgroundChecker::BackgroundChecker(ContentStore& store, CheckedSet& checked, CompileService& compiler, Viewport target,
                                     std::array<uint8_t, 32> registry_sha256)
    : BackgroundChecker(store, checked, compiler, target, registry_sha256, Options{}) {}

void BackgroundChecker::bump(uint32_t Counters::*field) {
    std::lock_guard<std::mutex> lock(mutex_);
    ++(counters_.*field);
}
BackgroundChecker::Counters BackgroundChecker::counters() const {
    std::lock_guard<std::mutex> lock(mutex_);
    auto out = counters_;
    out.checked = uint32_t(checked_.size());
    return out;
}

void BackgroundChecker::set_interface(ContentRoot root, std::string folder, std::string entry_screen, std::optional<std::string> theme) {
    std::lock_guard<std::mutex> lock(mutex_);
    pending_interface_ = Interface{root, std::move(folder), std::move(entry_screen), std::move(theme)};
    focus_.clear();
    focus_dependencies_.clear();
    focus_links_.clear();
    rebuild_ = true;
}
void BackgroundChecker::set_focus(const ContentPath& displayed, const PackHeader& displayed_header) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (displayed.root != (pending_interface_ ? pending_interface_->root : root_)) return;
    auto below = content_layout::source_relative(displayed.relative);
    if (below && *below == focus_ && displayed_header.links == focus_links_ &&
        std::equal(focus_dependencies_.begin(), focus_dependencies_.end(),
                   displayed_header.dependencies.begin(), displayed_header.dependencies.end(),
                   [](const auto& path, const auto& dep) { return path == dep.path; })) return;
    focus_ = below ? std::move(*below) : std::string();
    focus_dependencies_.clear();
    for (const auto& dependency : displayed_header.dependencies) focus_dependencies_.push_back(dependency.path);
    focus_links_ = displayed_header.links;
    rebuild_ = true;
}
void BackgroundChecker::on_change(const ChangeEvent& event, CheckedSet::Effect effect) {
    // Our own work (packs, restamps, FORMAT, sweeping) must not restart the rotation it belongs to.
    if (event.kind != ChangeKind::volume_reset && (event.origin == ChangeOrigin::compiler || event.origin == ChangeOrigin::sweeper))
        return;
    // Job files, logs and other non-screen writes do not affect this rotation.
    if (effect.kind == CheckedSet::Effect::Kind::none) return;
    std::lock_guard<std::mutex> lock(mutex_);
    if (event.path.root != root_) return;
    rebuild_ = true;
}
void BackgroundChecker::on_input() {
    std::lock_guard<std::mutex> lock(mutex_);
    input_ = true;
}

void BackgroundChecker::request_deep_rotation() {
    std::lock_guard<std::mutex> lock(mutex_);
    deep_requested_ = true;
}

bool BackgroundChecker::is_candidate(const std::string& below_src) {
    const auto name = name_of(below_src);
    if (name.empty() || name[0] == '.' || !content_layout::is_yaml_name(name)) return false;
    // Interface metadata stays YAML on the device (plan A3): never compiled.
    for (const char* metadata : {"package.yaml", "interface.yaml", "config.yaml"})
        if (name == metadata) return false;
    return true;
}
void BackgroundChecker::enqueue(const std::string& below_src) {
    if (below_src.empty() || !is_candidate(below_src) || queue_.size() >= options_.max_queue) return;
    const auto at = std::lower_bound(by_name_.begin(), by_name_.end(), below_src,
        [&](size_t index, const std::string& path) { return queue_[index] < path; });
    if (at != by_name_.end() && queue_[*at] == below_src) return;
    by_name_.insert(at, queue_.size());
    queue_.push_back(below_src);
}

void BackgroundChecker::clear_rotation() {
    work_.reset();
    by_name_.clear();
    queue_.clear();
    next_file_ = 0;
    directories_.clear();
    sweep_directories_.clear();
    sweep_candidates_.clear();
}

void BackgroundChecker::start_rotation(bool deep, uint64_t now_ms) {
    clear_rotation();
    deep_rotation_ = deep;
    rotation_start_ = now_ms;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        enqueue(focus_);
        for (const auto& path : focus_dependencies_) enqueue(path);
        for (const auto& path : focus_links_) enqueue(path);
        enqueue(entry_);
        if (theme_) enqueue(*theme_);
    }
    directories_.push_back(folder_);
    if (!deep) {
        // Popped from the back: the interface's compiled folder, then the top of src/ (temporary and trash entries only).
        sweep_directories_.push_back("data/screens/src");
        sweep_directories_.push_back(std::string(content_layout::kCompiledPrefix) + target_ + "/" + folder_);
    }
    if (deep) last_deep_start_ = now_ms;
    phase_ = Phase::serial;
}
void BackgroundChecker::end_rotation(uint64_t now_ms) {
    // Drop path storage while idle. Keep capacity across the immediate quick
    // to deep handoff, then release the index and queue between rotations.
    clear_rotation();
    if (deep_rotation_) {
        decltype(queue_){}.swap(queue_);
        decltype(by_name_){}.swap(by_name_);
    }
    phase_ = Phase::done;
    if (deep_rotation_) deep_interrupted_ = false;
    std::lock_guard<std::mutex> lock(mutex_);
    counters_.last_rotation_ms = now_ms - rotation_start_;
}

void BackgroundChecker::submit_compile(const std::string& below_src) {
    compiler_.submit(CompileJob{root_, below_src, viewport_, CompileJob::Priority::background},
                     [this](const CompileResult& result) { bump(result.ok ? &Counters::compiles_ok : &Counters::compiles_failed); });
}

void BackgroundChecker::stat_round(Work& work) {
    work.started = true;
    work.ticket = checked_.open_ticket(root_);
    work.generation = store_.generation(root_);
    const ContentPath source{root_, source_relative_path(work.below_src)};
    if (!store_.stat(source, work.source_stamp).ok()) {
        finish_file();  // vanished since it was listed
        return;
    }
    bump(work.deep ? &Counters::deep_checks : &Counters::quick_checks);
    std::optional<PackHeader> header;
    if (store_.read(ContentPath{root_, content_layout::pack_relative(target_, work.below_src)}, pack_freshness::kMaxPackBytes, work.pack).ok()) {
        auto parsed = read_pack_header(work.pack.data(), work.pack.size(), Limits{});
        if (parsed.ok && pack_freshness::matches_request(parsed.value, work.below_src, target_, registry_sha256_) &&
            pack_freshness::format_matches(store_, checked_, root_, work.generation, format_line_))
            header = std::move(parsed.value);
    }
    if (!header) {
        submit_compile(work.below_src);
        finish_file();
        return;
    }
    work.header = std::move(*header);
    for (const auto& dependency : work.header.dependencies)
        if (content_layout::starts_with(dependency.path, "shared/")) enqueue(dependency.path);
    work.dependency_stamps.resize(work.header.dependencies.size());
    bool stamps_equal = !work.header.pc_stamps && pack_freshness::same_stamp(work.source_stamp, work.header.source);
    for (size_t i = 0; i < work.header.dependencies.size(); ++i) {
        if (!store_.stat(ContentPath{root_, source_relative_path(work.header.dependencies[i].path)}, work.dependency_stamps[i]).ok()) {
            submit_compile(work.below_src);
            finish_file();
            return;
        }
        stamps_equal = stamps_equal && pack_freshness::same_stamp(work.dependency_stamps[i], work.header.dependencies[i].stamp);
    }
    if (work.deep) {
        // Full hash of the source whatever the stamps say: the same-size, same-mtime edit (U7).
        work.to_hash.push_back(Hashing{work.below_src, work.header.source.sha256, 0});
        // Deep checks never restamp. Keep only the digest and streaming state.
        Bytes{}.swap(work.pack);
        work.header = PackHeader{};
        std::vector<FileStamp>{}.swap(work.dependency_stamps);
        return;
    }
    if (stamps_equal) {
        const auto keys = pack_freshness::dependency_keys(root_, work.header);
        checked_.mark(root_, work.generation, CheckedSet::key(root_, work.below_src), keys, &work.ticket);
        finish_file();
        return;
    }
    work.to_hash.push_back(Hashing{work.below_src, work.header.source.sha256, 0});
    for (size_t i = 0; i < work.header.dependencies.size(); ++i)
        if (work.header.pc_stamps || !pack_freshness::same_stamp(work.dependency_stamps[i], work.header.dependencies[i].stamp))
            work.to_hash.push_back(Hashing{work.header.dependencies[i].path, work.header.dependencies[i].stamp.sha256, 0});
}

void BackgroundChecker::hash_slice(Work& work) {
    auto& item = work.to_hash[work.hash_index];
    if (!work.sha_open) {
        mbedtls_sha256_init(&work.sha);
        work.sha_open = true;
        if (mbedtls_sha256_starts(&work.sha, 0) != 0) { finish_file(); return; }
    }
    auto& chunk = work.chunk;
    const auto limit = Limits{}.max_document_bytes;
    if (!store_.read_range(ContentPath{root_, source_relative_path(item.below_src)}, item.offset, options_.slice_bytes, chunk).ok() ||
        item.offset > limit || chunk.size() > limit - item.offset) {
        submit_compile(work.below_src);  // vanished or too large: the compile reports it
        finish_file();
        return;
    }
    if (!chunk.empty() && mbedtls_sha256_update(&work.sha, chunk.data(), chunk.size()) != 0) {
        finish_file();
        return;
    }
    item.offset += chunk.size();
    if (chunk.size() == options_.slice_bytes) return;  // more to read in the next slice
    std::array<uint8_t, 32> digest{};
    if (mbedtls_sha256_finish(&work.sha, digest.data()) != 0) { finish_file(); return; }
    work.close_sha();
    if (digest != item.expected) {
        if (work.deep) {
            bump(&Counters::deep_mismatches);
            // Equal stamps hid the edit: forget the key so the next open re-checks, then recompile.
            checked_.invalidate(ChangeEvent{ContentPath{root_, source_relative_path(work.below_src)}, ChangeKind::written,
                                            ChangeOrigin::sweeper, work.generation});
            if (reload_) reload_(ContentPath{root_, source_relative_path(work.below_src)});
        }
        submit_compile(work.below_src);
        finish_file();
        return;
    }
    if (++work.hash_index < work.to_hash.size()) return;
    if (!work.deep) {
        Bytes{}.swap(work.chunk);
        restamp(work);
    }
    finish_file();
}

void BackgroundChecker::restamp(Work& work) {
    work.pack = pack_freshness::restamp_verified(work.pack, work.header, work.source_stamp, work.dependency_stamps);
    if (work.pack.empty()) {
        submit_compile(work.below_src);
        return;
    }
    std::vector<ContentWriteExpectation> expected;
    expected.reserve(work.to_hash.size());
    for (const auto& item : work.to_hash)
        expected.push_back(ContentWriteExpectation{ContentPath{root_, source_relative_path(item.below_src)},
                                                   nullptr, 0, ContentDigest{work.generation, item.offset, item.expected}});
    if (!store_.write_atomic_if(ContentPath{root_, content_layout::pack_relative(target_, work.below_src)}, work.pack,
                                ChangeOrigin::compiler, expected)
             .ok())
        return;  // changed meanwhile: the change event restarts the rotation
    bump(&Counters::restamps);
    const auto keys = pack_freshness::dependency_keys(root_, work.header);
    checked_.mark(root_, work.generation, CheckedSet::key(root_, work.below_src), keys, &work.ticket);
}

BackgroundChecker::Slice BackgroundChecker::files_step() {
    if (!work_) {
        if (next_file_ < queue_.size()) {
            const auto& next = queue_[next_file_++];
            // The quick pass skips files verified since the last reset: no I/O at all.
            if (!deep_rotation_ && checked_.contains(root_, store_.generation(root_), CheckedSet::key(root_, next))) return Slice::none;
            work_.emplace(next, deep_rotation_);
        } else if (!directories_.empty()) {
            const auto directory = directories_.back();
            directories_.pop_back();
            std::vector<DirectoryEntry> entries;
            if (!store_.list(ContentPath{root_, source_relative_path(directory)}, kMaxListEntries, entries).ok()) return Slice::io;
            std::vector<std::string> subdirectories;
            for (const auto& entry : entries) {
                const auto path = join(directory, entry.name);
                if (!entry.is_directory && content_layout::temporary_name(entry.name)) {
                    if (!deep_rotation_) sweep_candidates_.push_back(source_relative_path(path));
                } else if (entry.is_directory) {
                    if (entry.name[0] != '.') subdirectories.push_back(path);
                } else {
                    enqueue(path);
                }
            }
            for (auto it = subdirectories.rbegin(); it != subdirectories.rend(); ++it) directories_.push_back(*it);
            return Slice::io;
        } else {
            return Slice::phase_end;
        }
    }
    if (!work_->started) stat_round(*work_);
    else hash_slice(*work_);
    return Slice::io;
}

BackgroundChecker::Slice BackgroundChecker::sweep_step() {
    if (!sweep_candidates_.empty()) {
        const auto path = sweep_candidates_.back();
        sweep_candidates_.pop_back();
        const auto name = name_of(path);
        const ContentPath target{root_, path};
        if (const auto original = content_layout::replaced_folder(name)) {
            // Between the two publication renames the old interface may be
            // the only remaining copy. Preserve it until its replacement exists.
            FileStamp stamp;
            if (store_.stat({root_, source_relative_path(std::string(*original))}, stamp).ok() &&
                store_.remove_tree(target, ChangeOrigin::sweeper, Operation(OperationId{}, UINT64_MAX)).ok())
                bump(&Counters::orphans_removed);
        } else if (content_layout::temporary_name(name)) {
            // A streaming write in progress owns its temporary file; a later rotation removes leftovers.
            if (store_.open_sessions() == 0 && store_.remove(target, ChangeOrigin::sweeper).ok()) bump(&Counters::orphans_removed);
        } else if (const auto stem = content_layout::source_stem_for_pack(path)) {
            FileStamp stamp;
            if (store_.stat(ContentPath{root_, source_relative_path(*stem + ".yaml")}, stamp).code == "content_not_found" &&
                store_.stat(ContentPath{root_, source_relative_path(*stem + ".yml")}, stamp).code == "content_not_found" &&
                store_.remove(target, ChangeOrigin::sweeper).ok())
                bump(&Counters::orphans_removed);
        }
        return Slice::io;
    }
    if (sweep_directories_.empty()) return Slice::phase_end;
    const auto directory = sweep_directories_.back();
    sweep_directories_.pop_back();
    const bool compiled = content_layout::starts_with(directory, content_layout::kCompiledPrefix);
    std::vector<DirectoryEntry> entries;
    if (!store_.list(ContentPath{root_, directory}, kMaxListEntries, entries).ok()) return Slice::io;
    for (const auto& entry : entries) {
        const auto path = directory + "/" + entry.name;
        if ((!entry.is_directory && content_layout::temporary_name(entry.name)) ||
            (!compiled && entry.is_directory && content_layout::replaced_folder(entry.name)))
            sweep_candidates_.push_back(path);
        else if (compiled && entry.is_directory) sweep_directories_.push_back(path);
        else if (compiled && content_layout::ends_with(entry.name, content_layout::kPackExtension)) sweep_candidates_.push_back(path);
    }
    return Slice::io;
}

BackgroundChecker::Step BackgroundChecker::poll(uint64_t now_ms) {
    bool rebuild = false, deep_request = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (pending_interface_) {
            auto next = std::move(*pending_interface_);
            pending_interface_.reset();
            if (next.root != root_) known_serial_.reset();
            if (next.root != root_ || next.folder != folder_) last_deep_start_.reset();
            root_ = next.root;
            folder_ = std::move(next.folder);
            entry_ = std::move(next.entry);
            theme_ = std::move(next.theme);
            phase_ = Phase::done;
            clear_rotation();
        }
        if (input_) {
            input_ = false;
            any_input_ = true;
            last_input_ = now_ms;
            // The partial read is discarded; the file starts again from its stat.
            if (work_) {
                auto path = std::move(work_->below_src);
                const bool deep = work_->deep;
                work_.emplace(std::move(path), deep);
            }
        }
        if (any_input_ && now_ms - last_input_ < options_.quiet_period_ms) return Step::waiting_quiet;
        if (root_ == ContentRoot::builtin || folder_.empty()) return Step::idle;
        rebuild = rebuild_;
        rebuild_ = false;
        deep_request = deep_requested_;
        deep_requested_ = false;
    }
    const auto keep_requests = [&] {
        std::lock_guard<std::mutex> lock(mutex_);
        rebuild_ = rebuild_ || rebuild;
        deep_requested_ = deep_requested_ || deep_request;
    };
    if (compiler_.foreground_active()) {
        keep_requests();
        return Step::waiting_quiet;
    }
    if (last_slice_ && now_ms - *last_slice_ < options_.min_slice_interval_ms) {
        keep_requests();
        return Step::waiting_quiet;
    }
    if (deep_request) {
        // A fresh deep rotation also rebuilds the file list.
        deep_interrupted_ = false;
        start_rotation(true, now_ms);
    } else if (rebuild) {
        if (deep_rotation_ && phase_ != Phase::done) deep_interrupted_ = true;
        start_rotation(false, now_ms);
    }
    for (;;) {
        Slice slice = Slice::phase_end;
        switch (phase_) {
        case Phase::done: {
            const bool deep_due = deep_interrupted_ || !last_deep_start_ || now_ms - *last_deep_start_ >= options_.deep_period_ms;
            if (!deep_due) return Step::idle;
            start_rotation(true, now_ms);
            continue;
        }
        case Phase::start:
        case Phase::serial: {
            uint32_t serial = 0;
            if (root_ == ContentRoot::sd && store_.volume_serial(root_, serial).ok()) {
                const bool changed = known_serial_ && *known_serial_ != serial;
                known_serial_ = serial;
                if (changed) {
                    // Another card: everything known about the old one is void. The reset event rebuilds the rotation.
                    phase_ = Phase::done;
                    if (deep_rotation_) deep_interrupted_ = true;  // the new card still gets its deep rotation
                    store_.notify_volume_reset(root_);
                    last_slice_ = now_ms;
                    return Step::worked;
                }
            }
            phase_ = Phase::files;
            slice = Slice::io;
            break;
        }
        case Phase::files:
            slice = files_step();
            if (slice == Slice::phase_end) {
                phase_ = Phase::sweep;
                continue;
            }
            break;
        case Phase::sweep:
            slice = sweep_step();
            if (slice == Slice::phase_end) {
                end_rotation(now_ms);
                continue;
            }
            break;
        }
        if (slice == Slice::io) {
            last_slice_ = now_ms;
            return Step::worked;
        }
    }
}
}  // namespace smoothie_control::platform
