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

struct ScreenOverrideRead {
    std::optional<Bytes> source;
    bool stale = false;
    std::optional<Bytes> stale_record;
};

struct CapturedScreenEdit {
    Bytes base;
    ScreenOverrideRead effective_override;
    std::map<std::string,std::string> arguments;
};

struct ScreenEditPreview {
    Bytes pack;
    std::vector<std::pair<ContentPath, Bytes>> dependencies;
    Bytes baseline_pack;
};

class ContentEditService {
public:
    // Compiles a just-written source; empty until the device compiler exists.
    using CompileHook = std::function<Status(const ContentPath&, Operation&)>;
    ContentEditService(ContentFiles& files, Limits limits, const ComponentRegistry* registry, CompileHook compile = {})
        : files_(files), limits_(limits), registry_(registry), compile_(std::move(compile)) {}

    /** Plan Task 6.5: runs customize_screen_yaml elsewhere (the screen compiler module when Wasm is active). */
    using CustomizeHook = std::function<Result<ScreenCustomizationResult>(const Bytes& base, const Bytes& current,
                                                                          const ScreenCustomization&, const Limits&)>;
    void set_customizer(CustomizeHook hook) { customize_ = std::move(hook); }
    // Applies one customization (increment/reorder) to the YAML at path, origin editor.
    Result<EditOutcome> customize(const ContentPath& path, const ScreenCustomization& customization, Operation& operation);
    // A worker may transform the screen while the user is editing the file.
    // Publish only against the exact bytes that the worker received.
    Result<EditOutcome> publish_customization(const ContentPath& path, const Bytes& previous, Bytes next,
                                              Operation& operation);
    // Replaces a YAML source. When restore_on_failure is set and compilation fails, the backup is
    // written back and the compile failure is returned.
    Result<EditOutcome> replace_source(const ContentPath& path, Bytes yaml, ChangeOrigin origin, bool restore_on_failure,
                                       Operation& operation);
    /** Publish already-admitted base source. The caller supplies a fresh opaque edit ID. */
    Status publish_base(const ContentPath& path, const Bytes& previous, const Bytes& candidate,
                        std::string_view edit_id, std::vector<ContentWriteExpectation> dependencies, Operation& operation);
    /** Restore the previous revision using the durable record for this edit. */
    Status undo_base(const ContentPath& path, std::string_view edit_id, Operation& operation);
    /** Resolve local source and check it against the revision of the originating screen. */
    Result<CapturedScreenEdit> capture(const ContentPath& path, const OpenScreenAiEditor& origin);
    /** Admit and compile a candidate with local dependency snapshots and no writes. */
    Result<ScreenEditPreview> preview(const ContentPath& path, const Bytes& original, const Bytes& candidate,
                                      const Viewport& viewport, const Operation& operation, bool include_baseline = false);
    /** Resolve an override against the base bytes captured by the screen loader. */
    Result<ScreenOverrideRead> read_override(const ContentPath& path, const Bytes& base,
                                             const std::map<std::string,std::string>& arguments,
                                             bool capture_stale_record = false);
    /** Publish admitted source for a tuple that has no stored override yet. */
    Status create_override(const ContentPath& path, const Bytes& base, const Bytes& candidate,
                           const std::map<std::string,std::string>& arguments,
                           std::vector<ContentWriteExpectation> dependencies, Operation& operation);
    /** Swap a current override using the exact source captured at review. Also used for undo. */
    Status replace_override(const ContentPath& path, const Bytes& base, const Bytes& previous,
                            const Bytes& candidate, const std::map<std::string,std::string>& arguments,
                            std::vector<ContentWriteExpectation> dependencies, Operation& operation);
    /** Replace a captured stale record, or restore that exact record during Undo. */
    Status swap_stale_override(const ContentPath& path, const Bytes& base, const Bytes& stale_record, const Bytes& candidate,
        const std::map<std::string,std::string>& arguments, bool undo,
        std::vector<ContentWriteExpectation> dependencies, Operation& operation);
    /** Undo a first override only when the published source and its base still match. */
    Status undo_created_override(const ContentPath& path, const Bytes& base, const Bytes& published,
                                 const std::map<std::string,std::string>& arguments, Operation& operation);

    static std::string backup_relative(const std::string& relative) { return relative + ".bak"; }

private:
    ContentFiles& files_;
    Limits limits_;
    const ComponentRegistry* registry_;
    CompileHook compile_;
    CustomizeHook customize_;
    Status check_target(const ContentPath& path) const;
    Result<ContentPath> base_undo_path(const ContentPath& path, std::string_view edit_id) const;
    Result<std::optional<ScreenParameterIdentity>> override_identity(const ContentPath& path, const Bytes& base,
        const std::map<std::string,std::string>& arguments) const;
    Result<std::pair<ContentPath,Bytes>> prepare_override(const ContentPath& path, const Bytes& base,
        const Bytes& candidate, const std::map<std::string,std::string>& arguments) const;
    Result<EditOutcome> write(const ContentPath& path, const Bytes& previous, Bytes next, ChangeOrigin origin,
                              bool restore_on_failure, Operation& operation);
};

} // namespace smoothie_control::platform
