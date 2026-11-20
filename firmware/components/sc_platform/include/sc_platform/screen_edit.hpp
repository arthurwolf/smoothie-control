#pragma once
// ContentEditService: on-device screen edits on plain interface folders (plan Task 1.6).
// The edited file is data/screens/src/<folder>/<path>. Before the source changes, its previous
// bytes are kept as "<path>.bak" (one level of undo). Both writes go through ContentFiles, so
// compiled packs of the source are deleted first and caches see the change events.
#include "sc_platform/content_files.hpp"
#include <smoothie_control/core.hpp>
#include <functional>
#include <optional>

namespace smoothie_control::platform {

struct EditOutcome {
    bool changed = false;
    Bytes bytes;                   // the source now on disk
    std::optional<Status> compile; // nullopt until the compiler runs on the device (plan Phase 4/6)
};

class ContentEditService {
public:
    // Compiles a just-written source; empty until the device compiler exists.
    using CompileHook = std::function<Status(const ContentPath&, Operation&)>;
    ContentEditService(ContentFiles& files, Limits limits, const ComponentRegistry* registry, CompileHook compile = {})
        : files_(files), limits_(limits), registry_(registry), compile_(std::move(compile)) {}

    // Applies one customization (increment/reorder) to the YAML at path, origin editor.
    Result<EditOutcome> customize(const ContentPath& path, const ScreenCustomization& customization, Operation& operation);
    // Replaces a YAML source. When restore_on_failure is set and compilation fails, the backup is
    // written back and the compile failure is returned.
    Result<EditOutcome> replace_source(const ContentPath& path, Bytes yaml, ChangeOrigin origin, bool restore_on_failure,
                                       Operation& operation);

    static std::string backup_relative(const std::string& relative) { return relative + ".bak"; }

private:
    ContentFiles& files_;
    Limits limits_;
    const ComponentRegistry* registry_;
    CompileHook compile_;
    Status check_target(const ContentPath& path) const;
    Result<EditOutcome> write(const ContentPath& path, const Bytes& previous, Bytes next, ChangeOrigin origin,
                              bool restore_on_failure, Operation& operation);
};

} // namespace smoothie_control::platform
