#pragma once
#include "import_wire.hpp"
#include "sd_font_import.hpp"

namespace smoothie_control::platform {
// One update worker owns this session. Transfer identity and retry admission
// are enforced by its scheduler-side controller, not by this adapter.
class FontTransferSession {
public:
    explicit FontTransferSession(FontImportStore& store) : session_(store) {}
    Status apply(const ImportWireRequest& request, const FontImportStore::Cancelled& cancelled = {}) {
        if (cancelled && cancelled()) return {"cancelled", "Font transfer cancelled"};
        if (request.operation=="abort") { session_.abort(); return {}; }
        if (request.operation=="font-begin")
            return session_.begin(request.font.size,request.font.length,request.font.sha256,request.font.staging_id);
        if (request.operation=="font-chunk")
            return session_.append(request.offset,reinterpret_cast<const uint8_t*>(request.payload.data()),request.payload.size());
        if (request.operation=="publish") return session_.publish(cancelled);
        return {"unsupported", "Unsupported font transfer operation"};
    }
private:
    FontImportSession session_;
};
} // namespace smoothie_control::platform
