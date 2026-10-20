#pragma once
#include "storage.hpp"
#include <algorithm>
#include <iterator>
namespace smoothie_control::platform {
// Screen identity is authored independently of its SD path (home vs home.yaml).
// The expected ID is decoded from the hash-pinned declared entry document.
inline bool matches_interface_home(const RuntimeSnapshot& snapshot,const std::string& revision,const std::string& entry_screen_id){
    return snapshot.package_revision==revision && snapshot.screen_id==entry_screen_id && snapshot.screen_instance_id.has_value();
}
// Preserve newest-first publication ordering; only a valid remembered installed
// interface may precede it. Other installations remain recovery fallbacks.
inline std::vector<Selection> order_recovery_candidates(std::vector<Selection> publications,
    const std::vector<InterfaceInfo>& discovered,const std::string& wanted) {
    std::vector<Selection> folders;
    for(const auto& item:discovered)folders.push_back({0,"interface-"+item.id,item.manifest_digest});
    std::vector<Selection> ordered;
    ordered.reserve(folders.size()+publications.size());
    const auto preferred=std::find_if(folders.begin(),folders.end(),[&](const auto& item){return item.revision==wanted;});
    if(preferred!=folders.end()){ordered.push_back(std::move(*preferred));folders.erase(preferred);}
    ordered.insert(ordered.end(),std::make_move_iterator(publications.begin()),std::make_move_iterator(publications.end()));
    ordered.insert(ordered.end(),std::make_move_iterator(folders.begin()),std::make_move_iterator(folders.end()));
    return ordered;
}
}
