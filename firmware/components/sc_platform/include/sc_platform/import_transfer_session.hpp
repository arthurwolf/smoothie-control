#pragma once
#include "content_update.hpp"
#include "import_path_assembly.hpp"
#include "import_wire.hpp"
#include "sd_font_transfer.hpp"
#include <optional>

namespace smoothie_control::platform {
// All methods run on the importer's owning worker, with one request at a time.
// This object never changes the selected interface; publish replaces data/screens/src/<folder>.
class ImportTransferSession {
public:
    explicit ImportTransferSession(FolderImport& importer):importer_(importer) {}
    Status apply(const ImportWireRequest& request, Operation* operation=nullptr) {
        if (operation && (operation->cancelled() || operation->expired()))
            return {"cancelled", "Import operation cancelled or expired"};
        if (request.operation=="abort") {
            if (active_) importer_.abort();
            reset();
            return {};
        }
        if (request.operation=="begin") {
            if (active_) return {"content_update_busy", "Transfer already active"};
            auto result=importer_.begin(ContentRoot::sd, request.folder, request.length);
            if (result.ok()) active_=true;
            return result;
        }
        if (!active_) return {"content_transaction_invalid", "No active import"};
        if (request.operation=="path-begin") {
            if (file_open_ || path_ready_ || request.length > 512 || !paths_.begin(static_cast<std::size_t>(request.length)))
                return {"content_path_invalid", "Path declaration already active or invalid"};
            path_ready_=false;
            path_.clear();
            return {};
        }
        if (request.operation=="path-fragment") {
            if (request.offset > 512 || !paths_.append(static_cast<std::size_t>(request.offset), request.payload))
                return {"content_offset_mismatch", "Path fragment offset or size"};
            if (paths_.complete()) {
                if (!paths_.finish(path_)) return {"content_path_invalid", "Invalid relative path"};
                path_ready_=true;
            }
            return {};
        }
        if (request.operation=="chunk") {
            if (!path_ready_) return {"content_path_invalid", "Complete path required before chunk"};
            auto result=importer_.write(path_, request.offset,
                reinterpret_cast<const uint8_t*>(request.payload.data()), request.payload.size(), request.last);
            if (result.ok()) {
                file_open_=!request.last;
                if (request.last) path_ready_=false;
            } else if (!importer_.active()) reset();  // the importer discarded the upload
            return result;
        }
        if (request.operation=="publish") {
            if (file_open_ || path_ready_ || paths_.active()) return {"content_transaction_incomplete", "File or path remains open"};
            if (!operation) return {"content_transaction_invalid", "Publication requires an operation"};
            auto result=importer_.publish(*operation);
            if (result.ok() || !importer_.active()) reset();
            return result;
        }
        return {"unsupported", "Unsupported import operation"};
    }
private:
    void reset() {
        active_=false;
        file_open_=false;
        path_ready_=false;
        paths_=ImportPathAssembly{};
        path_.clear();
    }
    FolderImport& importer_;
    ImportPathAssembly paths_;
    std::string path_;
    bool active_=false, path_ready_=false, file_open_=false;
};

// Lives exclusively on the update worker. The scheduler supplies one internal
// key for an entire transfer, separate from each operation's cancellation ID.
class ImportTransferWorker {
public:
    explicit ImportTransferWorker(FolderImport& importer,FontImportStore* fonts=nullptr):importer_(importer),fonts_(fonts) {}
    Status apply(const ImportWireRequest& request, RequestKey key, Operation* operation=nullptr) {
        if (!request.transfer || !key.session_id || !key.request_id)
            return {"content_transaction_invalid", "Transfer and internal key required"};
        if ((!session_ && !font_session_) || (closed_ && request.transfer>transfer_)) {
            if (request.operation=="font-begin" && !fonts_)
                return {"unsupported", "Font storage is unavailable"};
            session_.reset();
            font_session_.reset();
            if (request.operation=="font-begin") font_session_.emplace(*fonts_);
            else session_.emplace(importer_);
            transfer_=request.transfer;
            key_=key;
            closed_=false;
        }
        if (closed_ || request.transfer!=transfer_ || !(key==key_))
            return {"content_transaction_invalid", "Transfer identity or internal key differs"};
        auto result=font_session_
            ? font_session_->apply(request,[operation] { return operation && (operation->cancelled() || operation->expired()); })
            : session_->apply(request,operation);
        if (result.ok() && (request.operation=="abort" || request.operation=="publish")) closed_=true;
        return result;
    }
private:
    FolderImport& importer_;
    FontImportStore* fonts_;
    std::optional<ImportTransferSession> session_;
    std::optional<FontTransferSession> font_session_;
    RequestKey key_{};
    uint64_t transfer_=0;
    bool closed_=false;
};
}
