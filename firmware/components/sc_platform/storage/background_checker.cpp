// BackgroundChecker (plan Task 4.5): see background_checker.hpp.
#include "sc_platform/background_checker.hpp"

namespace smoothie_control::platform {
namespace {
constexpr size_t kMaxPackBytes = 1u << 20;
constexpr size_t kMaxListEntries = 4096;
bool same_stamp(const FileStamp& file, const PackStamp& pack) { return file.size == pack.size && file.mtime == pack.mtime; }
std::string source_relative_path(const std::string& below_src) { return std::string(content_layout::kSourcePrefix) + below_src; }
std::string join(const std::string& directory, const std::string& name) { return directory.empty() ? name : directory + "/" + name; }
bool is_temporary(const std::string& name) { return name.find(".sc-tmp-") != std::string::npos; }
bool is_trash(const std::string& name) { return content_layout::starts_with(name, ".trash-"); }
std::string name_of(const std::string& path) {
    const auto slash = path.rfind('/');
    return slash == std::string::npos ? path : path.substr(slash + 1);
}
}  // namespace

BackgroundChecker::BackgroundChecker(ContentStore& store, CheckedSet& checked, CompileService& compiler, Viewport target,
                                     std::array<uint8_t, 32> registry_sha256, Options options)
    : store_(store), checked_(checked), compiler_(compiler), viewport_(target), target_(target_key(target)),
      registry_sha256_(registry_sha256), format_line_(compiled_format_line(registry_sha256)), options_(options) {}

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
    if (root != root_) known_serial_.reset();
    root_ = root;
    folder_ = std::move(folder);
    entry_ = std::move(entry_screen);
    theme_ = std::move(theme);
    rebuild_ = true;
}
void BackgroundChecker::set_focus(const ContentPath& displayed, const PackHeader& displayed_header) {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto below = content_layout::source_relative(displayed.relative);
    focus_ = below ? *below : std::string();
    focus_dependencies_.clear();
    for (const auto& dependency : displayed_header.dependencies) focus_dependencies_.push_back(dependency.path);
    focus_links_ = displayed_header.links;
    rebuild_ = true;
}
void BackgroundChecker::on_change(const ChangeEvent& event) {
    // Our own work (packs, restamps, FORMAT, sweeping) must not restart the rotation it belongs to.
    if (event.kind != ChangeKind::volume_reset && (event.origin == ChangeOrigin::compiler || event.origin == ChangeOrigin::sweeper))
        return;
    std::lock_guard<std::mutex> lock(mutex_);
    if (event.path.root != root_) return;
    if (event.kind == ChangeKind::volume_reset) format_ok_generation_.reset();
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
    if (std::find(queue_.begin(), queue_.end(), below_src) != queue_.end()) return;
    queue_.push_back(below_src);
}

void BackgroundChecker::start_rotation(bool deep, uint64_t now_ms) {
    work_.reset();
    deep_rotation_ = deep;
    rotation_start_ = now_ms;
    queue_.clear();
    next_file_ = 0;
    directories_.clear();
    sweep_directories_.clear();
    sweep_candidates_.clear();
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
    phase_ = Phase::done;
    if (deep_rotation_) deep_interrupted_ = false;
    std::lock_guard<std::mutex> lock(mutex_);
    counters_.last_rotation_ms = now_ms - rotation_start_;
}

bool BackgroundChecker::format_matches(uint64_t generation) {
    if (format_ok_generation_ == generation) return true;
    Bytes bytes;
    if (!store_.read(ContentPath{root_, std::string(content_layout::kCompiledPrefix) + "FORMAT"}, 256, bytes).ok()) return false;
    std::string line(bytes.begin(), bytes.end());
    while (!line.empty() && (line.back() == '\n' || line.back() == '\r' || line.back() == ' ')) line.pop_back();
    if (line != format_line_) return false;
    format_ok_generation_ = generation;
    return true;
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
    if (store_.read(ContentPath{root_, content_layout::pack_relative(target_, work.below_src)}, kMaxPackBytes, work.pack).ok()) {
        auto parsed = read_pack_header(work.pack.data(), work.pack.size(), Limits{});
        if (parsed.ok && parsed.value.target == target_ && parsed.value.registry_sha256 == registry_sha256_ &&
            format_matches(work.generation))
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
    bool stamps_equal = !work.header.pc_stamps && same_stamp(work.source_stamp, work.header.source);
    for (size_t i = 0; i < work.header.dependencies.size(); ++i) {
        if (!store_.stat(ContentPath{root_, source_relative_path(work.header.dependencies[i].path)}, work.dependency_stamps[i]).ok()) {
            submit_compile(work.below_src);
            finish_file();
            return;
        }
        stamps_equal = stamps_equal && same_stamp(work.dependency_stamps[i], work.header.dependencies[i].stamp);
    }
    if (work.deep) {
        // Full hash of the source whatever the stamps say: the same-size, same-mtime edit (U7).
        work.to_hash.push_back(Hashing{work.below_src, work.header.source.sha256, 0, {}});
        return;
    }
    if (stamps_equal) {
        std::vector<uint64_t> keys;
        for (const auto& dependency : work.header.dependencies) keys.push_back(CheckedSet::key(root_, dependency.path));
        checked_.mark(root_, work.generation, CheckedSet::key(root_, work.below_src), keys, &work.ticket);
        finish_file();
        return;
    }
    work.to_hash.push_back(Hashing{work.below_src, work.header.source.sha256, 0, {}});
    for (size_t i = 0; i < work.header.dependencies.size(); ++i)
        if (work.header.pc_stamps || !same_stamp(work.dependency_stamps[i], work.header.dependencies[i].stamp))
            work.to_hash.push_back(Hashing{work.header.dependencies[i].path, work.header.dependencies[i].stamp.sha256, 0, {}});
}

void BackgroundChecker::hash_slice(Work& work) {
    auto& item = work.to_hash[work.hash_index];
    if (!work.sha_open) {
        mbedtls_sha256_init(&work.sha);
        work.sha_open = true;
        mbedtls_sha256_starts(&work.sha, 0);
    }
    Bytes chunk;
    if (!store_.read_range(ContentPath{root_, source_relative_path(item.below_src)}, item.offset, options_.slice_bytes, chunk).ok() ||
        item.bytes.size() + chunk.size() > Limits{}.max_document_bytes) {
        submit_compile(work.below_src);  // vanished or too large: the compile reports it
        finish_file();
        return;
    }
    mbedtls_sha256_update(&work.sha, chunk.data(), chunk.size());
    item.bytes.insert(item.bytes.end(), chunk.begin(), chunk.end());
    item.offset += chunk.size();
    if (chunk.size() == options_.slice_bytes) return;  // more to read in the next slice
    std::array<uint8_t, 32> digest{};
    mbedtls_sha256_finish(&work.sha, digest.data());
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
    if (!work.deep) restamp(work);
    finish_file();
}

void BackgroundChecker::restamp(Work& work) {
    std::vector<PackDependency> dependencies;
    for (size_t i = 0; i < work.header.dependencies.size(); ++i)
        dependencies.push_back(PackDependency{work.header.dependencies[i].path,
                                              PackStamp{work.dependency_stamps[i].size, work.dependency_stamps[i].mtime,
                                                        work.header.dependencies[i].stamp.sha256}});
    const Bytes restamped =
        restamp_pack(work.pack, PackStamp{work.source_stamp.size, work.source_stamp.mtime, work.header.source.sha256}, dependencies);
    if (restamped.empty()) {
        submit_compile(work.below_src);
        return;
    }
    std::vector<ContentWriteExpectation> expected;
    for (const auto& item : work.to_hash)
        expected.push_back(ContentWriteExpectation{ContentPath{root_, source_relative_path(item.below_src)}, &item.bytes});
    if (!store_.write_atomic_if(ContentPath{root_, content_layout::pack_relative(target_, work.below_src)}, restamped,
                                ChangeOrigin::compiler, expected)
             .ok())
        return;  // changed meanwhile: the change event restarts the rotation
    bump(&Counters::restamps);
    std::vector<uint64_t> keys;
    for (const auto& dependency : work.header.dependencies) keys.push_back(CheckedSet::key(root_, dependency.path));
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
                if (is_temporary(entry.name) || is_trash(entry.name)) {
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
        if (is_trash(name)) {
            if (store_.remove_tree(target, ChangeOrigin::sweeper, Operation(OperationId{}, UINT64_MAX)).ok()) bump(&Counters::orphans_removed);
        } else if (is_temporary(name)) {
            // A streaming write in progress owns its temporary file; a later rotation removes leftovers.
            if (store_.open_sessions() == 0 && store_.remove(target, ChangeOrigin::sweeper).ok()) bump(&Counters::orphans_removed);
        } else if (const auto stem = content_layout::source_stem_for_pack(path)) {
            FileStamp stamp;
            if (!store_.stat(ContentPath{root_, source_relative_path(*stem + ".yaml")}, stamp).ok() &&
                !store_.stat(ContentPath{root_, source_relative_path(*stem + ".yml")}, stamp).ok() &&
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
        if (is_temporary(entry.name) || is_trash(entry.name)) sweep_candidates_.push_back(path);
        else if (compiled && entry.is_directory) sweep_directories_.push_back(path);
        else if (compiled && content_layout::ends_with(entry.name, content_layout::kPackExtension)) sweep_candidates_.push_back(path);
    }
    return Slice::io;
}

BackgroundChecker::Step BackgroundChecker::poll(uint64_t now_ms) {
    bool rebuild = false, deep_request = false;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (input_) {
            input_ = false;
            any_input_ = true;
            last_input_ = now_ms;
            // The partial read is discarded; the file starts again from its stat.
            if (work_) {
                const auto path = work_->below_src;
                const bool deep = work_->deep;
                work_.reset();
                work_.emplace(path, deep);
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
