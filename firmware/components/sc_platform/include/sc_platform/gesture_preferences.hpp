#pragma once
#include "storage.hpp"
#include <smoothie_control/core.hpp>
namespace smoothie_control::platform {
/** Inert favorite drafts; callers persist only a validated candidate. */
class FavoritePreferenceEditor {
    std::optional<FavoriteEntry> draft_;
    std::optional<Bytes> staged_entry_;
    bool adding_=false;
public:
    Status add(const FavoriteConfiguration&);
    Status select(const FavoriteConfiguration&,const std::string& id);
    Status field(const std::string&,const JsonValue&);
    Result<FavoriteConfiguration> candidate(const FavoriteConfiguration&) const;
    /** Advance coalescing identity only after the host accepts and stages it. */
    Status accept_staged(const FavoriteConfiguration&);
    Result<FavoriteConfiguration> move(const FavoriteConfiguration&,int delta) const;
    Result<FavoriteConfiguration> remove(const FavoriteConfiguration&);
    Result<JsonValue> view(const FavoriteConfiguration&) const;
};
/** Scheduler-owned selection and pure validated edits. Persistence remains in
 * GesturePreferences; a rejected draft never changes the active input profile. */
class GesturePreferenceEditor {
    bool has_back_;
    std::optional<std::map<PressButton,std::string>> buttons_;
    std::string unavailable_reason() const;
    PressButton button_=PressButton::enter;
    PressGesture gesture_=PressGesture::long_press;
    // An incomplete action is an inert UI draft, never a persisted configuration.
    std::optional<JsonValue::Object> action_draft_;
    GestureAction selected_action(const GestureConfiguration&) const;
public:
    explicit GesturePreferenceEditor(bool has_back):has_back_(has_back){}
    GesturePreferenceEditor(bool has_back,std::map<PressButton,std::string> buttons);
    Status select(const std::string& button,const std::string& gesture);
    Result<GestureConfiguration> edit(const GestureConfiguration&,const std::string& field,const JsonValue&) const;
    /** Authoritative, inert fields consumed by the authored device settings screen. */
    Result<JsonValue> view(const GestureConfiguration&) const;
    Status choose_action(const GestureConfiguration&,const std::string& kind);
    Status action_parameter(const GestureConfiguration&,const std::string& field,const JsonValue&);
    Result<GestureConfiguration> action_candidate(const GestureConfiguration&) const;
    PressButton button() const{return button_;}
    PressGesture gesture() const{return gesture_;}
};
/** Scheduler-owned, bounded save transaction. Storage receives an immutable
 * request; only its matching successful completion publishes a new profile. */
template<class Configuration,Result<Bytes> (*Encode)(const Configuration&)>
class ValidatedPreferenceSave {
public:
    struct Request {uint64_t generation;Configuration configuration;};
private:
    Configuration active_;
    std::optional<Configuration> draft_;
    std::optional<Request> committing_;
    uint64_t generation_=0,due_=0;
public:
    explicit ValidatedPreferenceSave(Configuration active):active_(std::move(active)){}
    Status stage(const Configuration& candidate,uint64_t now,uint64_t debounce_ms){
        if(busy())return Status::failure("preferences_busy","A preference save is already committing");
        const auto valid=Encode(candidate);
        if(!valid.ok)return Status::failure(valid.error.code,valid.error.message);
        draft_=candidate;due_=now+debounce_ms;return {};
    }
    std::optional<Request> begin(uint64_t now){
        if(busy()||!draft_||now<due_)return {};
        committing_=Request{++generation_,std::move(*draft_)};draft_.reset();return committing_;
    }
    bool finish(uint64_t generation,const Status& status){
        if(!committing_||committing_->generation!=generation)return false;
        if(status.ok())active_=std::move(committing_->configuration);
        committing_.reset();return status.ok();
    }
    bool busy()const{return committing_.has_value();}
    bool pending()const{return draft_.has_value();}
    const Configuration& active()const{return active_;}
    const Configuration& displayed()const{return draft_?*draft_:committing_?committing_->configuration:active_;}
};
using GesturePreferenceSave=ValidatedPreferenceSave<GestureConfiguration,encode_gesture_configuration>;
using FavoritePreferenceSave=ValidatedPreferenceSave<FavoriteConfiguration,encode_favorite_configuration>;
/** Per-scheme NVS records. Invalid and newer records require explicit recovery, never silent replacement. */
class GesturePreferences {
    Settings& settings_;
public:
    explicit GesturePreferences(Settings& settings):settings_(settings){}
    Status read(ControlScheme scheme,GestureConfiguration& out,bool has_back=true);
    /** Persist the validated JSON/YAML document used by the shared settings contract. */
    Status write(ControlScheme scheme,const Bytes& document);
    Status write(ControlScheme scheme,const GestureConfiguration& configuration);
    Status read_favorites(FavoriteConfiguration& out);
    Status write_favorites(const Bytes& document);
    Status write_favorites(const FavoriteConfiguration& configuration);
};
}
