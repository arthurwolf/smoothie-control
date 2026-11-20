#include "sc_platform/storage.hpp"
#include "sc_platform/builtin_content.hpp"
#include "sc_platform/builtin_demo.hpp"
#include <iostream>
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
// The embedded interface ("builtin:demo") is read straight from the firmware image, never through Volume.
int main(){
    CHECK(builtin_content_available());
    std::vector<std::string> paths;CHECK(list_builtin_files(512,paths).ok());
    size_t member_count=0;builtin_files(member_count);CHECK(paths.size()==member_count);CHECK(member_count>=31);
    CHECK(list_builtin_files(member_count-1,paths).code=="resource_limit");
    CHECK(list_builtin_files(512,paths).ok());
    for(const auto& path:paths){
        Bytes document;std::string digest;
        CHECK(read_builtin_file(path,262144,document,nullptr,&digest).ok());
        CHECK(digest==sha256_hex(document.data(),document.size()));
        CHECK(digest==builtin_file(path.c_str())->sha256);
        CHECK(document.size()==builtin_file(path.c_str())->bytes);
    }
    Bytes bytes;CHECK(read_builtin_file("home.yaml",262144,bytes).ok());CHECK(!bytes.empty());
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
