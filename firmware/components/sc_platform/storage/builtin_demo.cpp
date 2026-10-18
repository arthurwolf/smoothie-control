#include "sc_platform/builtin_demo.hpp"
#include <cstring>
#if defined(SC_EMBEDDED_DEMO)
#include "builtin_demo.generated.hpp"
#endif
namespace smoothie_control::platform {
const BuiltinFile* builtin_files(size_t& count) {
#if defined(SC_EMBEDDED_DEMO)
    count = sizeof(demo_files) / sizeof(demo_files[0]);
    return demo_files;
#else
    count = 0;
    return nullptr;
#endif
}
const BuiltinFile* builtin_default_theme() {
#if defined(SC_EMBEDDED_DEMO)
    return &demo_theme;
#else
    return nullptr;
#endif
}
const char* builtin_revision() {
#if defined(SC_EMBEDDED_DEMO)
    return demo_revision;
#else
    return "";
#endif
}
const BuiltinFile* builtin_file(const char* path) {
    size_t count=0; const auto* files=builtin_files(count);
    for(size_t i=0;i<count;++i)if(std::strcmp(files[i].path,path)==0)return files+i;
    return nullptr;
}
}
