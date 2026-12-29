#include "sc_platform/content_files.hpp"
#include <dirent.h>
#include <mbedtls/sha256.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cerrno>
#include <algorithm>
#include <cstring>
#include <limits>

namespace smoothie_control::platform {
namespace {
Status invalid_path(std::string_view why) { return Status::failure("content_path_invalid", std::string(why)); }
Status io_error(const char* what, const std::string& path) {
    const int error = errno;
    return Status::failure(error == EROFS ? "storage_read_only" : "content_io_error",
                           std::string(what) + " failed for " + path + ": " + std::strerror(error));
}
bool exists(const std::string& physical, struct stat* out = nullptr) {
    struct stat st{};
    const bool found = ::stat(physical.c_str(), &st) == 0;
    if (found && out) *out = st;
    return found;
}

#if defined(__linux__) && defined(SC_PI_CONTENT_READS) && SC_PI_CONTENT_READS
// The Pi's writable interface tree can be changed outside the application.
// Pin each parent while opening the next component, including the configured
// root itself. A no-follow flag on the leaf alone would still follow a
// substituted interface folder, shared screen directory or mount path.
int pi_content_open(const std::string& physical, int flags) {
    if (physical.empty() || physical.find('\0') != std::string::npos) {
        errno = EINVAL;
        return -1;
    }
    constexpr int safe = O_NOFOLLOW | O_CLOEXEC;
    constexpr int parent_flags = O_DIRECTORY | O_PATH | safe;
    int parent = ::open(physical.front() == '/' ? "/" : ".", parent_flags);
    if (parent < 0) return -1;
    ScopeExit release([&] {
        const int error = errno;
        ::close(parent);
        errno = error;
    });
    size_t cursor = 0;
    while ((cursor = physical.find_first_not_of('/', cursor)) != std::string::npos) {
        const auto end = physical.find('/', cursor);
        if (end == std::string::npos) {
            const char* leaf = physical.c_str() + cursor;
            if (!(flags & (O_PATH | O_DIRECTORY))) {
                // Avoid even opening devices and pipes. Recheck the opened
                // descriptor in open_regular in case the leaf was exchanged.
                struct stat info{};
                if (::fstatat(parent, leaf, &info, AT_SYMLINK_NOFOLLOW)) return -1;
                if (!S_ISREG(info.st_mode)) { errno = ENOENT; return -1; }
            }
            return ::openat(parent, leaf, flags | safe);
        }
        const auto component = physical.substr(cursor, end - cursor);
        const int child = ::openat(parent, component.c_str(), parent_flags);
        if (child < 0) return -1;
        ::close(parent);
        parent = child;
        cursor = end + 1;
    }
    return ::openat(parent, ".", flags | safe);
}

bool content_info(const std::string& physical, struct stat* out) {
    const int fd = pi_content_open(physical, O_PATH);
    if (fd < 0) return false;
    const int result = ::fstat(fd, out);
    const int error = errno;
    ::close(fd);
    if (result != 0) { errno = error; return false; }
    // O_PATH | O_NOFOLLOW can return the link itself. Only report objects
    // which the package loader can open as ordinary files or directories.
    if ((!S_ISREG(out->st_mode) && !S_ISDIR(out->st_mode)) || out->st_size < 0) {
        errno = ENOENT;
        return false;
    }
    return true;
}

DIR* content_directory(const std::string& physical) {
    const int fd = pi_content_open(physical, O_DIRECTORY | O_RDONLY | O_NONBLOCK);
    if (fd < 0) return nullptr;
    if (DIR* directory = ::fdopendir(fd)) return directory;
    const int error = errno;
    ::close(fd);
    errno = error;
    return nullptr;
}
#else
bool content_info(const std::string& physical, struct stat* out) { return exists(physical, out); }
DIR* content_directory(const std::string& physical) { return ::opendir(physical.c_str()); }
#endif

// Opens a regular file for reading and reports its size: one path lookup (open + fstat, no separate stat) and, through
// read_fully, reads as large as the request instead of stdio's small buffer refills. On an SD card behind an SPI
// chip-select expander every card command costs I2C writes, so fewer, larger commands matter (round board, 2026-11-25).
constexpr int kNotFound = -2;
int open_regular(const std::string& physical, uint64_t& size) {
#if defined(__linux__) && defined(SC_PI_CONTENT_READS) && SC_PI_CONTENT_READS
    const int fd = pi_content_open(physical, O_RDONLY | O_NONBLOCK | O_NOCTTY);
    if (fd < 0)
        return errno == ENOENT || errno == ENOTDIR || errno == EISDIR || errno == ELOOP ? kNotFound : -1;
    struct stat st{};
#else
    const int fd = ::open(physical.c_str(), O_RDONLY);
    struct stat st{};
    if (fd < 0) {
        const int error = errno;
        if (error == ENOENT || error == ENOTDIR || error == EISDIR) return kNotFound;
        // FAT can reject a directory at open. Preserve genuine card errors
        // instead of treating a failed stat as proof the file is absent.
        if (::stat(physical.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) return kNotFound;
        errno = error;
        return -1;
    }
#endif
    if (::fstat(fd, &st) != 0) {
        const int error = errno;
        ::close(fd);
        errno = error;
        return -1;
    }
    if (!S_ISREG(st.st_mode) || st.st_size < 0) {
        ::close(fd);
        return kNotFound;
    }
    size = uint64_t(st.st_size);
    return fd;
}
bool seek_to(int fd, uint64_t offset) {
    if (!offset) return true;
    if (offset > uint64_t(std::numeric_limits<off_t>::max())) {
        errno = EOVERFLOW;
        return false;
    }
    const auto position = off_t(offset);
    return ::lseek(fd, position, SEEK_SET) == position;
}

// The FAT descriptor exposes the length but not the path timestamp.
// Compare both while the caller owns the same volume guard.
bool matches_stamp(const std::string& path, [[maybe_unused]] int fd, uint64_t size, const FileStamp& expected) {
    struct stat current{};
    if (size != expected.size || !content_info(path, &current)) return false;
#if defined(__linux__) && defined(SC_PI_CONTENT_READS) && SC_PI_CONTENT_READS
    struct stat opened{};
    if (::fstat(fd, &opened) || opened.st_dev != current.st_dev || opened.st_ino != current.st_ino) return false;
#endif
    return FileStamp{uint64_t(current.st_size), int64_t(current.st_mtime)} == expected;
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
Status compare_file(const std::string& root, uint64_t generation, const ContentWriteExpectation& expected) {
    if (expected.digest && expected.digest->generation != generation)
        return Status::failure("content_volume_changed", "Source volume changed before conditional write");
    const auto physical = root + "/" + expected.path.relative;
    const auto conflict = [&] {
        return Status::failure("edit_conflict", "Stored content changed: " + expected.path.relative);
    };
    if (expected.digest && (expected.bytes || expected.offset)) return conflict();
    if (!expected.bytes && !expected.digest) {
        struct stat info{};
        if (::stat(physical.c_str(), &info) == 0 || expected.offset) return conflict();
        return errno == ENOENT ? Status{} : io_error("stat", physical);
    }
    uint64_t size = 0;
    const int fd = open_regular(physical, size);
    if (fd < 0) return fd == kNotFound ? conflict() : io_error("open", physical);
    ScopeExit close_file([fd] { ::close(fd); });
    uint8_t buffer[512];
    if (expected.digest) {
        if (size != expected.digest->size) return conflict();
        mbedtls_sha256_context context{};
        mbedtls_sha256_init(&context);
        ScopeExit free_hash([&] { mbedtls_sha256_free(&context); });
        if (mbedtls_sha256_starts(&context, 0) != 0) return conflict();
        for (uint64_t left = size; left;) {
            const size_t count = size_t(std::min<uint64_t>(sizeof(buffer), left));
            if (!read_fully(fd, buffer, count) || mbedtls_sha256_update(&context, buffer, count) != 0)
                return conflict();
            left -= count;
        }
        std::array<uint8_t, 32> actual{};
        if (mbedtls_sha256_finish(&context, actual.data()) != 0 || actual != expected.digest->sha256)
            return conflict();
    } else {
        const auto& bytes = *expected.bytes;
        if (expected.offset > bytes.size() || size != bytes.size() - expected.offset) return conflict();
        for (size_t offset = expected.offset; offset < bytes.size();) {
            const auto count = std::min(sizeof(buffer), bytes.size() - offset);
            const auto n = ::read(fd, buffer, count);
            if (n < 0 && errno == EINTR) continue;
            if (n < 0) return io_error("read", physical);
            if (!n || std::memcmp(buffer, bytes.data() + offset, size_t(n)) != 0) return conflict();
            offset += size_t(n);
        }
    }
    ssize_t extra;
    do { extra = ::read(fd, buffer, 1); } while (extra < 0 && errno == EINTR);
    if (extra < 0) return io_error("read", physical);
    return extra == 0 ? Status{} : conflict();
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
// Caller holds the mutation lock. FAT can return EEXIST when POSIX would
// replace the target. Preserve the old bytes until the new name is in place.
// A leftover recovery file is never swept or overwritten on a later attempt.
Status replace_file(const std::string& from, const std::string& to) {
    if (::rename(from.c_str(), to.c_str()) == 0) return {};
    if (errno != EEXIST) return io_error("rename", to);
    struct stat st{};
    if (!exists(to, &st) || !S_ISREG(st.st_mode)) return Status::failure("content_exists", to);
    const auto recovery = parent_of(to) + "/." + name_of(to) + ".sc-prev";
    if (exists(recovery, &st) || errno != ENOENT)
        return Status::failure("content_recovery_pending", recovery);
    if (::rename(to.c_str(), recovery.c_str()) != 0) return io_error("preserve", to);
    if (::rename(from.c_str(), to.c_str()) != 0) {
        const auto failure = io_error("replace", to);
        if (::rename(recovery.c_str(), to.c_str()) != 0)
            return Status::failure("content_restore_failed", "Previous file retained at " + recovery);
        return failure;
    }
    // Publication succeeded even if the previous copy cannot be retired.
    (void)::unlink(recovery.c_str());
    return {};
}
Status remove_recursive(const std::string& physical, const Operation& operation) {
    struct stat st{};
    if (::stat(physical.c_str(), &st) != 0) return errno == ENOENT ? Status{} : io_error("stat", physical);
    if (!S_ISDIR(st.st_mode)) return ::unlink(physical.c_str()) == 0 ? Status{} : io_error("unlink", physical);
    std::vector<std::string> children;
    if (DIR* directory = ::opendir(physical.c_str())) {
        for (;;) {
            errno = 0;
            const auto* entry = ::readdir(directory);
            if (!entry) break;
            const std::string name = entry->d_name;
            if (name != "." && name != "..") children.push_back(name);
        }
        const auto result = errno ? io_error("readdir", physical) : Status{};
        ::closedir(directory);
        if (!result.ok()) return result;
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
    if (!count) return {};
    auto status = owner_->with_root(target_.root, true, [&](const std::string&) {
        return append_guarded(bytes, count);
    });
    if (!status.ok()) failed_ = true;
    return status;
}

Status ContentWriteSession::append_guarded(const uint8_t* bytes, size_t count) {
    // The caller already holds write access to this volume.
    if (failed_ || !bytes)
        return Status::failure("content_io_error", "Invalid write or earlier append failed");
    if (expected_ != kUnknownSize && (count > expected_ || written_ > expected_ - count))
        return Status::failure("content_size_mismatch", "Write exceeds the declared size");
    if (owner_->generation(target_.root) != generation_)
        return Status::failure("content_volume_changed", "Volume was remounted during the write");
    if (std::fwrite(bytes, 1, count, file_) != count) return io_error("write", physical_temp_);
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
        ScopeExit close_file([fd] { ::close(fd); });
        if (size > limit) {
            return Status::failure("content_too_large", path.relative + " exceeds the read limit");
        }
        if (!read_chunk(fd, size_t(size), out)) {
            out.clear();
            return Status::failure("content_io_error", "Short read of " + path.relative);
        }
        return {};
    });
}

Status ContentFiles::read_range(const ContentPath& path, uint64_t offset, size_t count, std::vector<uint8_t>& out) const {
    return read_range_if(path, offset, count, out, nullptr);
}

Status ContentFiles::read_range_if(const ContentPath& path, uint64_t offset, size_t count,
                                   std::vector<uint8_t>& out, const FileStamp* expected) const {
    auto status = check_content_relative(path.relative);
    if (status.ok()) status = with_root(path.root, false, [&](const std::string& root) -> Status {
        const auto physical = root + "/" + path.relative;
        uint64_t size = 0;
        const int fd = open_regular(physical, size);
        if (fd < 0) return fd == kNotFound ? Status::failure("content_not_found", path.relative) : io_error("open", physical);
        ScopeExit close_file([fd] { ::close(fd); });
        const size_t available = offset >= size ? 0 : size_t(std::min<uint64_t>(count, size - offset));
        if (expected && (available != count || !matches_stamp(physical, fd, size, *expected)))
            return Status::failure("content_changed", "File changed during range read");
        if (available && !seek_to(fd, offset)) return io_error("seek", physical);
        if (!read_chunk(fd, available, out))
            return Status::failure("content_io_error", "Short range read of " + path.relative);
        return {};
    });
    if (!status.ok()) out.clear();
    return status;
}

Status ContentFiles::read_blocks(const ContentPath& path, const FileStamp& expected,
                                 const std::function<void(const uint8_t*, size_t)>& consume) const {
    return read_slice(path, expected, 0, expected.size, consume);
}

Status ContentFiles::read_slice(const ContentPath& path, const FileStamp& expected,
                                uint64_t offset, uint64_t length,
                                const std::function<void(const uint8_t*, size_t)>& consume) const {
    if (offset > expected.size || length > expected.size - offset)
        return Status::failure("content_range_invalid", "Read outside the expected file");
    return scan_blocks(path, expected, offset, offset + length, false, [&](const uint8_t* data, size_t count) {
        consume(data, count);
        return Status{};
    });
}

Status ContentFiles::copy_slice(const ContentPath& source, const FileStamp& expected,
                                ContentWriteSession& destination, size_t limit) const {
    if (destination.owner_ != this || !destination.open() || source.root != destination.target_.root ||
        destination.target_ == source || destination.written_ > expected.size || (!limit && expected.size))
        return Status::failure("content_copy_invalid", "Invalid copy session or slice");
    const auto offset = destination.written_;
    const auto end = offset + std::min<uint64_t>(limit, expected.size - offset);
    auto result = scan_blocks(source, expected, offset, end, true, [&](const uint8_t* data, size_t count) {
        return destination.append_guarded(data, count);
    });
    if (!result.ok()) destination.failed_ = true;
    return result;
}

Status ContentFiles::scan_blocks(const ContentPath& path, const FileStamp& expected, uint64_t offset,
                                 uint64_t end, bool write, const BlockConsumer& consume) const {
    if (auto status = check_content_relative(path.relative); !status.ok()) return status;
    const auto volume = generation(path.root);
    std::vector<uint8_t> buffer;
    // Keep an open descriptor for up to 16 reads. Never retain it across mount
    // guards, and give other storage users a chance between slices.
    do {
        auto result = with_root(path.root, write, [&](const std::string& root) -> Status {
            if (generation(path.root) != volume)
                return Status::failure("content_volume_changed", "Volume changed during read");
            const auto physical = root + "/" + path.relative;
            uint64_t size = 0;
            const int fd = open_regular(physical, size);
            if (fd < 0) return fd == kNotFound ? Status::failure("content_not_found", path.relative) : io_error("open", physical);
            ScopeExit close_file([fd] { ::close(fd); });
            if (!matches_stamp(physical, fd, size, expected))
                return Status::failure("content_changed", "File changed during read");
            if (!seek_to(fd, offset)) return io_error("seek", physical);
            for (unsigned block = 0; block < 16 && offset < end; ++block) {
                const auto n = size_t(std::min<uint64_t>(4096, end - offset));
                if (!read_chunk(fd, n, buffer))
                    return Status::failure("content_io_error", "Short read of " + path.relative);
                if (auto status = consume(buffer.data(), n); !status.ok()) return status;
                offset += n;
            }
            return {};
        });
        if (!result.ok()) return result;
    } while (offset < end);
    return {};
}

Status ContentFiles::stat(const ContentPath& path, FileStamp& out) const {
    bool directory = false;
    return inspect(path, out, directory);
}

Status ContentFiles::is_directory(const ContentPath& path, bool& out) const {
    FileStamp stamp;
    return inspect(path, stamp, out);
}

Status ContentFiles::inspect(const ContentPath& path, FileStamp& out, bool& directory) const {
    if (auto status = check_content_relative(path.relative); !status.ok()) return status;
    return with_root(path.root, false, [&](const std::string& root) -> Status {
        struct stat st{};
        const auto physical = root + "/" + path.relative;
        if (!content_info(physical, &st)) {
            if (errno == ENOENT || errno == ENOTDIR) return Status::failure("content_not_found", path.relative);
            return io_error("stat", physical);
        }
        out = FileStamp{uint64_t(st.st_size), int64_t(st.st_mtime)};
        directory = S_ISDIR(st.st_mode);
        return {};
    });
}

namespace {
template<class Consumer>
Status enumerate_names(const std::string& physical, const std::string& relative, size_t limit, Consumer consume) {
    DIR* handle = content_directory(physical);
    if (!handle) return errno == ENOENT || errno == ENOTDIR ? Status::failure("content_not_found", relative)
                                                           : io_error("opendir", physical);
    struct DirectoryGuard {
        DIR* handle;
        ~DirectoryGuard() { ::closedir(handle); }
    } guard{handle};
    size_t count = 0;
    for (;;) {
        errno = 0;
        const auto* entry = ::readdir(handle);
        if (!entry) return errno ? io_error("readdir", physical) : Status{};
        const std::string_view name(entry->d_name);
        if (name == "." || name == "..") continue;
        if (count++ >= limit)
            return Status::failure("content_too_large", "Directory has more than the listing limit");
#if defined(__linux__) && defined(SC_PI_CONTENT_READS) && SC_PI_CONTENT_READS
        struct stat info{};
        if (::fstatat(::dirfd(handle), entry->d_name, &info, AT_SYMLINK_NOFOLLOW) != 0) {
            if (errno == ENOENT) continue;
            return io_error("stat", physical);
        }
        if (!S_ISREG(info.st_mode) && !S_ISDIR(info.st_mode)) continue;
        const auto type = S_ISDIR(info.st_mode) ? DT_DIR : DT_REG;
#else
        const auto type = entry->d_type;
#endif
        if (auto result = consume(name, type); !result.ok()) return result;
    }
}

StampedDirectoryEntry directory_entry(std::string name, const struct stat& st) {
    return {std::move(name), S_ISDIR(st.st_mode), FileStamp{uint64_t(st.st_size), int64_t(st.st_mtime)}};
}
} // namespace

bool ContentFiles::contains_files(const ContentPath& directory, const std::vector<std::string_view>& sorted_names) const {
    if (!check_content_relative(directory.relative).ok()) return false;
    for (auto name : sorted_names) {
        if (name.find('/') != std::string_view::npos || directory.relative.size() + 1 + name.size() > 512 ||
            !check_content_relative(name).ok()) return false;
    }
    // Store one bit per requested name, independent of the directory size.
    // Unknown types and alternate FAT spellings fall back to normal lookup.
    std::vector<bool> found(sorted_names.size());
    const auto result = with_root(directory.root, false, [&](const std::string& root) -> Status {
        return enumerate_names(root + "/" + directory.relative, directory.relative, 1024,
                               [&](std::string_view name, unsigned type) {
            if (type == DT_REG) {
                const auto it = std::lower_bound(sorted_names.begin(), sorted_names.end(), name);
                if (it != sorted_names.end() && *it == name) found[it - sorted_names.begin()] = true;
            }
            return Status{};
        });
    });
    return result.ok() && std::find(found.begin(), found.end(), false) == found.end();
}

Status ContentFiles::list(const ContentPath& directory, size_t max_entries, std::vector<DirectoryEntry>& out) const {
    if (!directory.relative.empty())
        if (auto status = check_content_relative(directory.relative); !status.ok()) return status;
    out.clear();
    auto result = with_root(directory.root, false, [&](const std::string& root) -> Status {
        const auto physical = directory.relative.empty() ? root : root + "/" + directory.relative;
        return enumerate_names(physical, directory.relative, max_entries, [&](std::string_view child, unsigned type) -> Status {
            bool directory = type == DT_DIR;
            if (!directory && type != DT_REG) {
                // Some filesystems provide no type, or a link whose target
                // must be checked to preserve the listing semantics.
                struct stat st{};
                if (!content_info((physical + "/").append(child), &st))
                    return errno == ENOENT ? Status{} : io_error("stat", physical);
                directory = S_ISDIR(st.st_mode);
            }
            out.push_back({std::string(child), directory});
            return {};
        });
    });
    if (result.ok()) std::sort(out.begin(), out.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
    else out.clear();
    return result;
}

Status ContentFiles::visit_page(const ContentPath& directory, size_t max_entries, size_t start,
                                size_t& total, const PageVisitor& accept) const {
    if (!directory.relative.empty())
        if (auto status = check_content_relative(directory.relative); !status.ok()) return status;
    return with_root(directory.root, false, [&](const std::string& root) -> Status {
        const auto physical = directory.relative.empty() ? root : root + "/" + directory.relative;
        std::vector<std::string> names;
        auto scan = enumerate_names(physical, directory.relative, max_entries, [&](std::string_view name, unsigned) {
            names.emplace_back(name);
            return Status{};
        });
        if (!scan.ok()) return scan;
        total = names.size();
        if (start >= total) return {};
        std::sort(names.begin(), names.end());
        auto child = physical + "/";
        for (size_t i = start; i < total; ++i) {
            child.resize(physical.size() + 1);
            child += names[i];
            struct stat st{};
            if (!content_info(child, &st)) return io_error("stat", child);
            if (!accept(directory_entry(std::move(names[i]), st))) break;
        }
        return {};
    });
}

Status ContentFiles::remove_packs_of(const ContentPath& source, const std::string& physical_root, ChangeOrigin origin,
                                     std::vector<ChangeEvent>& events) {
    const auto below = content_layout::source_relative(source.relative);
    if (!below) return {};
    const auto compiled = physical_root + "/" + std::string(content_layout::kCompiledDirectory);
    DIR* handle = ::opendir(compiled.c_str());
    if (!handle) return errno == ENOENT ? Status{} : io_error("opendir", compiled);
    std::vector<std::string> targets;
    for (;;) {
        errno = 0;
        const auto* entry = ::readdir(handle);
        if (!entry) break;
        if (entry->d_name[0] && entry->d_name[0] != '.') targets.emplace_back(entry->d_name);
    }
    const auto enumeration = errno ? io_error("readdir", compiled) : Status{};
    ::closedir(handle);
    if (!enumeration.ok()) return enumeration;
    const Operation unbounded(OperationId{}, UINT64_MAX);
    for (const auto& target : targets) {
        const auto pack = content_layout::pack_relative(target, *below);
        const auto physical = physical_root + "/" + pack;
        struct stat st{};
        if (!exists(physical, &st)) {
            if (errno == ENOENT || errno == ENOTDIR) continue;
            return io_error("stat", physical);
        }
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
    std::lock_guard<std::mutex> lock(mutation_mutex_);
    return with_root(path.root, true, [&](const std::string& root) -> Status {
        const auto physical = root + "/" + path.relative;
        struct stat st{};
        const auto parent = parent_of(physical);
        if (!exists(parent, &st)) {
            if (errno != ENOENT && errno != ENOTDIR) return io_error("stat", parent);
            return Status::failure("content_not_found", "Target directory missing for " + path.relative);
        }
        if (!S_ISDIR(st.st_mode)) return Status::failure("content_not_found", path.relative);
        if (exists(physical, &st)) {
            if (S_ISDIR(st.st_mode)) return Status::failure("content_is_directory", path.relative);
        } else if (errno != ENOENT) return io_error("stat", physical);
        const auto prefix = parent + "/." + name_of(physical) + std::string(content_layout::kTemporaryMarker);
        std::string temp;
        int fd = -1;
        // A reboot may leave an older temporary with the same counter.
        for (unsigned attempt = 0; attempt < 32; ++attempt) {
            const auto id = ++temp_counter_;
            if (!id) continue;
            temp = prefix + std::to_string(id);
            fd = ::open(temp.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0666);
            if (fd >= 0 || errno != EEXIST) break;
        }
        if (fd < 0) return io_error("create temporary file", temp);
        auto* file = ::fdopen(fd, "wb");
        if (!file) {
            const auto failure = io_error("open temporary stream", temp);
            ::close(fd);
            ::unlink(temp.c_str());
            return failure;
        }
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
                if (auto compared = compare_file(root, generation(snapshot.path.root), snapshot); !compared.ok()) return compared;
            }
            if (auto removed = remove_packs_of(session.target_, root, session.origin_, events); !removed.ok()) return removed;
            if (test_fault_ == TestFault::fail_after_pack_removal)
                return Status::failure("content_test_fault", "Injected failure after pack removal");
            if (auto replaced = replace_file(session.physical_temp_, session.physical_target_); !replaced.ok()) return replaced;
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
    return write_atomic_if(path, bytes.data(), bytes.size(), origin, expected);
}

Status ContentFiles::write_atomic_if(const ContentPath& path, const uint8_t* bytes, size_t size, ChangeOrigin origin,
                                     const std::vector<ContentWriteExpectation>& expected, std::optional<uint64_t> generation) {
    for (const auto& snapshot : expected) {
        if (snapshot.path.root != path.root) return invalid_path("Expected file is on a different volume");
        if (auto valid = check_content_relative(snapshot.path.relative); !valid.ok()) return valid;
    }
    ContentWriteSession session;
    if (auto status = begin_write(path, size, origin, session); !status.ok()) return status;
    if (generation && session.generation_ != *generation)
        return Status::failure("content_volume_changed", "Volume changed before conditional write");
    if (auto status = session.append(bytes, size); !status.ok()) return status;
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
                if (auto compared = compare_file(root, generation(snapshot.path.root), snapshot); !compared.ok()) return compared;
            }
            const auto physical = root + "/" + path.relative;
            struct stat st{};
            if (!exists(physical, &st)) return Status::failure("content_not_found", path.relative);
            if (origin == ChangeOrigin::sweeper && content_layout::temporary_name(name_of(physical)) &&
                (open_sessions() || !S_ISREG(st.st_mode)))
                return Status::failure("content_busy", path.relative);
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
            if (origin == ChangeOrigin::sweeper) {
                // Recheck under the same lock as publication. Never sweep the
                // only copy of an interface after an interrupted folder swap.
                const auto name = name_of(physical);
                const auto folder = content_layout::replaced_folder(name);
                struct stat replacement{};
                if (!folder || !S_ISDIR(st.st_mode) || path.relative != std::string(content_layout::kSourcePrefix) + name ||
                    !exists(parent_of(physical) + "/" + std::string(*folder), &replacement) || !S_ISDIR(replacement.st_mode))
                    return Status::failure("content_busy", path.relative);
            }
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
            if (directory) {
                if (::rename(source.c_str(), target.c_str()) != 0) return io_error("rename", source);
            } else if (auto replaced = replace_file(source, target); !replaced.ok()) return replaced;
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
