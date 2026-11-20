#pragma once
#include "screen_cache_delivery.hpp"
#include "screen_cache_pipeline.hpp"

namespace smoothie_control::platform {
// Intended integration creates this after mandatory source inspection and
// manifest checks. Generation belongs to the scheduler, never a worker pointer.
struct ScreenCacheContent {
    std::string revision;
    FileRecord declared;
    Bytes envelope;
    uint64_t runtime_generation=0;
};
struct ScreenCacheWrite {
    std::string revision;
    FileRecord declared;
    FileInfo verified;
    Bytes envelope;
    uint64_t runtime_generation=0;
};
// Worker phase. Optional buffers never replace or modify verified source.
inline Bytes read_screen_cache_hint(const ScreenCachePipeline* pipeline,const std::string& revision,
                                    const FileRecord& declared,const FileInfo& verified) {
    OptionalAllocationScope scope;
    if(!scope||!pipeline)return {};
    try {
        Bytes envelope;
        if(!pipeline->load(revision,declared,verified,envelope)||scope.failed())return {};
        return envelope;
    } catch (...) {return {};}
}
inline bool publish_screen_cache_hint(const ScreenCachePipeline* pipeline,const ScreenCacheWrite& write,
                                      uint64_t current_generation) {
    if(!pipeline||current_generation!=write.runtime_generation)return false;
    OptionalAllocationScope scope;
    return scope&&pipeline->publish(write.revision,write.declared,write.verified,write.envelope)&&!scope.failed();
}
// Scheduler phase intended for Application integration; exercised by the real
// Runtime/filesystem test. Application wiring is not enabled.
// A stale completion belongs to a retired runtime and must not deliver source.
// Matching source always dispatches outside every optional allocation scope.
template<class CurrentRuntime,class Dispatch,class Submit>
void deliver_screen_cache_content(ScreenCacheContent& content,const Bytes& source,
                                  const std::string& engine,CurrentRuntime&& current_runtime,
                                  Dispatch&& dispatch,Submit&& submit) {
    if(current_runtime().second!=content.runtime_generation)return;
    deliver_cached_screen(current_runtime,content.revision,content.declared.path,source,engine,content.envelope,
        [&]{
            // Import has either retained its bounded compiled form or missed.
            // Release the transport envelope before mandatory source decoding.
            Bytes{}.swap(content.envelope);
            dispatch();
        },[&](Bytes envelope){
            std::optional<ScreenCacheWrite> write;
            {
                OptionalAllocationScope scope;
                if(!scope)return;
                try {
                    FileInfo verified;
                    verified.path=content.declared.path;verified.bytes=source.size();
                    verified.sha256=content.declared.sha256;verified.document=source;
                    write.emplace(ScreenCacheWrite{content.revision,content.declared,std::move(verified),
                                                    std::move(envelope),content.runtime_generation});
                    if(scope.failed())write.reset();
                } catch (...) {return;}
            }
            if(write)submit(std::move(*write));
        });
}
}
