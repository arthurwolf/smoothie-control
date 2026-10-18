#pragma once
#include "storage.hpp"
namespace smoothie_control::platform {
// A successful validation receipt applies only to immutable flash bytes in the
// exact executable that performed it. SD revisions never qualify for this path.
class DemoValidationCache {
    Settings& settings_;
    Bytes identity_;
public:
    DemoValidationCache(Settings& settings,const std::string& revision,
                        const std::string& manifest_digest,const Bytes& executable_digest)
        :settings_(settings) {
        if(revision.empty()||manifest_digest.size()!=64||
           manifest_digest.find_first_not_of("0123456789abcdef")!=std::string::npos||
           executable_digest.size()!=32||
           std::all_of(executable_digest.begin(),executable_digest.end(),[](uint8_t b){return b==0;}))return;
        const std::string version="sc-demo-validation-v1\n";
        identity_.insert(identity_.end(),version.begin(),version.end());
        identity_.insert(identity_.end(),executable_digest.begin(),executable_digest.end());
        identity_.insert(identity_.end(),manifest_digest.begin(),manifest_digest.end());
        identity_.insert(identity_.end(),revision.begin(),revision.end());
    }
    bool valid() {
        if(identity_.empty())return false;
        Bytes stored;
        return settings_.read("demo_validated",stored).ok()&&stored==identity_;
    }
    Status remember() {
        if(identity_.empty())return {"validation_cache_unavailable","Exact immutable identity required"};
        return settings_.write("demo_validated",identity_);
    }
};
}
