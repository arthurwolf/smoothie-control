#pragma once
#include <algorithm>
#include <string>
namespace smoothie_control::platform {
// Persist identity only, never URL credentials, query secrets or record control
// bytes. Share this predicate between pre-mutation admission and record writes.
inline bool valid_import_source_identity(const std::string& source){
    return !source.empty()&&source.size()<=2048&&
        source.find_first_of("@?#")==std::string::npos&&
        std::none_of(source.begin(),source.end(),[](unsigned char byte){return byte<32||byte==127;});
}
}
