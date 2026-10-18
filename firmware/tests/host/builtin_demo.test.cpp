#include "sc_platform/storage.hpp"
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
int main(){
    BoardProfile profile;Board board(profile);RevisionStore store(board);
    auto demo=store.internal_demo();CHECK(demo.has_value());CHECK(demo->generation==0);
    CHECK(!store.mount().ok()); // Board uninitialized and no SD: flash reads still work.
    CHECK(store.pin(demo->revision).ok());CHECK(store.select_verified(*demo).ok());
    CHECK(store.selected()==demo->revision);
    std::vector<std::string> paths;CHECK(store.index(demo->revision,512,paths).ok());size_t member_count=0;builtin_files(member_count);CHECK(paths.size()==member_count);CHECK(member_count>=31);
    for(const auto& path:paths){
        FileInfo info;CHECK(store.inspect(demo->revision,path,262144,true,info).ok());
        CHECK(info.bytes==info.document.size());CHECK(info.sha256==sha256_hex(info.document.data(),info.document.size()));
    }
    Bytes bytes;CHECK(store.read(demo->revision,"home.yaml",262144,bytes).ok());
    CHECK(store.read(demo->revision,"Home.yaml",262144,bytes).code=="storage_path_missing");
    CHECK(!store.read(demo->revision,"../home.yaml",262144,bytes).ok());
    CHECK(store.read(demo->revision,"home.yaml",1,bytes).code=="resource_limit");
    Operation cancelled({1,1},1000);cancelled.cancel();
    CHECK(store.read(demo->revision,"home.yaml",262144,bytes,&cancelled).code=="cancelled");
    auto wrong=*demo;wrong.manifest_digest=std::string(64,'0');CHECK(!store.select_verified(wrong).ok());
    CHECK(store.begin_stage(demo->revision,1).code=="revision_immutable");
    Operation publish({1,2},1000);Selection selection;
    CHECK(store.publication(demo->revision,demo->manifest_digest,selection,publish).code=="revision_immutable");
    store.removed();CHECK(store.read(demo->revision,"home.yaml",262144,bytes).ok());
    CHECK(store.unmount().ok()); // Internal pins never retain an SD mount.
    CHECK(store.read(demo->revision,"home.yaml",262144,bytes).ok());store.release(demo->revision);
    std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_builtin_demo\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";
}
