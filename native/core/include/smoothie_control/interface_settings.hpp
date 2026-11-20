#pragma once
#include <smoothie_control/contracts.hpp>
#include <algorithm>
namespace smoothie_control {
inline constexpr const char* interface_selector_path="shared/device-v1/responsive/interfaces.yaml";
/** Human-readable SD installation metadata (`<folder>/interface.yaml`), independent of package admission. */
struct InterfaceMetadata {std::string schema_version="0.1",id,title,description;};
/** Decode bounded, inert metadata; `folder` must match the authored id. Failures use code interface_metadata_invalid. */
Result<InterfaceMetadata> decode_interface_metadata(const Bytes& bytes,const std::string& folder,const Limits& limits);
// Supported installation contract: a direct, unguarded button activation in
// every Settings geometry. Timers, lifecycle actions and hidden subtrees cannot
// satisfy an operator's persistent escape route to the interface selector.
inline bool interface_route_button(const NodeDefinition& node,const std::string& target) {
    if(node.visible_when||node.enabled_when||node.bindings.count("visible")||node.bindings.count("enabled"))return false;
    if(node.kind==PrimitiveKind::button){
        const auto event=node.events.find("activate");
        if(event!=node.events.end()&&event->second.size()==1){
            const auto& action=event->second.front();
            if(action.kind==Action::Kind::navigate&&!action.condition&&action.target==target)return true;
        }
    }
    return std::any_of(node.children.begin(),node.children.end(),[&](const NodeDefinition& child){return interface_route_button(child,target);});
}
inline bool valid_interface_route(const ScreenDefinition& screen,const std::string& target) {
    return interface_route_button(screen.root,target)&&std::all_of(screen.variants.begin(),screen.variants.end(),[&](const ScreenVariant& variant){return interface_route_button(variant.root,target);});
}
inline bool valid_interface_settings(const ScreenDefinition& screen) {
    return valid_interface_route(screen,interface_selector_path);
}
}
