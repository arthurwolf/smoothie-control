#include "sc_platform/screen_edit.hpp"

namespace smoothie_control::platform {
namespace {
bool ends_with(const std::string& text, std::string_view suffix) {
    return text.size() >= suffix.size() && text.compare(text.size() - suffix.size(), suffix.size(), suffix) == 0;
}
template <class T> Result<T> fail(const Status& status) { return Result<T>::failure(sc_error(status.code, status.message)); }
template <class T> Result<T> fail(std::string code, std::string message) {
    return Result<T>::failure(sc_error(std::move(code), std::move(message)));
}
}  // namespace

Status ContentEditService::check_target(const ContentPath& path) const {
    if (path.root == ContentRoot::builtin) return Status::failure("edit_unavailable", "Built-in screens are read-only");
    if (auto valid = check_content_relative(path.relative); !valid.ok()) return valid;
    const std::string_view src = content_layout::kSourcePrefix;
    if (path.relative.compare(0, src.size(), src) != 0)
        return Status::failure("edit_unavailable", "Only screens under data/screens/src/ can be edited");
    if (!ends_with(path.relative, ".yaml") && !ends_with(path.relative, ".yml"))
        return Status::failure("edit_unavailable", "Only YAML screens can be edited");
    if (ends_with(path.relative, "/package.yaml") || ends_with(path.relative, "/interface.yaml"))
        return Status::failure("edit_invalid", "Customize a screen rather than the interface metadata");
    return {};
}

Result<EditOutcome> ContentEditService::write(const ContentPath& path, const Bytes& previous, Bytes next, ChangeOrigin origin,
                                              bool restore_on_failure, Operation& operation) {
    if (operation.cancelled() || operation.expired()) return fail<EditOutcome>("cancelled", "Screen edit was cancelled before writing");
    // Backup first: if power fails between the two writes, the source is still the old one.
    const ContentPath backup{path.root, backup_relative(path.relative)};
    auto status = files_.write_atomic(backup, previous, origin);
    if (!status.ok()) return fail<EditOutcome>(status);
    status = files_.write_atomic(path, next, origin);
    if (!status.ok()) return fail<EditOutcome>(status);
    EditOutcome outcome;
    outcome.changed = true;
    outcome.bytes = std::move(next);
    if (compile_) {
        outcome.compile = compile_(path, operation);
        if (!outcome.compile->ok() && restore_on_failure) {
            const auto compile_error = *outcome.compile;
            status = files_.write_atomic(path, previous, origin);
            if (!status.ok()) return fail<EditOutcome>(status);
            return fail<EditOutcome>(compile_error);
        }
    }
    return Result<EditOutcome>::success(std::move(outcome));
}

Result<EditOutcome> ContentEditService::customize(const ContentPath& path, const ScreenCustomization& customization, Operation& operation) {
    if (operation.cancelled() || operation.expired()) return fail<EditOutcome>("cancelled", "Screen edit was cancelled before it started");
    if (auto status = check_target(path); !status.ok()) return fail<EditOutcome>(status);
    Bytes original;
    auto status = files_.read(path, limits_.max_asset_bytes, original);
    if (!status.ok()) return fail<EditOutcome>(status);
    // No revisions: the file on disk is both the base and the current document.
    auto transformed = customize_screen_yaml(original, original, customization, limits_, registry_);
    if (!transformed.ok) return Result<EditOutcome>::failure(transformed.error);
    if (!transformed.value.changed) {
        EditOutcome unchanged;
        unchanged.bytes = std::move(original);
        return Result<EditOutcome>::success(std::move(unchanged));
    }
    return write(path, original, std::move(transformed.value.bytes), ChangeOrigin::editor, false, operation);
}

Result<EditOutcome> ContentEditService::replace_source(const ContentPath& path, Bytes yaml, ChangeOrigin origin, bool restore_on_failure,
                                                       Operation& operation) {
    if (auto status = check_target(path); !status.ok()) return fail<EditOutcome>(status);
    if (yaml.size() > limits_.max_asset_bytes) return fail<EditOutcome>("limit_exceeded", "Screen source exceeds the asset limit");
    Bytes original;
    auto status = files_.read(path, limits_.max_asset_bytes, original);
    if (!status.ok()) return fail<EditOutcome>(status);
    if (original == yaml) {
        EditOutcome unchanged;
        unchanged.bytes = std::move(original);
        return Result<EditOutcome>::success(std::move(unchanged));
    }
    return write(path, original, std::move(yaml), origin, restore_on_failure, operation);
}

} // namespace smoothie_control::platform
