// Real production revision storage on isolated POSIX files; only mounting,
// FatFs case conversion and cryptographic SDK calls use declared host shims.
#include "sc_platform/storage.hpp"
#include "sc_platform/file_metadata.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sys/resource.h>
#include <csignal>
#include <set>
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
    // ESP-IDF FAT fstat has st_mtime=0 even for a dated, unchanged file.
    struct stat before{},descriptor{},named{};
    before.st_size=descriptor.st_size=named.st_size=15141;
    before.st_mtime=named.st_mtime=1700000000;
    CHECK(unchanged_file_metadata(before,descriptor,named));
    descriptor.st_size=15140;CHECK(!unchanged_file_metadata(before,descriptor,named));
    descriptor.st_size=15141;named.st_size=15142;CHECK(!unchanged_file_metadata(before,descriptor,named));
    named.st_size=15141;named.st_mtime++;CHECK(!unchanged_file_metadata(before,descriptor,named));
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
static std::string read_text(const fs::path& path){std::ifstream in(path,std::ios::binary);return std::string(std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>());}
static Status write_text(RevisionStore& store,const std::string& name,const std::string& text){return store.write_root_file(name,reinterpret_cast<const uint8_t*>(text.data()),text.size());}
static std::string root_text(RevisionStore& store,const std::string& name,Status& status,size_t limit=65536){std::vector<uint8_t> bytes;status=store.read_root_file(name,limit,bytes);return std::string(bytes.begin(),bytes.end());}
// config.yaml lives at the SD root, outside every package revision.
static void root_file_round_trip_and_isolation(const fs::path& directory){
    BoardProfile profile;profile.sd=Presence::present;profile.sd_cs={7};Board board(profile);CHECK(board.initialize(true).ok());
    RevisionStore store(board,directory.string());Status status;
    root_text(store,"config.yaml",status);CHECK(status.code=="storage_unavailable");
    CHECK(write_text(store,"config.yaml","x").code=="storage_unavailable");
    CHECK(store.mount().ok());
    root_text(store,"config.yaml",status);CHECK(status.code=="storage_path_missing");
    const std::string first="display.brightness: 80\nwifi.ssid: \"Home\"\n";
    CHECK(write_text(store,"config.yaml",first).ok());CHECK(root_text(store,"config.yaml",status)==first);CHECK(status.ok());
    CHECK(!fs::exists(directory/"config.yaml.tmp"));CHECK(read_text(directory/"config.yaml")==first);
    // Atomic replace with a shorter and then a longer document.
    CHECK(write_text(store,"config.yaml","a: 1\n").ok());CHECK(root_text(store,"config.yaml",status)=="a: 1\n");
    const std::string longer(5000,'k');CHECK(write_text(store,"config.yaml",longer).ok());CHECK(root_text(store,"config.yaml",status)==longer);
    CHECK(write_text(store,"config.yaml","").ok());CHECK(root_text(store,"config.yaml",status).empty());CHECK(status.ok());
    // Bounds: read limit, write size and the simple lowercase name rule.
    CHECK(write_text(store,"config.yaml",longer).ok());root_text(store,"config.yaml",status,4999);CHECK(status.code=="resource_limit");
    CHECK(write_text(store,"config.yaml",std::string(65537,'x')).code=="storage_path_invalid");CHECK(read_text(directory/"config.yaml")==longer);
    for(const char* bad:{"","../escape","Config.yaml",".hidden","a/b","sp ace.yaml","aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"}){
        CHECK(write_text(store,bad,"x").code=="storage_path_invalid");root_text(store,bad,status);CHECK(status.code=="storage_path_invalid");
    }
    CHECK(!fs::exists(directory.parent_path()/"escape"));
    // An interrupted replace leaves the complete .tmp: it is used only while the main file is absent.
    fs::remove(directory/"config.yaml");{std::ofstream tmp(directory/"config.yaml.tmp",std::ios::binary);tmp<<"from: tmp\n";}
    CHECK(root_text(store,"config.yaml",status)=="from: tmp\n");CHECK(status.ok());
    CHECK(write_text(store,"config.yaml","from: main\n").ok());CHECK(root_text(store,"config.yaml",status)=="from: main\n");CHECK(!fs::exists(directory/"config.yaml.tmp"));
    {std::ofstream tmp(directory/"config.yaml.tmp",std::ios::binary);tmp<<"stale: tmp\n";}
    CHECK(root_text(store,"config.yaml",status)=="from: main\n");fs::remove(directory/"config.yaml.tmp");
    // The settings file is not a package member and never a recovery record.
    const auto digest=stage(store,"cfgrev");CHECK(store.seal("cfgrev").ok());(void)digest;
    std::vector<std::string> paths;CHECK(store.index("cfgrev",10,paths).ok());CHECK(paths==std::vector<std::string>{"package.yaml"});
    std::vector<Selection> recovered;CHECK(store.recovery(recovered).code=="content_selection_missing");
    Bytes member;CHECK(store.read("cfgrev","config.yaml",1024,member).code!="");
    // A directory squatting on the name is reported, never replaced or read.
    fs::remove(directory/"config.yaml");fs::create_directory(directory/"config.yaml");
    root_text(store,"config.yaml",status);CHECK(status.code=="resource_limit");
    CHECK(!write_text(store,"config.yaml","y").ok());CHECK(fs::is_directory(directory/"config.yaml"));
    fs::remove(directory/"config.yaml.tmp");fs::remove(directory/"config.yaml");
    CHECK(store.unmount().ok());CHECK(store.mount().ok()); // an I/O failure marks the volume failed until remounted
    CHECK(write_text(store,"config.yaml","ok: 1\n").ok());
    // A short POSIX write fails the call, keeps the previous document and leaves no temp file.
    rlimit previous{};CHECK(getrlimit(RLIMIT_FSIZE,&previous)==0);auto old_signal=std::signal(SIGXFSZ,SIG_IGN);
    rlimit bounded{10,previous.rlim_max};CHECK(setrlimit(RLIMIT_FSIZE,&bounded)==0);
    const auto failure=write_text(store,"config.yaml",std::string(200,'z'));
    CHECK(setrlimit(RLIMIT_FSIZE,&previous)==0);std::signal(SIGXFSZ,old_signal);
    CHECK(!failure.ok());CHECK(read_text(directory/"config.yaml")=="ok: 1\n");CHECK(!fs::exists(directory/"config.yaml.tmp"));
    CHECK(store.unmount().ok());
}
static void shared_library_isolation(const fs::path& directory){
    BoardProfile profile;profile.sd=Presence::present;profile.sd_cs={7};Board board(profile);CHECK(board.initialize(true).ok());
    RevisionStore store(board,directory.string());CHECK(store.mount().ok());
    const std::string path="shared/device-v1/rect/wifi.yaml";
    fs::create_directories(directory/"shared/device-v1/rect");
    {std::ofstream file(directory/path);file<<"shared wifi";}
    for(const char* family:{"printer","laser"}){fs::create_directories(directory/"interfaces"/family);std::ofstream file(directory/"interfaces"/family/"package.yaml");file<<"manifest";}
    Bytes bytes;
    CHECK(store.read("interface-printer",path,1024,bytes).ok());CHECK(std::string(bytes.begin(),bytes.end())=="shared wifi");
    CHECK(store.read("interface-laser",path,1024,bytes).ok());
    CHECK(store.begin_stage("interface-printer",1).code=="revision_immutable");
    CHECK(!store.read("interface-printer","shared/device-v1/rect/../wifi.yaml",1024,bytes).ok());
    CHECK(store.read("interface-printer","shared/device-v1/rect/Wifi.yaml",1024,bytes).code=="content_case_mismatch");
    CHECK(stage(store,"imported").size()==64);CHECK(store.seal("imported").ok());
    CHECK(!store.read("imported",path,1024,bytes).ok());
    fs::create_directories(directory/"revisions/imported/shared/device-v1/rect");
    {std::ofstream file(directory/"revisions/imported"/path);file<<"private wifi";}
    CHECK(store.read("imported",path,1024,bytes).ok());CHECK(std::string(bytes.begin(),bytes.end())=="private wifi");
    FileInfo pinned;CHECK(store.inspect("interface-printer",path,1024,false,pinned).ok());
    std::vector<FileInfo> declared{pinned};std::vector<std::string> inventory;
    {std::ofstream unused(directory/"shared/device-v1/rect/unused.yaml");unused<<"not declared";}
    CHECK(store.index("interface-printer",10,inventory,declared).ok());
    CHECK(std::set<std::string>(inventory.begin(),inventory.end())==std::set<std::string>({"package.yaml",path}));
    CHECK(store.index("interface-laser",10,inventory,declared).ok());
    CHECK(store.index("interface-printer",1,inventory,declared).code=="resource_limit");
    auto wrong=declared;wrong[0].sha256=std::string(64,'0');
    CHECK(store.index("interface-printer",10,inventory,wrong).code=="integrity_mismatch");
    {std::ofstream changed(directory/path);changed<<"shared WIFI";}
    CHECK(store.index("interface-printer",10,inventory,declared).code=="integrity_mismatch");
    fs::remove(directory/path);CHECK(!store.index("interface-printer",10,inventory,declared).ok());
    fs::create_symlink(directory/"shared/device-v1/rect/unused.yaml",directory/path);
    CHECK(store.index("interface-printer",10,inventory,declared).code=="content_symlink_rejected");
    fs::remove(directory/path);{std::ofstream restored(directory/path);restored<<"shared wifi";}
    wrong=declared;wrong[0].path="shared/device-v1/rect/Wifi.yaml";
    CHECK(store.index("interface-printer",10,inventory,wrong).code=="content_case_mismatch");
    wrong=declared;wrong[0].path="shared/device-v1/rect/../wifi.yaml";
    CHECK(store.index("interface-printer",10,inventory,wrong).code=="content_path_invalid");
    wrong=declared;wrong.push_back(pinned);
    CHECK(store.index("interface-printer",10,inventory,wrong).code=="content_case_collision");
    fs::create_directories(directory/"interfaces/printer/shared/device-v1/rect");
    {std::ofstream shadow(directory/"interfaces/printer"/path);shadow<<"shadow";}
    CHECK(store.index("interface-printer",20,inventory,declared).code=="content_inventory_mismatch");
    CHECK(store.read("interface-printer",path,1024,bytes).ok());CHECK(std::string(bytes.begin(),bytes.end())=="shared wifi");
    CHECK(store.write_chunk("interface-printer",path,0,nullptr,0,true).code=="revision_immutable");
    CHECK(store.seal("interface-printer").code=="revision_immutable");
    CHECK(store.record_import("interface-printer","local",pinned.sha256).code=="revision_immutable");
    CHECK(store.index("imported",20,inventory,declared).ok());
    CHECK(store.inspect("imported",path,1024,false,pinned).ok());CHECK(pinned.sha256!=declared[0].sha256);
    CHECK(store.pin("interface-laser").ok());CHECK(store.unmount().code=="storage_busy");store.release("interface-laser");
    CHECK(store.unmount().ok());
}
int main(int argc,char** argv){if(argc!=2)return 64;host_time_us=0;fs::path directory=fs::absolute(argv[1]);CHECK(!fs::exists(directory));fs::create_directories(directory);filesystem_recovery_and_immutability(directory);fs::remove_all(directory);fs::create_directories(directory);root_file_round_trip_and_isolation(directory);fs::remove_all(directory);fs::create_directories(directory);shared_library_isolation(directory);fs::remove_all(directory);std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_revision_store\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
