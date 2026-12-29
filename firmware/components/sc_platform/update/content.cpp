#include "sc_platform/content_update.hpp"
#include "sc_platform/interface_catalogue.hpp"
#include <smoothie_control/core.hpp>
#include <smoothie_control/interface_settings.hpp>

namespace smoothie_control::platform {
namespace {
constexpr size_t kMetadataLimit = 262144;
std::string parent_of(const std::string& relative) {
    const auto slash = relative.rfind('/');
    return slash == std::string::npos ? std::string{} : relative.substr(0, slash);
}
}  // namespace

std::string FolderImport::incoming_relative(const std::string& folder) {
    return std::string(content_layout::kSourcePrefix) + ".incoming-" + folder;
}
std::string FolderImport::folder_relative(const std::string& folder) {
    return std::string(content_layout::kSourcePrefix) + folder;
}

Status FolderImport::fail(Status status) {
    abort();
    return status;
}

Status FolderImport::begin(ContentRoot root, std::string folder, uint64_t total_bytes) {
    if (active_) return Status::failure("content_update_busy", "A folder upload is already active");
    if (root == ContentRoot::builtin) return Status::failure("content_root_unavailable", "Built-in content is read-only");
    if (folder != "shared" && !valid_interface_folder(folder))
        return Status::failure("interface_folder_invalid", "Folder names start with a-z and use up to 48 of a-z, 0-9, '_' or '-'");
    root_ = root;
    folder_ = std::move(folder);
    expected_ = total_bytes;
    written_ = 0;
    open_path_.clear();
    const ContentPath incoming{root_, incoming_relative(folder_)};
    // A stale incoming folder from an interrupted upload is discarded.
    Operation cleanup({0, 0}, UINT64_MAX);
    auto status = files_.remove_tree(incoming, ChangeOrigin::import, cleanup);
    if (!status.ok() && status.code != "content_not_found") return status;
    status = files_.make_directories(incoming, ChangeOrigin::import);
    if (!status.ok()) return status;
    active_ = true;
    return {};
}

Status FolderImport::write(const std::string& relative, uint64_t offset, const uint8_t* bytes, size_t size, bool last) {
    if (!active_) return Status::failure("content_transaction_invalid", "No active folder upload");
    if (size > expected_ || written_ > expected_ - size)
        return fail(Status::failure("content_size_mismatch", "Upload exceeds its declared total size"));
    // Continuations must match the validated open path exactly. Build and
    // validate the destination only on the first fragment of each file.
    if (!session_.open()) {
        if (auto valid = check_content_relative(relative); !valid.ok()) return fail(valid);
        const ContentPath target{root_, incoming_relative(folder_) + "/" + relative};
        if (offset != 0) return fail(Status::failure("content_offset_mismatch", "A file must start at offset 0"));
        if (const auto parent = parent_of(relative); !parent.empty()) {
            auto made = files_.make_directories({root_, incoming_relative(folder_) + "/" + parent}, ChangeOrigin::import);
            if (!made.ok()) return fail(made);
        }
        auto status = files_.begin_write(target, ContentWriteSession::kUnknownSize, ChangeOrigin::import, session_);
        if (!status.ok()) return fail(status);
        open_path_ = relative;
    } else if (relative != open_path_ || offset != session_.written()) {
        return fail(Status::failure("content_offset_mismatch", "Chunks must continue the open file at its current size"));
    }
    if (size) {
        auto status = session_.append(bytes, size);
        if (!status.ok()) return fail(status);
        written_ += size;
    }
    if (last) {
        auto status = session_.commit();
        if (!status.ok()) return fail(status);
        open_path_.clear();
    }
    return {};
}

Status FolderImport::check_metadata() const {
    if (folder_ == "shared") return {};
    const auto base = incoming_relative(folder_);
    std::vector<uint8_t> bytes;
    auto status = files_.read({root_, base + "/package.yaml"}, kMetadataLimit, bytes);
    if (!status.ok()) return Status::failure("package_metadata_missing", "package.yaml: " + status.message);
    if (auto metadata = decode_package_metadata(bytes, Limits{}); !metadata.ok)
        return Status::failure("package_metadata_invalid", "package.yaml: " + metadata.error.message);
    status = files_.read({root_, base + "/interface.yaml"}, 4096, bytes);
    if (!status.ok()) return Status::failure("interface_metadata_missing", "interface.yaml: " + status.message);
    if (auto decoded = decode_interface_metadata(bytes, folder_, Limits{}); !decoded.ok)
        return Status::failure("interface_metadata_invalid", "interface.yaml: " + decoded.error.message);
    return {};
}

Status FolderImport::publish(Operation& operation) {
    if (!active_) return Status::failure("content_transaction_invalid", "No active folder upload");
    if (session_.open()) return fail(Status::failure("content_transaction_incomplete", "A file remains open"));
    if (written_ != expected_) return fail(Status::failure("content_size_mismatch", "Upload is shorter than its declared total size"));
    if (operation.cancelled() || operation.expired()) return fail(Status::failure("cancelled", "Upload cancelled before publication"));
    if (auto status = check_metadata(); !status.ok()) return fail(status);
    const ContentPath incoming{root_, incoming_relative(folder_)}, target{root_, folder_relative(folder_)};
    std::optional<ContentPath> trash;
    bool exists = false;
    if (auto status = files_.is_directory(target, exists); !status.ok() && status.code != "content_not_found") return fail(status);
    if (exists) {
        for (int n = 1; n < 1000 && !trash; ++n) {
            ContentPath candidate{root_, std::string(content_layout::kSourcePrefix) + ".trash-" + folder_ + "-" + std::to_string(n)};
            bool taken = false;
            files_.is_directory(candidate, taken);
            FileStamp stamp;
            if (!taken && !files_.stat(candidate, stamp).ok()) trash = candidate;
        }
        if (!trash) return fail(Status::failure("content_exists", "No free trash name for the replaced folder"));
        if (auto status = files_.rename(target, *trash, ChangeOrigin::import); !status.ok()) return fail(status);
    }
    if (auto status = files_.rename(incoming, target, ChangeOrigin::import); !status.ok()) {
        if (trash) files_.rename(*trash, target, ChangeOrigin::import);  // put the previous folder back
        return fail(status);
    }
    active_ = false;
    // The old copy is no longer referenced; a failure here only leaves a .trash folder behind.
    if (trash) (void)files_.remove_tree(*trash, ChangeOrigin::import, operation);
    return {};
}

void FolderImport::abort() {
    session_.abort();
    open_path_.clear();
    if (!active_) return;
    active_ = false;
    Operation cleanup({0, 0}, UINT64_MAX);
    (void)files_.remove_tree({root_, incoming_relative(folder_)}, ChangeOrigin::import, cleanup);
}
}  // namespace smoothie_control::platform
