#include "sc_platform/preference_targets.hpp"
namespace smoothie_control::platform {
Status PreferenceTargetCatalogue::add(const std::string& path,const Bytes& bytes,const Limits& limits,const ComponentRegistry* registry){
    const auto normalized=normalize_content_path(path);
    if(!normalized.ok||normalized.value!=path||paths_.count(path))
        return Status::failure("invalid_content","Destination path must be unique and canonical");
    if(screens_.size()>=256)return Status::failure("limit_exceeded","Destination catalogue is full");
    const auto decoded=decode_screen(bytes,limits,path,registry);
    if(!decoded.ok)return Status::failure(decoded.error.code,decoded.error.message);
    const auto& screen=decoded.value;
    const auto title=screen.title.value_or(screen.id);
    paths_.insert(path);
    screens_.emplace_back(JsonValue::Object{{"key",path},{"text",title+" — "+path}});
    // Macro IDs remain contextual: offering an ID never grants permission to
    // execute another screen's macro. Runtime revalidates the current origin.
    for(const auto& row:describe_gesture_macros(screen,limits)){
        const auto& fields=std::get<JsonValue::Object>(row.data);
        const auto& id=std::get<std::string>(fields.at("key").data);
        if(macro_ids_.size()<128&&macro_ids_.insert(id).second)macros_.push_back(row);
    }
    return {};
}
}
