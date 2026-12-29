#include "pi_gestures.hpp"
#include "components.hpp"
#include "internal.hpp"
#include <sstream>

namespace smoothie_control::linux_host {

void PiGestures::load(const std::string& directory, const std::string& id) {
    const bool present = keyboard_;
    *this = PiGestures{};
    keyboard_ = present;
    record_ = PiSettingsRecord(16384, "gestures-" + detail::sha256(Bytes(id.begin(), id.end())) + ".json");
    if (!record_.load(directory)) return;
    if (record_.bytes()) {
        const auto& bytes = *record_.bytes();
        const auto parsed = detail::parse_json_text(std::string(bytes.begin(), bytes.end()));
        if (!parsed.ok) return;
        auto config = decode_gesture_configuration(parsed.value);
        if (!config.ok) return;
        saved_ = std::move(config.value);
    } else saved_.bindings = default_gesture_bindings(true);
    available_ = presses_.configure(saved_.timing);
    if (available_) status_ = "Ready";
}

void PiGestures::keyboard(bool present) {
    if (keyboard_ == present) return;
    cancel();
    keyboard_ = present;
    changed_ = true;
}

void PiGestures::cancel() {
    presses_.cancel();
    screen_.reset();
    if (testing_) {
        testing_ = false;
        status_ = "Test cancelled";
        changed_ = true;
    }
}

std::optional<GestureAction> PiGestures::input(U32 screen, double now, std::optional<ButtonTransition> edge) {
    if (!available_ || !keyboard_ || !screen) { cancel(); return {}; }
    if (screen_ && *screen_ != screen) cancel();
    screen_ = screen;
    if (testing_ && now >= test_end_) { cancel(); return {}; }
    auto events = edge ? presses_.feed(*edge) : presses_.tick(now);
    for (const auto& press : events) {
        if (testing_) {
            cancel();
            status_ = "Detected " + gesture_binding_key(press.button, press.gesture);
            return {};
        }
        const auto button = saved_.bindings.find(press.button);
        if (button == saved_.bindings.end()) continue;
        auto binding = button->second.find(press.gesture);
        if (binding == button->second.end()) continue;
        cancel();
        return binding->second;
    }
    return {};
}

JsonValue PiGestures::view(const Targets* targets) const {
    auto state = editor_.view(saved_);
    if (!state.ok) return JsonValue::Object{{"available", false}};
    auto& fields = std::get<JsonValue::Object>(state.value.data);
    fields["available"] = available_ && keyboard_;
    fields["profile_label"] = "Keyboard · F2 Enter · F3 Back";
    fields["busy"] = testing_;
    fields["status"] = available_ && !keyboard_ ? "Connect one keyboard with F2 and F3" : status_;
    fields["destinations"] = targets ? targets->screens() : JsonValue::Array{};
    fields["macros"] = targets ? targets->macros() : JsonValue::Array{};
    fields["targets_status"] = !targets ? "Loading destinations" :
        targets->full() ? "Destination list full" : "Verified destinations";
    auto& parameters = std::get<JsonValue::Object>(fields.at("action_parameters").data);
    if (auto it = parameters.find("values"); it != parameters.end()) {
        if (auto values = std::get_if<JsonValue::Array>(&it->second.data)) {
            std::ostringstream result;
            result << '[';
            for (const auto& value : *values) {
                if (&value != &values->front()) result << ", ";
                result << std::get<double>(value.data);
            }
            fields["brightness_values"] = result.str() + "]";
        }
    }
    return std::move(state.value);
}

platform::Status PiGestures::write(const std::string& directory, const SettingWrite& write,
                                   const Targets* targets, double now) {
    auto fail = [&](const std::string& reason) {
        status_ = reason;
        return platform::Status::failure("gesture_settings_invalid", reason);
    };
    if (!available_ || !keyboard_ || testing_ || write.key.compare(0, 9, "gestures.") != 0)
        return fail("Special presses unavailable");
    auto field = write.key.substr(9);
    auto text = std::get_if<std::string>(&write.value.data);
    if (field == "slot") {
        if (!text || text->find('-') == std::string::npos) return fail("Choose a button and press");
        const auto split = text->find('-');
        auto selected = editor_.select(text->substr(0, split), text->substr(split+1));
        if (!selected.ok()) return fail(selected.message);
        status_ = "Ready";
        return {};
    }
    if (field == "test") {
        if (write.value != JsonValue(true)) return fail("Confirm the test");
        cancel();
        testing_ = true;
        test_end_ = now + 15000;
        status_ = "Press F2 or F3 within 15 seconds";
        return {};
    }
    auto editor = editor_;
    Result<GestureConfiguration> candidate;
    if (field == "action" || field.compare(0, 10, "parameter.") == 0) {
        auto value = write.value;
        if (field == "parameter.values" && text) {
            if (text->size() > 512) return fail("Preset list too long");
            auto parsed = detail::parse_json_text(*text);
            if (!parsed.ok) return fail("Enter a list of brightness values");
            value = std::move(parsed.value);
        }
        auto staged = field == "action" ? editor.choose_action(saved_, text ? *text : "") :
            editor.action_parameter(saved_, field.substr(10), value);
        if (!staged.ok()) return fail(staged.message);
        candidate = editor.action_candidate(saved_);
        if (!candidate.ok) {
            editor_ = std::move(editor);
            status_ = "Incomplete action · not saved";
            return {};
        }
        const auto& action = candidate.value.bindings.at(editor.button()).at(editor.gesture());
        if (action.kind == GestureAction::Kind::open_screen && (!targets || !targets->contains_screen(action.path)))
            return fail("Choose a listed screen");
        if (action.kind == GestureAction::Kind::run_macro && (!targets || !targets->contains_macro(action.macro_id)))
            return fail("Choose a listed macro");
    } else {
        candidate = editor.edit(saved_, field, write.value);
        if (!candidate.ok) return fail(candidate.error.message);
        if (field == "defaults") editor = Editor(true, {{PressButton::enter, ""}, {PressButton::back, ""}});
    }
    auto encoded = encode_gesture_configuration(candidate.value);
    if (!encoded.ok) return fail(encoded.error.message);
    auto result = record_.save(directory, std::string(encoded.value.begin(), encoded.value.end()));
    if (result != Publication::durable) {
        if (result == Publication::uncertain) available_ = false;
        return fail("Save failed · reload settings");
    }
    cancel();
    saved_ = std::move(candidate.value);
    editor_ = std::move(editor);
    presses_.configure(saved_.timing);
    status_ = "Saved";
    return {};
}
} // namespace smoothie_control::linux_host
