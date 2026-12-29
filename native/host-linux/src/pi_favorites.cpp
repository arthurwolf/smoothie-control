#include "pi_favorites.hpp"
#include "pi_screen_check.hpp"
#include "components.hpp"
#include "internal.hpp"
#include "sc_platform/interface_catalogue.hpp"
#include <thread>

namespace smoothie_control::linux_host {
namespace {
platform::PreferenceTargetCatalogue destinations(const std::string& root, const std::string& id,
                                                  const ScreenSourceManifest& manifest) {
    platform::PreferenceTargetCatalogue result;
    PiRecordDirectory directory(root);
    const auto parsed = platform::parse_interface_id(id);
    if (!parsed || parsed->first != platform::ContentRoot::sd) return result;
    const std::string base = "data/screens/src/";
    const auto local = base + parsed->second + "/";
    for (bool shared : {false, true}) {
        const auto prefix = shared ? base + "shared/" : local;
        for (const auto& [source, digest] : manifest.entries()) {
            if (result.full()) return result;
            if (source.compare(0, prefix.size(), prefix) != 0) continue;
            const auto path = source.substr(shared ? base.size() : local.size());
            const auto where = platform::interface_content_path(id, path);
            if (!where || where->relative != source) continue;
            auto bytes = checked_screen_source(directory.fd(), source, digest);
            if (bytes) result.add(path, *bytes, Limits{}, &generated_component_registry());
        }
    }
    return result;
}
}

void PiFavorites::load(const std::string& directory, const std::string& interface) {
    *this = PiFavorites{};
    interface_ = interface;
    record_ = PiSettingsRecord(16384, "favorites-" + detail::sha256(Bytes(interface.begin(), interface.end())) + ".json");
    status_ = "Favorites unavailable";
    if (!record_.load(directory)) return;
    if (record_.bytes()) {
        const auto& data = *record_.bytes();
        const auto parsed = detail::parse_json_text(std::string(data.begin(), data.end()));
        if (!parsed.ok) return;
        auto decoded = decode_favorite_configuration(parsed.value);
        if (!decoded.ok) return;
        saved_ = std::move(decoded.value);
    }
    available_ = true;
    status_ = saved_.entries.empty() ? "No favorites yet" : "Saved";
}

bool PiFavorites::poll(const std::string& root, const ScreenSourceManifest& sources, bool editing) {
    if (!available_ || catalogue_) return false;
    if (!pending_.valid()) {
        if (!editing) return false;
        try {
            std::packaged_task<Catalogue()> scan([root, id = interface_, sources] {
                return destinations(root, id, sources);
            });
            auto future = scan.get_future();
            std::thread(std::move(scan)).detach();
            pending_ = std::move(future);
            return true;
        } catch (...) {
            available_ = false;
            status_ = "Cannot read destinations";
            return true;
        }
    }
    if (pending_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return false;
    try {
        catalogue_ = pending_.get();
    } catch (...) {
        available_ = false;
        status_ = "Cannot read destinations";
    }
    return true;
}

JsonValue PiFavorites::view() const {
    auto view = editor_.view(saved_);
    JsonValue::Object fields;
    if (view.ok) fields = std::get<JsonValue::Object>(std::move(view.value.data));
    fields["available"] = available_;
    fields["busy"] = pending_.valid();
    fields["status"] = status_;
    fields["destinations"] = catalogue_ ? catalogue_->screens() : JsonValue::Array{};
    fields["macros"] = catalogue_ ? catalogue_->macros() : JsonValue::Array{};
    fields["targets_status"] = !catalogue_ ? "Loading destinations" :
        catalogue_->full() ? "Destination list full" : "Verified destinations";
    return fields;
}

platform::Status PiFavorites::write(const std::string& directory, const SettingWrite& write) {
    const auto fail = [&](const std::string& message) {
        status_ = message;
        return platform::Status::failure("favorites_invalid", message);
    };
    if (!available_ || !catalogue_ || write.key.compare(0, 10, "favorites.") != 0)
        return fail("Favorites unavailable");
    const auto field = write.key.substr(10);
    const auto* text = std::get_if<std::string>(&write.value.data);
    const auto* confirmed = std::get_if<bool>(&write.value.data);
    if (field == "add" || field == "select") {
        if (field == "add" && (!confirmed || !*confirmed)) return fail("Add requires confirmation");
        if (field == "select" && !text) return fail("Choose a favorite");
        const auto result = field == "add" ? editor_.add(saved_) : editor_.select(saved_, *text);
        if (!result.ok()) return fail(result.message);
        status_ = field == "add" ? "Choose a destination" : "Editing favorite";
        return {};
    }
    auto editor = editor_;
    Result<FavoriteConfiguration> candidate;
    const bool structural = field == "remove" || field == "up" || field == "down";
    if (structural) {
        if (!confirmed || !*confirmed) return fail("Confirm this change");
        candidate = field == "remove" ? editor.remove(saved_) : editor.move(saved_, field == "up" ? -1 : 1);
        if (!candidate.ok) return fail(candidate.error.message);
    } else {
        const auto changed = editor.field(field, write.value);
        if (!changed.ok()) return fail(changed.message);
        candidate = editor.candidate(saved_);
        if (!candidate.ok) {
            editor_ = std::move(editor);
            status_ = "Incomplete favorite · not saved";
            return {};
        }
        for (const auto& entry : candidate.value.entries) {
            const auto prior = std::find_if(saved_.entries.begin(), saved_.entries.end(),
                [&](const auto& other) { return entry.id == other.id; });
            if (prior != saved_.entries.end() && encode_gesture_action(prior->action) == encode_gesture_action(entry.action))
                continue;
            const auto& action = entry.action;
            if (action.kind == GestureAction::Kind::open_screen && catalogue_->contains_screen(action.path)) continue;
            if (action.kind == GestureAction::Kind::run_macro && catalogue_->contains_macro(action.macro_id)) continue;
            return fail("Choose a listed destination");
        }
        if (!editor.accept_staged(candidate.value).ok()) return fail("Favorite changed");
    }
    const auto encoded = encode_favorite_configuration(candidate.value);
    if (!encoded.ok) return fail(encoded.error.message);
    const auto saved = record_.save(directory, std::string(encoded.value.begin(), encoded.value.end()));
    if (saved != Publication::durable) {
        if (saved == Publication::uncertain) available_ = false;
        return fail(saved == Publication::uncertain ? "Save uncertain · reload favorites" : "Favorite not saved · check storage or reload");
    }
    saved_ = std::move(candidate.value);
    editor_ = std::move(editor);
    status_ = "Saved";
    return {};
}

} // namespace smoothie_control::linux_host
