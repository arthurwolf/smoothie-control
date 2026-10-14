#pragma once
#include "storage.hpp"
#include <smoothie_control/core.hpp>
namespace smoothie_control::platform {
class ContentImport {
    RevisionStore& store_;Limits limits_;
    std::optional<RequestKey> key_;std::string revision_,source_identity_;
    uint64_t expected_=0,written_=0;std::map<ContentPath,uint64_t> offsets_;
    std::map<ContentPath,bool> completed_;
    bool sealed_=false;
public:
    ContentImport(RevisionStore& s,Limits limits):store_(s),limits_(limits){}
    Status begin(RequestKey,std::string revision,uint64_t bytes,std::string source,bool authorized);
    Status chunk(RequestKey,const ContentPath&,uint64_t offset,const uint8_t*,size_t,bool last);
    Result<PackageBegin> finish(RequestKey,std::optional<std::string> previous);
    void abort(RequestKey);
    const std::string& source_identity()const{return source_identity_;}
};
}
