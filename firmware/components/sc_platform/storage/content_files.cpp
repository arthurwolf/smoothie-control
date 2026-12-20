#include "sc_platform/content_files.hpp"
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cerrno>
#include <algorithm>
#include <cstring>

namespace smoothie_control::platform {
namespace {
Status invalid_path(std::string_view why) { return Status::failure("content_path_invalid", std::string(why)); }
Status io_error(const char* what, const std::string& path) {
    const int error = errno;
    return Status::failure(error == EROFS ? "storage_read_only" : "content_io_error",
                           std::string(what) + " failed for " + path + ": " + std::strerror(error));
}
Status compare_file(const std::string& root, const ContentWriteExpectation& expected) {
    const auto physical = root + "/" + expected.path.relative;
    const auto conflict = [&] {
        return Status::failure("edit_conflict", "Stored content changed: " + expected.path.relative);
    };
    struct stat info{};
    if (::stat(physical.c_str(), &info) != 0) {
        if (errno != ENOENT) return io_error("stat", physical);
        return expected.bytes ? conflict() : Status{};
    }
    if (!expected.bytes || !S_ISREG(info.st_mode) || uint64_t(info.st_size) != expected.bytes->size()) return conflict();
    std::FILE* file = std::fopen(physical.c_str(), "rb");
    if (!file) return io_error("open", physical);
    uint8_t buffer[512];
    Status status;
    for (size_t offset = 0; offset < expected.bytes->size();) {
        const auto count = std::min(sizeof(buffer), expected.bytes->size() - offset);
        if (std::fread(buffer, 1, count, file) != count) {
            status = std::ferror(file) ? io_error("read", physical) : conflict();
            break;
        }
        if (std::memcmp(buffer, expected.bytes->data() + offset, count) != 0) {
            status = conflict();
            break;
        }
        offset += count;
    }
    if (status.ok() && std::fgetc(file) != EOF) status = conflict();
    if (status.ok() && std::ferror(file)) status = io_error("read", physical);
    std::fclose(file);
    return status;
}
bool exists(const std::string& physical, struct stat* out = nullptr) {
    struct stat st{};
    const bool found = ::stat(physical.c_str(), &st) == 0;
    if (found && out) *out = st;
    return found;
}
// Opens a regular file for reading and reports its size: one path lookup (open + fstat, no separate stat) and, through
// read_fully, reads as large as the request instead of stdio's small buffer refills. On an SD card behind an SPI
// chip-select expander every card command costs I2C writes, so fewer, larger commands matter (round board, 2026-11-25).
constexpr int kNotFound = -2;
int open_regular(const std::string& physical, uint64_t& size) {
    const int fd = ::open(physical.c_str(), O_RDONLY);
    struct stat st{};
    if (fd < 0) {
        const int open_error = errno;
        // A missing file, a directory or any path that does not stat is "not found", as before.
        if (::stat(physical.c_str(), &st) != 0 || S_ISDIR(st.st_mode)) return kNotFound;
        errno = open_error;  // reported by io_error("open")
        return -1;
    }
    if (::fstat(fd, &st) != 0 || S_ISDIR(st.st_mode)) {
        ::close(fd);
        return kNotFound;
    }
    size = uint64_t(st.st_size);
    return fd;
}
bool read_fully(int fd, uint8_t* data, size_t size) {
    for (size_t done = 0; done < size;) {
        const auto n = ::read(fd, data + done, size - done);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return false;
        done += size_t(n);
    }
    return true;
}
// Every returned byte is overwritten. Reuse an existing chunk without
// zeroing it first, and avoid geometric growth on a larger request.
bool read_chunk(int fd, size_t size, std::vector<uint8_t>& out) {
    if (size > out.capacity()) out.assign(size, 0);
    else out.resize(size);
    return read_fully(fd, out.data(), size);
}
std::string parent_of(const std::string& physical) {
    const auto slash = physical.rfind('/');
    return slash == std::string::npos ? std::string(".") : physical.substr(0, slash);
}
std::string name_of(const std::string& physical) {
    const auto slash = physical.rfind('/');
    return slash == std::string::npos ? physical : physical.substr(slash + 1);
}
// Directory fsync makes the rename durable on POSIX hosts; the ESP-IDF FAT VFS commits the
// directory entry in rename itself and may not support opening directories (ignored).
void sync_directory(const std::string& directory) {
    const int fd = ::open(directory.c_str(), O_RDONLY);
    if (fd < 0) return;
    (void)::fsync(fd);
    ::close(fd);
}
// FAT rename cannot replace an existing file on every VFS version: retry after removing it.
bool replace_file(const std::string& from, const std::string& to) {
    if (::rename(from.c_str(), to.c_str()) == 0) return true;
    struct stat st{};
    if (!exists(to, &st) || S_ISDIR(st.st_mode)) return false;
    return ::unlink(to.c_str()) == 0 && ::rename(from.c_str(), to.c_str()) == 0;
}
Status remove_recursive(const std::string& physical, const Operation& operation) {
    struct stat st{};
    if (::stat(physical.c_str(), &st) != 0) return errno == ENOENT ? Status{} : io_error("stat", physical);
    if (!S_ISDIR(st.st_mode)) return ::unlink(physical.c_str()) == 0 ? Status{} : io_error("unlink", physical);
    std::vector<std::string> children;
    if (DIR* directory = ::opendir(physical.c_str())) {
        while (const dirent* entry = ::readdir(directory)) {
            const std::string name = entry->d_name;
            if (name != "." && name != "..") children.push_back(name);
        }
        ::closedir(directory);
    } else {
        return io_error("opendir", physical);
    }
    for (const auto& child : children) {
        if (operation.cancelled() || operation.expired())
            return Status::failure("operation_cancelled", "Tree removal stopped at " + physical);
        auto status = remove_recursive(physical + "/" + child, operation);
        if (!status.ok()) return status;
    }
    return ::rmdir(physical.c_str()) == 0 ? Status{} : io_error("rmdir", physical);
}
} // namespace

const char* content_root_name(ContentRoot root) {
    switch (root) {
    case ContentRoot::sd: return "sd";
    case ContentRoot::flash: return "flash";
    case ContentRoot::builtin: return "builtin";
    }
    return "unknown";
}
const char* change_origin_name(ChangeOrigin origin) {
    static constexpr const char* names[] = {"editor", "llm", "mtp", "shell", "web", "import", "compiler", "fonts", "config", "sweeper", "unknown"};
    const auto index = size_t(origin);
    return index < sizeof(names) / sizeof(names[0]) ? names[index] : "unknown";
}
const char* change_kind_name(ChangeKind kind) {
    static constexpr const char* names[] = {"written", "removed", "renamed_from", "renamed_to", "directory_created", "directory_removed", "volume_reset"};
    const auto index = size_t(kind);
    return index < sizeof(names) / sizeof(names[0]) ? names[index] : "unknown";
}

Status check_content_relative(std::string_view relative) {
    if (relative.empty() || relative.size() > 512) return invalid_path("empty or longer than 512 bytes");
    if (relative.front() == '/') return invalid_path("absolute path");
    size_t start = 0;
    while (start <= relative.size()) {
        const auto end = std::min(relative.find('/', start), relative.size());
        const auto component = relative.substr(start, end - start);
        if (component.empty() || component == "." || component == "..") return invalid_path("empty, '.' or '..' component");
        for (const char c : component)
            if (c == '\\' || c == '\0' || static_cast<unsigned char>(c) < 0x20) return invalid_path("control character or backslash");
        if (end == relative.size()) break;
        start = end + 1;
    }
    return {};
}

ContentWriteSession& ContentWriteSession::operator=(ContentWriteSession&& other) noexcept {
    if (this == &other) return *this;
    abort();
    owner_ = other.owner_;
    target_ = std::move(other.target_);
    physical_target_ = std::move(other.physical_target_);
    physical_temp_ = std::move(other.physical_temp_);
    file_ = other.file_;
    expected_ = other.expected_;
    written_ = other.written_;
    origin_ = other.origin_;
    failed_ = other.failed_;
    generation_ = other.generation_;
    other.owner_ = nullptr;
    other.file_ = nullptr;
    return *this;
}
Status ContentWriteSession::append(const uint8_t* bytes, size_t count) {
    if (!file_) return Status::failure("content_session_closed", "Write session is not open");
    if (expected_ != kUnknownSize && (count > expected_ || written_ > expected_ - count)) {
        failed_ = true;
        return Status::failure("content_size_mismatch", "Write exceeds the declared size");
    }
    if (!count) return {};
    // Each chunk runs under the root's access guard so USB handoff or unmount cannot take the
    // volume between chunks while this file is open on it.
    auto status = owner_->with_root(target_.root, true, [&](const std::string&) -> Status {
        // A remount or card swap since begin_write leaves file_ pointing into the old volume.
        if (owner_->generation(target_.root) != generation_)
            return Status::failure("content_volume_changed", "Volume was remounted during the write");
        return std::fwrite(bytes, 1, count, file_) == count ? Status{} : io_error("write", physical_temp_);
    });
    if (!status.ok()) {
        failed_ = true;
        return status;
    }
    written_ += count;
    return {};
}
Status ContentWriteSession::commit() {
    if (!file_ || !owner_) return Status::failure("content_session_closed", "Write session is not open");
    auto status = owner_->commit_session(*this);
    if (!status.ok()) abort();
    return status;
}
void ContentWriteSession::abort() {
    if (file_) {
        std::fclose(file_);
        file_ = nullptr;
    }
    if (!physical_temp_.empty()) {
        // Unlink only while the root is still ours; an unmounted or host-owned volume keeps the
        // hidden temporary file, which the catalogue and listings ignore.
        const auto temp = physical_temp_;
        if (owner_)
            (void)owner_->with_root(target_.root, true, [&](const std::string&) -> Status {
                if (owner_->generation(target_.root) == generation_) ::unlink(temp.c_str());
                return {};
            });
        physical_temp_.clear();
    }
    if (owner_) {
        --owner_->open_sessions_;
        owner_ = nullptr;
    }
}

ContentFiles::ContentFiles(RootAccess access, SerialReader serial) : access_(std::move(access)), serial_(std::move(serial)) {}
ContentFiles::~ContentFiles() {
    if (on_destroy_) on_destroy_();
}
ContentFiles::ContentFiles(std::string sd_root, std::string flash_root) {
    access_ = [sd_root = std::move(sd_root), flash_root = std::move(flash_root)](
                  ContentRoot root, bool, const std::function<Status(const std::string&)>& work) -> Status {
        const std::string& physical = root == ContentRoot::sd ? sd_root : flash_root;
        if (root == ContentRoot::builtin || physical.empty())
            return Status::failure("content_root_unavailable", std::string("No ") + content_root_name(root) + " root");
        return work(physical);
    };
    serial_ = [this](ContentRoot, uint32_t& out) -> Status { out = test_serial_; return {}; };
}

Status ContentFiles::with_root(ContentRoot root, bool write, const std::function<Status(const std::string&)>& work) const {
    if (root == ContentRoot::builtin)
        return write ? Status::failure("content_read_only", "The builtin root is immutable")
                     : Status::failure("content_root_unavailable", "Builtin content is served by the pack loader");
    return access_(root, write, work);
}

void ContentFiles::emit(std::vector<ChangeEvent>&& events) {
    if (events.empty()) return;
    std::vector<Listener> listeners;
    {
        std::lock_guard<std::mutex> lock(listener_mutex_);
        listeners.reserve(listeners_.size());
        for (const auto& entry : listeners_) listeners.push_back(entry.second);
    }
    for (const auto& event : events)
        for (const auto& listener : listeners) listener(event);
}

ContentFiles::ListenerId ContentFiles::subscribe(Listener listener) {
    std::lock_guard<std::mutex> lock(listener_mutex_);
    const auto id = next_listener_++;
    listeners_.emplace_back(id, std::move(listener));
    return id;
}
void ContentFiles::unsubscribe(ListenerId id) {
    std::lock_guard<std::mutex> lock(listener_mutex_);
    listeners_.erase(std::remove_if(listeners_.begin(), listeners_.end(), [id](const auto& entry) { return entry.first == id; }),
                     listeners_.end());
}

uint64_t ContentFiles::generation(ContentRoot root) const { return generations_[size_t(root) % 3].load(); }
void ContentFiles::notify_volume_reset(ContentRoot root) {
    const auto generation = ++generations_[size_t(root) % 3];
    emit({ChangeEvent{ContentPath{root, {}}, ChangeKind::volume_reset, ChangeOrigin::unknown, generation}});
}
Status ContentFiles::volume_serial(ContentRoot root, uint32_t& out) const {
    if (root == ContentRoot::builtin) return Status::failure("content_root_unavailable", "Builtin root has no volume");
    return serial_(root, out);
}

Status ContentFiles::read(const ContentPath& path, size_t limit, std::vector<uint8_t>& out) const {
    if (auto status = check_content_relative(path.relative); !status.ok()) return status;
    return with_root(path.root, false, [&](const std::string& root) -> Status {
        const auto physical = root + "/" + path.relative;
        uint64_t size = 0;
        const int fd = open_regular(physical, size);
        if (fd < 0) return fd == kNotFound ? Status::failure("content_not_found", path.relative) : io_error("open", physical);
        if (size > limit) {
            ::close(fd);
            return Status::failure("content_too_large", path.relative + " exceeds the read limit");
        }
        const bool complete = read_chunk(fd, size_t(size), out);
        ::close(fd);
        if (!complete) {
            out.clear();
            return Status::failure("content_io_error", "Short read of " + path.relative);
        }
        return {};
    });
}

Status ContentFiles::read_range(const ContentPath& path, uint64_t offset, size_t count, std::vector<uint8_t>& out) const {
    if (auto status = check_content_relative(path.relative); !status.ok()) return status;
    return with_root(path.root, false, [&](const std::string& root) -> Status {
        const auto physical = root + "/" + path.relative;
        uint64_t size = 0;
        const int fd = open_regular(physical, size);
        if (fd < 0) return fd == kNotFound ? Status::failure("content_not_found", path.relative) : io_error("open", physical);
        const size_t available = offset >= size ? 0 : size_t(std::min<uint64_t>(count, size - offset));
        const bool positioned = !available || !offset || ::lseek(fd, off_t(offset), SEEK_SET) == off_t(offset);
        const bool ok = positioned && read_chunk(fd, available, out);
        ::close(fd);
        if (!ok) {
            out.clear();
            return Status::failure("content_io_error", "Short range read of " + path.relative);
        }
        return {};
    });
}

Status ContentFiles::stat(const ContentPath& path, FileStamp& out) const {
    if (auto status = check_content_relative(path.relative); !status.ok()) return status;
    return with_root(path.root, false, [&](const std::string& root) -> Status {
        struct stat st{};
        if (!exists(root + "/" + path.relative, &st)) return Status::failure("content_not_found", path.relative);
        out = FileStamp{uint64_t(st.st_size), int64_t(st.st_mtime)};
        return {};
    });
}

Status ContentFiles::is_directory(const ContentPath& path, bool& out) const {
    if (auto status = check_content_relative(path.relative); !status.ok()) return status;
    return with_root(path.root, false, [&](const std::string& root) -> Status {
        struct stat st{};
        if (!exists(root + "/" + path.relative, &st)) return Status::failure("content_not_found", path.relative);
        out = S_ISDIR(st.st_mode);
        return {};
    });
}

Status ContentFiles::list(const ContentPath& directory, size_t max_entries, std::vector<DirectoryEntry>& out) const {
    // An empty relative path lists the root itself.
    if (!directory.relative.empty())
        if (auto status = check_content_relative(directory.relative); !status.ok()) return status;
    return with_root(directory.root, false, [&](const std::string& root) -> Status {
        const auto physical = directory.relative.empty() ? root : root + "/" + directory.relative;
        DIR* handle = ::opendir(physical.c_str());
        if (!handle) return errno == ENOENT || errno == ENOTDIR ? Status::failure("content_not_found", directory.relative)
                                                               : io_error("opendir", physical);
        out.clear();
        Status result;
        while (const dirent* entry = ::readdir(handle)) {
            const std::string name = entry->d_name;
            if (name == "." || name == "..") continue;
            if (out.size() >= max_entries) {
                result = Status::failure("content_too_large", "Directory has more than the listing limit");
                break;
            }
            struct stat st{};
            if (!exists(physical + "/" + name, &st)) continue;
            out.push_back(DirectoryEntry{name, S_ISDIR(st.st_mode), FileStamp{uint64_t(st.st_size), int64_t(st.st_mtime)}});
        }
        ::closedir(handle);
        std::sort(out.begin(), out.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
        return result;
    });
}

Status ContentFiles::remove_packs_of(const ContentPath& source, const std::string& physical_root, ChangeOrigin origin,
                                     std::vector<ChangeEvent>& events) {
    const auto below = content_layout::source_relative(source.relative);
    if (!below) return {};
    const auto compiled = physical_root + "/" + std::string(content_layout::kCompiledDirectory);
    DIR* handle = ::opendir(compiled.c_str());
    if (!handle) return {};  // no compiled/ directory: nothing to invalidate
    std::vector<std::string> targets;
    while (const dirent* entry = ::readdir(handle)) {
        const std::string name = entry->d_name;
        if (!name.empty() && name[0] != '.') targets.push_back(name);
    }
    ::closedir(handle);
    const Operation unbounded(OperationId{}, UINT64_MAX);
    for (const auto& target : targets) {
        if (!exists(compiled + "/" + target)) continue;
        const auto pack = content_layout::pack_relative(target, *below);
        const auto physical = physical_root + "/" + pack;
        struct stat st{};
        if (!exists(physical, &st)) continue;
        auto status = S_ISDIR(st.st_mode) ? remove_recursive(physical, unbounded)
                                          : (::unlink(physical.c_str()) == 0 ? Status{} : io_error("unlink", physical));
        if (!status.ok()) return status;
        sync_directory(parent_of(physical));
        events.push_back(ChangeEvent{ContentPath{source.root, pack}, S_ISDIR(st.st_mode) ? ChangeKind::directory_removed : ChangeKind::removed,
                                     origin, generation(source.root)});
    }
    return {};
}

Status ContentFiles::begin_write(const ContentPath& path, uint64_t expected_bytes, ChangeOrigin origin, ContentWriteSession& out) {
    if (auto status = check_content_relative(path.relative); !status.ok()) return status;
    out.abort();
    return with_root(path.root, true, [&](const std::string& root) -> Status {
        const auto physical = root + "/" + path.relative;
        struct stat st{};
        if (!exists(parent_of(physical), &st) || !S_ISDIR(st.st_mode))
            return Status::failure("content_not_found", "Target directory missing for " + path.relative);
        if (exists(physical, &st) && S_ISDIR(st.st_mode)) return Status::failure("content_is_directory", path.relative);
        const auto temp = parent_of(physical) + "/." + name_of(physical) + ".sc-tmp-" + std::to_string(++temp_counter_);
        std::FILE* file = std::fopen(temp.c_str(), "wb");
        if (!file) return io_error("create temporary file", temp);
        out.owner_ = this;
        out.target_ = path;
        out.physical_target_ = physical;
        out.physical_temp_ = temp;
        out.file_ = file;
        out.expected_ = expected_bytes;
        out.written_ = 0;
        out.origin_ = origin;
        out.failed_ = false;
        out.generation_ = generation(path.root);
        ++open_sessions_;
        return {};
    });
}

Status ContentFiles::commit_session(ContentWriteSession& session, const std::vector<ContentWriteExpectation>& expected) {
    if (session.failed_) return Status::failure("content_io_error", "Write session already failed");
    if (session.expected_ != ContentWriteSession::kUnknownSize && session.written_ != session.expected_)
        return Status::failure("content_size_mismatch", "Wrote " + std::to_string(session.written_) + " of " +
                                                            std::to_string(session.expected_) + " declared bytes");
    bool flushed = false, closed = false;
    auto guarded = with_root(session.target_.root, true, [&](const std::string&) -> Status {
        if (generation(session.target_.root) != session.generation_)
            return Status::failure("content_volume_changed", "Volume was remounted during the write");
        flushed = std::fflush(session.file_) == 0 && ::fsync(fileno(session.file_)) == 0;
        closed = std::fclose(session.file_) == 0;
        session.file_ = nullptr;
        return {};
    });
    if (!guarded.ok()) return guarded;
    if (!flushed || !closed) return io_error("flush", session.physical_temp_);
    std::vector<ChangeEvent> events;
    Status status;
    {
        std::lock_guard<std::mutex> lock(mutation_mutex_);
        status = with_root(session.target_.root, true, [&](const std::string& root) -> Status {
            if (generation(session.target_.root) != session.generation_)
                return Status::failure("content_volume_changed", "Volume was remounted during the write");
            for (const auto& snapshot : expected) {
                if (auto compared = compare_file(root, snapshot); !compared.ok()) return compared;
            }
            if (auto removed = remove_packs_of(session.target_, root, session.origin_, events); !removed.ok()) return removed;
            if (test_fault_ == TestFault::fail_after_pack_removal)
                return Status::failure("content_test_fault", "Injected failure after pack removal");
            if (!replace_file(session.physical_temp_, session.physical_target_)) return io_error("rename", session.physical_target_);
            session.physical_temp_.clear();
            sync_directory(parent_of(session.physical_target_));
            events.push_back(ChangeEvent{session.target_, ChangeKind::written, session.origin_, generation(session.target_.root)});
            return {};
        });
    }
    if (session.owner_) {
        --open_sessions_;
        session.owner_ = nullptr;
    }
    if (!session.physical_temp_.empty()) {
        // Failed publish: drop the temporary file only while the same volume is still ours.
        const auto temp = session.physical_temp_;
        const auto generation_at_start = session.generation_;
        (void)with_root(session.target_.root, true, [&](const std::string&) -> Status {
            if (generation(session.target_.root) == generation_at_start) ::unlink(temp.c_str());
            return {};
        });
        session.physical_temp_.clear();
    }
    emit(std::move(events));
    return status;
}

Status ContentFiles::write_atomic(const ContentPath& path, const std::vector<uint8_t>& bytes, ChangeOrigin origin) {
    return write_atomic(path, bytes.data(), bytes.size(), origin);
}
Status ContentFiles::write_atomic(const ContentPath& path, const uint8_t* bytes, size_t size, ChangeOrigin origin) {
    ContentWriteSession session;
    if (auto status = begin_write(path, size, origin, session); !status.ok()) return status;
    if (auto status = session.append(bytes, size); !status.ok()) return status;
    return session.commit();
}

Status ContentFiles::write_atomic_if(const ContentPath& path, const std::vector<uint8_t>& bytes, ChangeOrigin origin,
                                     const std::vector<ContentWriteExpectation>& expected) {
    for (const auto& snapshot : expected) {
        if (snapshot.path.root != path.root) return invalid_path("Expected file is on a different volume");
        if (auto valid = check_content_relative(snapshot.path.relative); !valid.ok()) return valid;
    }
    ContentWriteSession session;
    if (auto status = begin_write(path, bytes.size(), origin, session); !status.ok()) return status;
    if (auto status = session.append(bytes.data(), bytes.size()); !status.ok()) return status;
    return commit_session(session, expected);
}

Status ContentFiles::remove(const ContentPath& path, ChangeOrigin origin) {
    return remove_if(path, origin, {});
}

Status ContentFiles::remove_if(const ContentPath& path, ChangeOrigin origin,
                               const std::vector<ContentWriteExpectation>& expected) {
    if (auto status = check_content_relative(path.relative); !status.ok()) return status;
    for (const auto& snapshot : expected) {
        if (snapshot.path.root != path.root) return invalid_path("Expected file is on a different volume");
        if (auto valid = check_content_relative(snapshot.path.relative); !valid.ok()) return valid;
    }
    std::vector<ChangeEvent> events;
    Status status;
    {
        std::lock_guard<std::mutex> lock(mutation_mutex_);
        status = with_root(path.root, true, [&](const std::string& root) -> Status {
            for (const auto& snapshot : expected) {
                if (auto compared = compare_file(root, snapshot); !compared.ok()) return compared;
            }
            const auto physical = root + "/" + path.relative;
            struct stat st{};
            if (!exists(physical, &st)) return Status::failure("content_not_found", path.relative);
            if (auto removed = remove_packs_of(path, root, origin, events); !removed.ok()) return removed;
            const bool directory = S_ISDIR(st.st_mode);
            if ((directory ? ::rmdir(physical.c_str()) : ::unlink(physical.c_str())) != 0)
                return io_error(directory ? "rmdir" : "unlink", physical);
            sync_directory(parent_of(physical));
            events.push_back(ChangeEvent{path, directory ? ChangeKind::directory_removed : ChangeKind::removed, origin, generation(path.root)});
            return {};
        });
    }
    emit(std::move(events));
    return status;
}

Status ContentFiles::remove_tree(const ContentPath& path, ChangeOrigin origin, const Operation& operation) {
    if (auto status = check_content_relative(path.relative); !status.ok()) return status;
    std::vector<ChangeEvent> events;
    Status status;
    {
        std::lock_guard<std::mutex> lock(mutation_mutex_);
        status = with_root(path.root, true, [&](const std::string& root) -> Status {
            const auto physical = root + "/" + path.relative;
            struct stat st{};
            if (!exists(physical, &st)) return Status::failure("content_not_found", path.relative);
            if (auto removed = remove_packs_of(path, root, origin, events); !removed.ok()) return removed;
            auto result = remove_recursive(physical, operation);
            sync_directory(parent_of(physical));
            events.push_back(ChangeEvent{path, S_ISDIR(st.st_mode) ? ChangeKind::directory_removed : ChangeKind::removed, origin,
                                         generation(path.root)});
            return result;
        });
    }
    emit(std::move(events));
    return status;
}

Status ContentFiles::rename(const ContentPath& from, const ContentPath& to, ChangeOrigin origin) {
    if (auto status = check_content_relative(from.relative); !status.ok()) return status;
    if (auto status = check_content_relative(to.relative); !status.ok()) return status;
    if (from.root != to.root) return Status::failure("content_cross_root", "Rename across content roots");
    std::vector<ChangeEvent> events;
    Status status;
    {
        std::lock_guard<std::mutex> lock(mutation_mutex_);
        status = with_root(from.root, true, [&](const std::string& root) -> Status {
            const auto source = root + "/" + from.relative, target = root + "/" + to.relative;
            struct stat st{};
            if (!exists(source, &st)) return Status::failure("content_not_found", from.relative);
            const bool directory = S_ISDIR(st.st_mode);
            struct stat existing{};
            if (exists(target, &existing) && (directory || S_ISDIR(existing.st_mode)))
                return Status::failure("content_exists", to.relative);
            if (auto removed = remove_packs_of(from, root, origin, events); !removed.ok()) return removed;
            if (auto removed = remove_packs_of(to, root, origin, events); !removed.ok()) return removed;
            if (!(directory ? ::rename(source.c_str(), target.c_str()) == 0 : replace_file(source, target)))
                return io_error("rename", source);
            sync_directory(parent_of(source));
            sync_directory(parent_of(target));
            const auto generation_now = generation(from.root);
            events.push_back(ChangeEvent{from, ChangeKind::renamed_from, origin, generation_now});
            events.push_back(ChangeEvent{to, ChangeKind::renamed_to, origin, generation_now});
            return {};
        });
    }
    emit(std::move(events));
    return status;
}

Status ContentFiles::make_directories(const ContentPath& path, ChangeOrigin origin) {
    if (auto status = check_content_relative(path.relative); !status.ok()) return status;
    std::vector<ChangeEvent> events;
    Status status;
    {
        std::lock_guard<std::mutex> lock(mutation_mutex_);
        status = with_root(path.root, true, [&](const std::string& root) -> Status {
            size_t position = 0;
            while (position <= path.relative.size()) {
                const auto end = std::min(path.relative.find('/', position), path.relative.size());
                const auto prefix = path.relative.substr(0, end);
                const auto physical = root + "/" + prefix;
                struct stat st{};
                if (exists(physical, &st)) {
                    if (!S_ISDIR(st.st_mode)) return Status::failure("content_exists", prefix + " is a file");
                } else {
                    if (::mkdir(physical.c_str(), 0775) != 0 && errno != EEXIST) return io_error("mkdir", physical);
                    events.push_back(ChangeEvent{ContentPath{path.root, prefix}, ChangeKind::directory_created, origin, generation(path.root)});
                }
                if (end == path.relative.size()) break;
                position = end + 1;
            }
            return {};
        });
    }
    emit(std::move(events));
    return status;
}
} // namespace smoothie_control::platform
