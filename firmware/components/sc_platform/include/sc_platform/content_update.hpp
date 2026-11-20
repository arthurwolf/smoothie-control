#pragma once
// FolderImport: an interface (or the shared library) uploaded as a plain folder (plan Task 1.7, A10).
// Files are written below data/screens/src/.incoming-<folder>/ through ContentFiles. publish()
// moves an existing data/screens/src/<folder> aside (.trash-<folder>-<n>), renames the incoming
// folder into place, then removes the old copy. Until publish the existing folder is untouched;
// abort() or a failed publish removes only the incoming folder.
#include "sc_platform/content_files.hpp"
#include <optional>
#include <string>

namespace smoothie_control::platform {
class FolderImport {
public:
    explicit FolderImport(ContentFiles& files) : files_(files) {}
    // folder: interface id grammar or "shared". total_bytes: sum of all file sizes.
    Status begin(ContentRoot root, std::string folder, uint64_t total_bytes);
    // One file at a time, contiguous offsets from 0; last closes (commits) the file.
    Status write(const std::string& relative, uint64_t offset, const uint8_t* bytes, size_t size, bool last);
    Status publish(Operation& operation);
    void abort();
    bool active() const { return active_; }
    const std::string& folder() const { return folder_; }
    ContentRoot root() const { return root_; }

    static std::string incoming_relative(const std::string& folder);
    static std::string folder_relative(const std::string& folder);

private:
    ContentFiles& files_;
    ContentRoot root_ = ContentRoot::sd;
    std::string folder_, open_path_;
    uint64_t expected_ = 0, written_ = 0;
    ContentWriteSession session_;
    bool active_ = false;
    Status fail(Status status);
    Status check_metadata() const;
};
}  // namespace smoothie_control::platform
