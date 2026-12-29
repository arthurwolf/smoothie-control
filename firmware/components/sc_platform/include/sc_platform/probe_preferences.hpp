#pragma once
#include <smoothie_control/contracts.hpp>
#include <memory>

namespace smoothie_control::platform {
// Scheduler-owned state. A worker captures its document and revision,
// never the selection that happens to be visible when it returns.
class ProbePreferences {
public:
    struct Document {
        std::string owner,status="Session only";
        JsonValue::Object values;
        uint64_t revision=0,due=0;
        bool loaded=false,busy=false,retry=false;
        bool pending() const {return loaded&&(busy||retry||due);}
        bool ready(uint64_t now) const {
            return !owner.empty()&&!busy&&!retry&&(!loaded||(due&&due<=now));
        }
    };
    using Handle=std::shared_ptr<Document>;
    const Handle& selected() const {return visible_;}
    bool select(const std::string& owner){
        if(visible_->owner==owner)return false;
        if(visible_->pending())waiting_[visible_->owner]=visible_;
        auto old=waiting_.find(owner);
        if(old!=waiting_.end()){
            visible_=std::move(old->second);
            waiting_.erase(old);
        }else{
            visible_=std::make_shared<Document>();
            visible_->owner=owner;
            if(!owner.empty())visible_->status="Loading preferences";
        }
        return true;
    }
    // Reserve room before accepting the first edit for another owner.
    // Never evict unsaved preferences to make space.
    bool accepts_edit() const {return visible_->pending()||waiting_.size()<8;}
    Handle next(uint64_t now){
        for(auto it=waiting_.begin();it!=waiting_.end();){
            if(!it->second->pending()){it=waiting_.erase(it);continue;}
            if(it->second->ready(now))return it->second;
            ++it;
        }
        return visible_->ready(now)?visible_:Handle{};
    }
private:
    Handle visible_=std::make_shared<Document>();
    std::map<std::string,Handle> waiting_;
};
}
