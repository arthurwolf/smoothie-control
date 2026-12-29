#include "sc_platform/preference_targets.hpp"

namespace smoothie_control::platform {

Status PreferenceTargetCatalogue::Batch::add(const std::string& path, const Bytes& bytes,
                                             const Limits& limits, const ComponentRegistry* registry) {
    const auto normalized = normalize_content_path(path);
    if (!normalized.ok || normalized.value != path)
        return Status::failure("invalid_content", "Destination path must be canonical");
    if (choices_.size() >= kScreenLimit)
        return Status::failure("limit_exceeded", "Destination batch is full");
    const auto decoded = decode_screen(bytes, limits, path, registry);
    if (!decoded.ok) return Status::failure(decoded.error.code, decoded.error.message);
    const auto& screen = decoded.value;
    const auto& title = screen.title ? *screen.title : screen.id;
    choices_.push_back({path, JsonValue::Object{{"key", path}, {"text", title + " — " + path}},
                        describe_gesture_macros(screen, limits)});
    return {};
}

bool PreferenceTargetCatalogue::append(Batch&& batch) {
    const auto before = screens_.size();
    for (auto& choice : batch.choices_) {
        if (full()) break;
        if (!paths_.insert(std::move(choice.path)).second) continue;
        screens_.push_back(std::move(choice.row));
        // A listed macro remains contextual. The runtime validates the
        // origin before executing it.
        for (auto& row : choice.macros) {
            if (macro_ids_.size() == kMacroLimit) break;
            const auto& fields = std::get<JsonValue::Object>(row.data);
            const auto& id = std::get<std::string>(fields.at("key").data);
            if (macro_ids_.insert(id).second) macros_.push_back(std::move(row));
        }
    }
    batch.choices_.clear();
    return screens_.size() != before;
}

Status PreferenceTargetCatalogue::add(const std::string& path, const Bytes& bytes,
                                      const Limits& limits, const ComponentRegistry* registry) {
    if (contains_screen(path)) return Status::failure("invalid_content", "Destination path must be unique");
    if (full()) return Status::failure("limit_exceeded", "Destination catalogue is full");
    Batch batch;
    auto status = batch.add(path, bytes, limits, registry);
    if (status.ok()) append(std::move(batch));
    return status;
}
}
