#pragma once
#include "storage.hpp"
#include "favorite_editor.hpp"
#include "gesture_editor.hpp"
#include <smoothie_control/core.hpp>
namespace smoothie_control::platform {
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
