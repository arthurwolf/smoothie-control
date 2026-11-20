#pragma once

#include "sc_platform/base.hpp"
#include <utility>

namespace smoothie_control::platform {
// Scheduler-thread handoff only. The caller must have verified the source and
// authenticated the optional envelope on the storage worker. Dispatch always
// receives the authoritative source; the cache is only a preparation hint.
// current_runtime returns a pointer plus a generation changed on every runtime
// replacement, preventing reuse after replacement even at the same address.
template <typename CurrentRuntime, typename Dispatch, typename Publish>
void deliver_cached_screen(CurrentRuntime&& current_runtime, const std::string& revision,
                           const smoothie_control::ContentPath& path, const Bytes& source,
                           const std::string& engine, const Bytes& envelope,
                           Dispatch&& dispatch, Publish&& publish) {
    bool imported = false, cache_fault = false, cache_allowed = false;
    const auto owner = current_runtime();
    if(owner.first){
        OptionalAllocationScope scope;
        cache_allowed=bool(scope);
        if(scope){
            try {if(!envelope.empty())imported=owner.first->import_persistent_screen(revision,path,source,engine,envelope);}
            catch (...){cache_fault=true;}
            cache_fault=cache_fault||scope.failed();
        }
    }
    dispatch();
    if (imported || cache_fault || !cache_allowed || current_runtime() != owner) return;
    std::optional<Bytes> result;
    {
        OptionalAllocationScope scope;
        if(!scope)return;
        try { result = owner.first->export_persistent_screen(revision, path, source, engine); }
        catch (...) { return; }
        if(scope.failed())return;
    }
    try {
        if (result) publish(std::move(*result));
    } catch (...) {
        // Publication is best-effort and never changes authoritative source data.
    }
}
}
