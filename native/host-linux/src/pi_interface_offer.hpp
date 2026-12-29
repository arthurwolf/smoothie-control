#pragma once
#include "sc_platform/interface_catalogue.hpp"

namespace smoothie_control::linux_host {

// Compare the presentation and package declaration that were offered to
// the operator. Required content is discarded by scan and validated again
// by inspect. Machine permissions still depend on the exact screen digest.
inline bool same_interface_offer(const platform::InterfaceEntry& reviewed,
                                 const platform::InterfaceEntry& actual) {
    if (!reviewed.valid() || !actual.valid() || reviewed.interface_id != actual.interface_id ||
        reviewed.root != actual.root || reviewed.folder != actual.folder ||
        reviewed.info.id != actual.info.id || reviewed.info.title != actual.info.title ||
        reviewed.info.description != actual.info.description) return false;
    const auto& a = reviewed.metadata;
    const auto& b = actual.metadata;
    if (a.schema_version != b.schema_version || a.package_id != b.package_id ||
        a.package_version != b.package_version || a.entry_screen != b.entry_screen ||
        a.theme != b.theme || a.frame != b.frame || a.required_capabilities != b.required_capabilities ||
        a.plugins.size() != b.plugins.size()) return false;
    for (std::size_t i = 0; i < a.plugins.size(); ++i) {
        const auto& x = a.plugins[i];
        const auto& y = b.plugins[i];
        if (x.id != y.id || x.wasm_path != y.wasm_path || x.permissions != y.permissions ||
            x.limits != y.limits) return false;
    }
    return true;
}

} // namespace smoothie_control::linux_host
