// Real production revision storage on isolated POSIX files; only mounting,
// FatFs case conversion and cryptographic SDK calls use declared host shims.
#include "sc_platform/storage.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sys/resource.h>
#include <csignal>
using namespace smoothie_control;
using namespace smoothie_control::platform;
namespace fs=std::filesystem;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
namespace smoothie_control::platform {
Status Board::initialize(bool){ready_=true;return {};}
Status Board::shutdown(){ready_=false;return {};}
Status SdSelect::initialize(){return {};}
Status SdSelect::shutdown(){return {};}
esp_err_t SdSelect::transaction(int,sdmmc_command_t*){return ESP_OK;}
}
static const std::string manifest="package bytes used only by the storage boundary";
static std::string stage(RevisionStore& store,const std::string& revision){
    CHECK(store.begin_stage(revision,manifest.size()).ok());
    CHECK(store.write_chunk(revision,"package.yaml",0,reinterpret_cast<const uint8_t*>(manifest.data()),manifest.size(),true).ok());
    return sha256_hex(reinterpret_cast<const uint8_t*>(manifest.data()),manifest.size());
}
static void filesystem_recovery_and_immutability(const fs::path& directory){
    BoardProfile profile;profile.sd=Presence::present;profile.sd_cs={7};Board board(profile);CHECK(board.initialize(true).ok());
    RevisionStore store(board,directory.string());CHECK(store.mount().ok());CHECK(store.state()==StorageState::ready);
    CHECK(sha256_hex(reinterpret_cast<const uint8_t*>("abc"),3)=="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    std::vector<Selection> recovered;CHECK(store.recovery(recovered).code=="content_selection_missing");
    const auto digest=stage(store,"first");CHECK(store.begin_stage("first",1).code=="revision_exists");
    const uint8_t value=1;
    for(auto path:{"../escape","/absolute","bad//name","trailing.","white ","bad:name","bad?name",".staging","nested/.metadata"})CHECK(!store.write_chunk("first",path,0,&value,1,true).ok());
    CHECK(!fs::exists(directory.parent_path()/"escape"));
    std::vector<std::string> paths;CHECK(store.index("first",10,paths).code=="revision_incomplete");
    CHECK(store.seal("first").ok());CHECK(store.index("first",10,paths).ok());CHECK(paths==std::vector<std::string>{"package.yaml"});
    Bytes read;CHECK(store.read("first","package.yaml",manifest.size(),read).ok());CHECK(std::string(read.begin(),read.end())==manifest);
    CHECK(store.read("first","Package.yaml",1024,read).code=="content_case_mismatch");
    CHECK(store.read("first","package.yaml",2,read).code=="resource_limit");
    Operation cancelled({1,1},1000);CHECK(cancelled.cancel());Selection selected;CHECK(store.publication("first",digest,selected,cancelled).code=="cancelled");CHECK(!fs::exists(directory/"selection.1"));
    Operation publish({1,2},1000);CHECK(store.publication("first",digest,selected,publish).ok());CHECK(selected.generation==1);CHECK(publish.committing());CHECK(!publish.cancel());
    CHECK(store.select_verified(selected).ok());CHECK(store.selected()=="first");CHECK(store.pin("first").ok());CHECK(store.unmount().code=="storage_busy");
    CHECK(store.write_chunk("first","changed",0,&value,1,true).code=="revision_immutable");store.release("first");
    const auto second=stage(store,"second");CHECK(store.seal("second").ok());Operation publication2({1,3},1000);CHECK(store.publication("second",second,selected,publication2).ok());CHECK(selected.generation==2);
    CHECK(store.recovery(recovered).ok());CHECK(recovered.size()==2);CHECK(recovered[0].revision=="second");CHECK(recovered[1].revision=="first");
    // A torn newest record preserves the older checksummed generation.
    {std::ofstream torn(directory/"selection.0",std::ios::trunc);torn<<"SCSEL1\n2\nsecond\n";}
    CHECK(store.recovery(recovered).ok());CHECK(recovered.size()==1);CHECK(recovered[0].revision=="first");
    fs::remove(directory/"selection.0");fs::create_directory(directory/"selection.0");Operation unreadable({1,4},1000);
    CHECK(!store.publication("second",second,selected,unreadable).ok());CHECK(!unreadable.committing());
    CHECK(store.unmount().ok());CHECK(store.mount().ok());fs::remove(directory/"selection.0");
    // Inject an actual short POSIX write, after readable recovery records pass.
    // RLIMIT_FSIZE affects only this isolated test process and is restored.
    rlimit previous{};CHECK(getrlimit(RLIMIT_FSIZE,&previous)==0);auto old_signal=std::signal(SIGXFSZ,SIG_IGN);
    rlimit bounded{10,previous.rlim_max};CHECK(setrlimit(RLIMIT_FSIZE,&bounded)==0);Operation failed({1,5},1000);
    const auto failure=store.publication("second",second,selected,failed);
    CHECK(setrlimit(RLIMIT_FSIZE,&previous)==0);std::signal(SIGXFSZ,old_signal);
    CHECK(failure.code=="publication_outcome_unknown");CHECK(failed.committing());CHECK(!failed.cancel());
    CHECK(store.unmount().ok());CHECK(store.mount().ok());
    // Persisted selection is reconstructed after opening a new store instance.
    fs::remove(directory/"selection.0");RevisionStore reopened(board,directory.string());CHECK(reopened.mount().ok());CHECK(reopened.recovery(recovered).ok());CHECK(recovered[0].revision=="first");
    CHECK(reopened.record_import("second","local",second).ok());CHECK(reopened.record_import("second","local",second).ok());CHECK(reopened.record_import("second","changed",second).code=="content_provenance_readback_failed");
    CHECK(reopened.record_import("second","local\tsecret",second).code=="content_provenance_invalid");
    const auto collision=stage(reopened,"collision");(void)collision;CHECK(reopened.seal("collision").ok());{std::ofstream extra(directory/"revisions/collision/PACKAGE.yaml");extra<<"collision";}
    CHECK(reopened.index("collision",10,paths).code=="content_case_collision");
    fs::create_symlink(directory/"selection.1",directory/"revisions/second/link");CHECK(reopened.index("second",10,paths).code=="content_symlink_rejected");
    reopened.removed();CHECK(reopened.read("second","package.yaml",1024,read).code=="storage_unavailable");CHECK(reopened.unmount().ok());
}
int main(int argc,char** argv){if(argc!=2)return 64;host_time_us=0;fs::path directory=fs::absolute(argv[1]);CHECK(!fs::exists(directory));fs::create_directories(directory);filesystem_recovery_and_immutability(directory);fs::remove_all(directory);std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_revision_store\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
