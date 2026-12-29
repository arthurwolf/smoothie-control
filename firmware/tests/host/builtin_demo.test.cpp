#include "sc_platform/storage.hpp"
#include "sc_platform/builtin_content.hpp"
#include "sc_platform/builtin_demo.hpp"
#include <smoothie_control/screen_compiler.hpp>
#include <smoothie_control/screen_pack.hpp>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace smoothie_control;
using namespace smoothie_control::platform;
namespace smoothie_control::platform {
Status Board::initialize(bool){ready_=true;return {};}
Status Board::shutdown(){ready_=false;return {};}
Status SdSelect::initialize(){return {};}
Status SdSelect::shutdown(){return {};}
esp_err_t SdSelect::transaction(int,sdmmc_command_t*){return ESP_OK;}
}
static unsigned checks=0;
#define CHECK(c) do{++checks;if(!(c)){std::cerr<<"FAIL "<<__LINE__<<" " #c "\n";return 1;}}while(false)
namespace {
bool metadata(const std::string& path){
    const auto slash=path.rfind('/');const auto name=slash==std::string::npos?path:path.substr(slash+1);
    return name=="package.yaml"||name=="interface.yaml"||name=="config.yaml";
}
bool yaml(const std::string& path){
    auto ends=[&](const char* s){const std::string e(s);return path.size()>e.size()&&path.compare(path.size()-e.size(),e.size(),e)==0;};
    return ends(".yaml")||ends(".yml");
}
// Plan Task 4.4: the host embed (run.sh) compiles for round-360, like the round board.
int builtin_root_lists_demo_and_system_packs(){
    CHECK(std::string(builtin_pack_target())=="round-360");
    size_t pack_count=0;const auto* packs=builtin_packs(pack_count);CHECK(packs!=nullptr);
    size_t member_count=0;const auto* members=builtin_files(member_count);
    size_t screens=0;
    for(size_t i=0;i<member_count;++i){
        const std::string path=members[i].path;
        if(!yaml(path)||metadata(path))continue;
        ++screens;
        // The demo is the interface folder demo/ below src/; its shared/ members are the shared library.
        const std::string key=path.rfind("shared/",0)==0?path:"demo/"+path;
        const auto* pack=builtin_pack(key);CHECK(pack!=nullptr);
        auto bytes=builtin_pack_bytes(key);CHECK(bytes.has_value());
        auto header=read_pack_header(bytes->data(),bytes->size(),Limits{});CHECK(header.ok);
        CHECK(header.value.target=="round-360");CHECK(header.value.source_path==key);
        CHECK(header.value.registry_sha256==generated_registry_sha256_bytes());
        CHECK(header.value.source.mtime==0);
        for(const auto& dependency:header.value.dependencies)CHECK(dependency.stamp.mtime==0);
        // The pack was compiled from exactly the embedded member bytes.
        CHECK(header.value.source.sha256 == members[i].sha256);
        CHECK(sha256_hex(bytes->data(), bytes->size()) == format_sha256(pack->sha256));
    }
    CHECK(screens>=30);
    CHECK(pack_count==screens+2);
    for(const char* system:{"system/compiling.yaml","system/compile-error.yaml"}){
        auto bytes=builtin_pack_bytes(system);CHECK(bytes.has_value());
        auto screen=decode_screen_pack(bytes->data(),bytes->size(),Limits{});CHECK(screen.ok);
    }
    CHECK(builtin_pack("absent.yaml")==nullptr);CHECK(!builtin_pack_bytes("absent.yaml"));
    CHECK(builtin_pack("demo/package.yaml")==nullptr);CHECK(builtin_pack("home.yaml")==nullptr);
    return 0;
}
std::string slurp(const std::string& path){std::ifstream in(path,std::ios::binary);std::stringstream s;s<<in.rdbuf();return s.str();}
// Every board target of tools/screen-compiler/targets.txt can compile and decode both system screens.
int system_compiling_screen_decodes_for_each_target(){
    std::istringstream lines(slurp("tools/screen-compiler/targets.txt"));
    std::string line;size_t targets=0;
    while(std::getline(lines,line)){
        if(line.empty()||line[0]=='#')continue;
        const auto key=line.substr(0,line.find(' '));
        Viewport target;
        if(key.rfind("round-",0)==0){target.shape=Viewport::Shape::round;target.width=target.height=std::stod(key.substr(6));}
        else{const auto x=key.find('x');target.shape=Viewport::Shape::rect;target.width=std::stod(key.substr(5,x-5));target.height=std::stod(key.substr(x+1));}
        CHECK(target_key(target)==key);
        for(const std::string name:{"compiling.yaml","compile-error.yaml"}){
            const std::string text=slurp("firmware/content/system/"+name);CHECK(!text.empty());
            const Bytes bytes(text.begin(),text.end());
            CompileInput input;input.source_path="system/"+name;input.target=target;
            input.read=[&](std::string_view path)->std::optional<SourceFile>{if(path!=input.source_path)return std::nullopt;return SourceFile{input.source_path,bytes,{bytes.size(),1}};};
            input.registry=&generated_component_registry();input.registry_sha256=generated_registry_sha256_bytes();
            auto result=compile_source(input);
            if(!result.ok)for(const auto& d:result.diagnostics)std::cerr<<key<<" "<<name<<": "<<d.message<<"\n";
            CHECK(result.ok);
            auto screen=decode_screen_pack(result.pack.data(),result.pack.size(),Limits{});CHECK(screen.ok);
            CHECK(screen.value->root.children.size()>=2);
        }
        ++targets;
    }
    CHECK(targets>=4);
    return 0;
}
}
// The embedded interface ("builtin:demo") is read straight from the firmware image, never through Volume.
int main(){
    if(builtin_root_lists_demo_and_system_packs())return 1;
    if(system_compiling_screen_decodes_for_each_target())return 1;
    CHECK(builtin_content_available());
    const auto* theme = builtin_default_theme();
    CHECK(theme && theme->bytes > 0 && theme->packed_bytes < theme->bytes);
    Bytes theme_bytes(theme->bytes);
    CHECK(!builtin_unpack(*theme, theme_bytes.data(), theme_bytes.size() - 1));
    CHECK(builtin_unpack(*theme, theme_bytes.data(), theme_bytes.size()));
    CHECK(sha256_hex(theme_bytes.data(), theme_bytes.size()) == format_sha256(theme->sha256));
    CHECK(decode_theme(theme_bytes, Limits{}, theme->path).ok);
    std::vector<std::string> paths;CHECK(list_builtin_files(512,paths).ok());
    size_t member_count=0;builtin_files(member_count);CHECK(paths.size()==member_count);CHECK(member_count>=31);
    CHECK(list_builtin_files(member_count-1,paths).code=="resource_limit");
    CHECK(list_builtin_files(512,paths).ok());
    for(const auto& path:paths){
        Bytes document;std::string digest;
        CHECK(read_builtin_file(path,262144,document,nullptr,&digest).ok());
        CHECK(digest==sha256_hex(document.data(),document.size()));
        CHECK(digest==format_sha256(builtin_file(path.c_str())->sha256));
        CHECK(document.size()==builtin_file(path.c_str())->bytes);
    }
    Bytes bytes;CHECK(read_builtin_file("home.yaml",262144,bytes).ok());CHECK(!bytes.empty());
    const auto* original = bytes.data();
    CHECK(read_builtin_file("home.yaml",262144,bytes).ok());
    CHECK(bytes.data() == original);
    CHECK(read_builtin_file("Home.yaml",262144,bytes).code=="storage_path_missing");CHECK(bytes.empty());
    CHECK(read_builtin_file("absent.yaml",262144,bytes).code=="storage_path_missing");
    CHECK(read_builtin_file("../home.yaml",262144,bytes).code=="content_path_invalid");
    CHECK(read_builtin_file("/home.yaml",262144,bytes).code=="content_path_invalid");
    CHECK(read_builtin_file("home.yaml",1,bytes).code=="resource_limit");
    Operation cancelled({1,1},1000);cancelled.cancel();
    CHECK(read_builtin_file("home.yaml",262144,bytes,&cancelled).code=="cancelled");
    // The embedded interface stays readable whatever the SD volume does.
    BoardProfile profile;Board board(profile);Volume store(board);
    CHECK(!store.mount().ok()); // Board uninitialized and no SD.
    store.removed();CHECK(read_builtin_file("home.yaml",262144,bytes).ok());
    CHECK(store.unmount().ok());
    CHECK(read_builtin_file("home.yaml",262144,bytes).ok());
    std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_builtin_demo\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";
}
