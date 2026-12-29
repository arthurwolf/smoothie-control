#pragma once
// ContentFiles: the only code allowed to write under the SD card or the interface flash partition
// (docs/plan/2026-11-20-compiled-screens-plain-folders.md §3.3). Every durable mutation emits
// ChangeEvents after the data is published, so caches (checked set, decoded screens, assets) and
// MTP can invalidate exactly what changed. Before a YAML source under data/screens/src/ changes,
// its compiled packs are deleted first, so a reset can never leave "new source + old pack".
// firmware/tests/tooling/check_sd_writes.py enforces the single-writer rule.
#include "sc_platform/base.hpp"
#include "sc_platform/content_layout.hpp"
#include <cstdio>

namespace smoothie_control::platform {
enum class ContentRoot : uint8_t { sd, flash, builtin };
const char* content_root_name(ContentRoot root);

struct ContentPath {
    ContentRoot root = ContentRoot::sd;
    std::string relative;  // no leading '/', no "." or ".." components, no empty components
    bool operator==(const ContentPath& other) const { return root == other.root && relative == other.relative; }
};
struct FileStamp {
    uint64_t size = 0;
    int64_t mtime = 0;  // st_mtime seconds
    bool operator==(const FileStamp& other) const { return size == other.size && mtime == other.mtime; }
    bool operator!=(const FileStamp& other) const { return !(*this == other); }
};
// Full tree walks only need names and types. Only a displayed page pays
// for the size and modification time of each file.
struct DirectoryEntry { std::string name; bool is_directory = false; };
struct StampedDirectoryEntry { std::string name; bool is_directory = false; FileStamp stamp; };

enum class ChangeOrigin : uint8_t { editor, llm, mtp, shell, web, import, compiler, fonts, config, sweeper, unknown };
enum class ChangeKind : uint8_t { written, removed, renamed_from, renamed_to, directory_created, directory_removed, volume_reset };
const char* change_origin_name(ChangeOrigin origin);
const char* change_kind_name(ChangeKind kind);
struct ChangeEvent { ContentPath path; ChangeKind kind = ChangeKind::written; ChangeOrigin origin = ChangeOrigin::unknown; uint64_t generation = 0; };

// Validates a root-relative path: returns an empty Status or content_path_invalid.
Status check_content_relative(std::string_view relative);

class ContentFiles;
/** Bytes and digests are exclusive. With neither, publication requires an absent file. */
struct ContentDigest {
    uint64_t generation;
    uint64_t size;
    std::array<uint8_t, 32> sha256;
};
struct ContentWriteExpectation {
    ContentPath path;
    const std::vector<uint8_t>* bytes = nullptr;
    // Compare the entire file against bytes[offset..end), e.g. the saved
    // revision at the end of an undo record. The caller owns the vector.
    size_t offset = 0;
    // Large compiled-screen inputs are hashed in chunks. Recheck under the
    // mutation lock without pinning every source file until publication.
    std::optional<ContentDigest> digest = std::nullopt;
};
// A streaming write into a private temporary file next to the target. Nothing is visible at the
// target until commit(); destruction without commit() aborts (removes the temporary file).
class ContentWriteSession {
    friend class ContentFiles;
    ContentFiles* owner_ = nullptr;
    ContentPath target_;
    std::string physical_target_, physical_temp_;
    std::FILE* file_ = nullptr;
    uint64_t expected_ = 0, written_ = 0;
    uint64_t generation_ = 0;  // volume generation at begin_write; a remount invalidates the session
    ChangeOrigin origin_ = ChangeOrigin::unknown;
    bool failed_ = false;
    Status append_guarded(const uint8_t* bytes, size_t count);
public:
    static constexpr uint64_t kUnknownSize = UINT64_MAX;
    ContentWriteSession() = default;
    ContentWriteSession(const ContentWriteSession&) = delete;
    ContentWriteSession& operator=(const ContentWriteSession&) = delete;
    ContentWriteSession(ContentWriteSession&& other) noexcept { *this = std::move(other); }
    ContentWriteSession& operator=(ContentWriteSession&& other) noexcept;
    ~ContentWriteSession() { abort(); }
    bool open() const { return file_ != nullptr; }
    uint64_t written() const { return written_; }
    const ContentPath& target() const { return target_; }
    Status append(const uint8_t* bytes, size_t count);
    // fsync + rename over the target, then ChangeEvents. Fails with content_size_mismatch when
    // the expected size given to begin_write was not reached exactly.
    Status commit();
    void abort();
};

// The file operations the compiled-pack machinery needs (plan Phase 4: CompileService, PackLoader,
// BackgroundChecker). ContentFiles is the production implementation; host tests wrap a real
// ContentFiles on a temporary directory to count and fail calls per path.
class ContentStore {
public:
    virtual ~ContentStore() = default;
    virtual Status read(const ContentPath& path, size_t limit, std::vector<uint8_t>& out) const = 0;
    virtual Status read_range(const ContentPath& path, uint64_t offset, size_t count, std::vector<uint8_t>& out) const = 0;
    virtual Status read_blocks(const ContentPath& path, const FileStamp& expected,
                               const std::function<void(const uint8_t*, size_t)>& consume) const = 0;
    virtual Status stat(const ContentPath& path, FileStamp& out) const = 0;
    virtual Status list(const ContentPath& directory, size_t max_entries, std::vector<DirectoryEntry>& out) const = 0;
    virtual Status write_atomic(const ContentPath& path, const std::vector<uint8_t>& bytes, ChangeOrigin origin) = 0;
    virtual Status write_atomic_if(const ContentPath& path, const std::vector<uint8_t>& bytes, ChangeOrigin origin,
                                   const std::vector<ContentWriteExpectation>& expected) = 0;
    virtual Status remove(const ContentPath& path, ChangeOrigin origin) = 0;
    virtual Status remove_tree(const ContentPath& path, ChangeOrigin origin, const Operation& operation) = 0;
    virtual Status make_directories(const ContentPath& path, ChangeOrigin origin) = 0;
    /** Streaming writes in progress (their .sc-tmp-* files must not be swept). */
    virtual size_t open_sessions() const = 0;
    virtual Status volume_serial(ContentRoot root, uint32_t& out) const = 0;
    virtual uint64_t generation(ContentRoot root) const = 0;
    virtual void notify_volume_reset(ContentRoot root) = 0;
};

class ContentFiles : public ContentStore {
public:
    using ListenerId = uint32_t;
    using Listener = std::function<void(const ChangeEvent&)>;
    // Runs work with the physical mount path of a root while that root is protected from
    // unmount. write=false requests read access only.
    using RootAccess = std::function<Status(ContentRoot, bool write, const std::function<Status(const std::string& physical_root)>&)>;
    using SerialReader = std::function<Status(ContentRoot, uint32_t&)>;
    enum class TestFault : uint8_t { none, fail_after_pack_removal };

    ContentFiles(RootAccess access, SerialReader serial);
    // Host tests and tools: plain directories as roots (empty flash_root = no flash root).
    ContentFiles(std::string sd_root, std::string flash_root);
    ~ContentFiles() override;
    ContentFiles(const ContentFiles&) = delete;
    ContentFiles& operator=(const ContentFiles&) = delete;

    Status read(const ContentPath& path, size_t limit, std::vector<uint8_t>& out) const override;
    Status read_range(const ContentPath& path, uint64_t offset, size_t count, std::vector<uint8_t>& out) const override;
    Status stat(const ContentPath& path, FileStamp& out) const override;
    Status inspect(const ContentPath& path, FileStamp& out, bool& directory) const;
    // Recheck the file stamp and read under one volume guard. Null expected
    // retains ordinary range semantics (short result allowed at EOF).
    Status read_range_if(const ContentPath& path, uint64_t offset, size_t count,
                         std::vector<uint8_t>& out, const FileStamp* expected) const;
    // Sequential scan. The consumer runs under the volume guard, must not re-enter
    // storage and must discard its partial result on failure.
    Status read_blocks(const ContentPath& path, const FileStamp& expected,
                       const std::function<void(const uint8_t*, size_t)>& consume) const override;
    // Validate the same stamp as read_blocks, but consume only this interval.
    // Useful for scheduler work that must yield between groups of sectors.
    Status read_slice(const ContentPath& path, const FileStamp& expected, uint64_t offset, uint64_t count,
                      const std::function<void(const uint8_t*, size_t)>& consume) const;
    // Continue a same-volume copy from the session's current offset. The caller
    // owns publication and must abort the session if a slice fails.
    Status copy_slice(const ContentPath& source, const FileStamp& expected,
                      ContentWriteSession& destination, size_t limit) const;
    Status is_directory(const ContentPath& path, bool& out) const;
    // Fast positive lookup for grouped manifest entries. On false, check
    // individual paths (FAT aliases, unknown file types or partial listing).
    bool contains_files(const ContentPath& directory, const std::vector<std::string_view>& sorted_names) const;
    // Sorted by name; "." and ".." omitted. content_too_large when more than max_entries exist.
    Status list(const ContentPath& directory, size_t max_entries, std::vector<DirectoryEntry>& out) const override;
    // Visit sorted entries starting at index start. A false return stops before
    // accepting the entry. The visitor runs under the read guard, without re-entry.
    using PageVisitor = std::function<bool(const StampedDirectoryEntry&)>;
    Status visit_page(const ContentPath& directory, size_t max_entries, size_t start,
                      size_t& total, const PageVisitor& accept) const;


    Status write_atomic(const ContentPath& path, const std::vector<uint8_t>& bytes, ChangeOrigin origin) override;
    Status write_atomic(const ContentPath& path, const uint8_t* bytes, size_t size, ChangeOrigin origin);
    /** Compare every snapshot under the writer lock, before pack invalidation or publication. */
    Status write_atomic_if(const ContentPath& path, const std::vector<uint8_t>& bytes, ChangeOrigin origin,
                           const std::vector<ContentWriteExpectation>& expected) override;
    Status write_atomic_if(const ContentPath& path, const uint8_t* bytes, size_t size, ChangeOrigin origin,
                           const std::vector<ContentWriteExpectation>& expected,
                           std::optional<uint64_t> generation = std::nullopt);
    Status begin_write(const ContentPath& path, uint64_t expected_bytes, ChangeOrigin origin, ContentWriteSession& out);
    // Removes one file or one empty directory.
    Status remove(const ContentPath& path, ChangeOrigin origin) override;
    Status remove_if(const ContentPath& path, ChangeOrigin origin,
                     const std::vector<ContentWriteExpectation>& expected);
    // Bounded recursive removal; stops with operation_cancelled when the operation is cancelled
    // or expired (a partial removal still emits directory_removed, conservatively).
    Status remove_tree(const ContentPath& path, ChangeOrigin origin, const Operation& operation) override;
    Status rename(const ContentPath& from, const ContentPath& to, ChangeOrigin origin);
    // mkdir -p; emits directory_created for each directory actually created.
    Status make_directories(const ContentPath& path, ChangeOrigin origin) override;

    Status volume_serial(ContentRoot root, uint32_t& out) const override;
    uint64_t generation(ContentRoot root) const override;
    // Called by the volume owner on mount, unmount, remount and detected card swap.
    void notify_volume_reset(ContentRoot root) override;

    ListenerId subscribe(Listener listener);
    void unsubscribe(ListenerId id);
    size_t open_sessions() const override { return open_sessions_.load(); }

    // Runs once from the destructor; the volume factory uses it to unregister its hooks.
    void set_destroy_hook(std::function<void()> hook) { on_destroy_ = std::move(hook); }
    void set_test_fault(TestFault fault) { test_fault_ = fault; }
    void set_test_volume_serial(uint32_t serial) { test_serial_ = serial; }

private:
    friend class ContentWriteSession;
    RootAccess access_;
    SerialReader serial_;
    std::atomic<uint64_t> generations_[3] = {};
    std::atomic<size_t> open_sessions_{0};
    std::atomic<uint32_t> temp_counter_{0};
    mutable std::mutex mutation_mutex_;
    std::mutex listener_mutex_;
    std::vector<std::pair<ListenerId, Listener>> listeners_;
    ListenerId next_listener_ = 1;
    TestFault test_fault_ = TestFault::none;
    uint32_t test_serial_ = 0x5C000001u;
    std::function<void()> on_destroy_;

    using BlockConsumer = std::function<Status(const uint8_t*, size_t)>;
    Status scan_blocks(const ContentPath& path, const FileStamp& expected, uint64_t start,
                       uint64_t end, bool write, const BlockConsumer& consume) const;
    Status with_root(ContentRoot root, bool write, const std::function<Status(const std::string&)>& work) const;
    void emit(std::vector<ChangeEvent>&& events);
    // Deletes the compiled packs (files or directories) of a src/ path in every target directory;
    // appends removed events. Must run inside with_root(write).
    Status remove_packs_of(const ContentPath& source, const std::string& physical_root, ChangeOrigin origin,
                           std::vector<ChangeEvent>& events);
    Status commit_session(ContentWriteSession& session, const std::vector<ContentWriteExpectation>& expected = {});
};
} // namespace smoothie_control::platform
