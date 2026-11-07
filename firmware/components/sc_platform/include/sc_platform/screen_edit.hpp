#pragma once
#include "storage.hpp"
#include <smoothie_control/core.hpp>

namespace smoothie_control::platform {

/** Result of publishing one validated edit to a complete immutable package revision. */
struct ScreenEditTransaction {
    ScreenEditCommit commit;
    std::optional<PackageManifest> manifest;
};

/** Applies an authored YAML edit and atomically selects a verified full-package revision. */
Result<ScreenEditTransaction> apply_screen_edit_transaction(
    RevisionStore& store,
    const std::string& base_revision,
    const std::string& path,
    const ScreenCustomization& customization,
    const std::string& new_revision,
    const Limits& limits,
    const ComponentRegistry* registry,
    Operation& operation);

} // namespace smoothie_control::platform
