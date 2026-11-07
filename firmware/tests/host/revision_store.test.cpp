// Real production revision storage on isolated POSIX files; only mounting,
// FatFs case conversion and cryptographic SDK calls use declared host shims.
#include "sc_platform/storage.hpp"
#include "sc_platform/interface_recovery_order.hpp"
#include "sc_platform/file_metadata.hpp"
#include "sc_platform/screen_edit.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sys/resource.h>
#include <csignal>
#include <set>
#include <chrono>
#include <deque>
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
static void recovery_candidate_order(){
 RuntimeSnapshot home;home.package_revision="interface-workshop";home.screen_id="home";home.screen_instance_id=1;
 CHECK(matches_interface_home(home,"interface-workshop","home"));
 CHECK(!matches_interface_home(home,"interface-workshop","home.yaml"));
 CHECK(!matches_interface_home(home,"interface-other","home"));
 home.screen_instance_id.reset();CHECK(!matches_interface_home(home,"interface-workshop","home"));
 const std::vector<InterfaceInfo> folders{{"alpha","Alpha","A","a"},{"zulu","Zulu","Z","z"}};
 const std::vector<Selection> publications{{9,"custom-new","new"},{8,"custom-old","old"}};
 auto check=[&](const std::string& wanted,const std::vector<std::string>& expected){const auto ordered=order_recovery_candidates(publications,folders,wanted);CHECK(ordered.size()==expected.size());for(size_t i=0;i<ordered.size();++i)CHECK(ordered[i].revision==expected[i]);};
 check("interface-zulu",{"interface-zulu","custom-new","custom-old","interface-alpha"});
 check("",{"custom-new","custom-old","interface-alpha","interface-zulu"});
 check("interface-missing",{"custom-new","custom-old","interface-alpha","interface-zulu"});
 CHECK(order_recovery_candidates({},folders,"").front().revision=="interface-alpha");
 CHECK(order_recovery_candidates(publications,{},"interface-missing").front().revision=="custom-new");
 const Status no_selection{"content_selection_missing","No valid selection record"};
 const Status discovery_ok{};
 const Status discovery_failed{"storage_io","Interface scan failed"};
 CHECK(empty_sd_may_use_embedded_demo(no_selection,{},discovery_ok,{}));
 CHECK(!empty_sd_may_use_embedded_demo(no_selection,publications,discovery_ok,{}));
 CHECK(!empty_sd_may_use_embedded_demo(no_selection,{},discovery_ok,folders));
 CHECK(!empty_sd_may_use_embedded_demo(no_selection,{},discovery_failed,{}));
 CHECK(!empty_sd_may_use_embedded_demo(Status{}, {}, discovery_ok, {}));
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
    CHECK(store.select_verified(selected).ok());CHECK(store.selected()=="first");
    const Selection rejected{0,"other",digest};
    CHECK(store.select_verified(rejected,[]{return Status{"settings_commit_failed","injected save failure"};}).code=="settings_commit_failed");
    CHECK(store.selected()=="first");CHECK(store.pin("first").ok());CHECK(store.unmount().code=="storage_busy");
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
#ifdef SC_INTERFACE_CATALOGUE_TESTS
static void screen_edit_transaction_round_trip(const fs::path& directory){
    BoardProfile profile;profile.sd=Presence::present;profile.sd_cs={7};Board board(profile);CHECK(board.initialize(true).ok());
    RevisionStore store(board,directory.string());CHECK(store.mount().ok());
    const std::string screen="schema_version: \"0.1\"\nid: home\nroot:\n  id: amount\n  kind: number_input\n  step: 1 # preserve this comment\n  value: 10\n";
    const std::string notes="Keep this unrelated authored package file byte-for-byte.\n";
    PackageManifest manifest;manifest.package_id="screen-edit-fixture";manifest.package_version="1";manifest.entry_screen="home.yaml";
    manifest.files={{"home.yaml",screen.size(),sha256_hex(reinterpret_cast<const uint8_t*>(screen.data()),screen.size()),"application/yaml"},
                    {"notes.txt",notes.size(),sha256_hex(reinterpret_cast<const uint8_t*>(notes.data()),notes.size()),"text/plain"}};
    const auto encoded=encode_manifest(manifest,Limits{});CHECK(encoded.ok);
    CHECK(store.begin_stage("source",encoded.value.size()+screen.size()+notes.size()).ok());
    auto write=[&](const std::string& path,const Bytes& bytes){CHECK(store.write_chunk("source",path,0,bytes.data(),bytes.size(),true).ok());};
    write("package.yaml",encoded.value);write("home.yaml",Bytes(screen.begin(),screen.end()));write("notes.txt",Bytes(notes.begin(),notes.end()));
    CHECK(store.seal("source").ok());const auto manifest_digest=sha256_hex(encoded.value.data(),encoded.value.size());
    Selection selected;Operation publish({31,1},10000);CHECK(store.publication("source",manifest_digest,selected,publish).ok());CHECK(store.select_verified(selected).ok());

    ScreenCustomization edit;edit.screen_id="home";edit.node_id="amount";edit.change.kind=ScreenCustomization::Kind::increment;edit.change.step=0.25;
    Operation operation({31,2},10000);const auto result=apply_screen_edit_transaction(store,"source","home.yaml",edit,"edited",Limits{},nullptr,operation);
    CHECK(result.ok);CHECK(result.value.commit.changed);CHECK(result.value.commit.base_revision=="source");CHECK(result.value.commit.previous_revision=="source");CHECK(result.value.commit.revision=="edited");CHECK(result.value.manifest.has_value());CHECK(store.selected()=="edited");
    Bytes saved;CHECK(store.read("edited","home.yaml",4096,saved).ok());const std::string saved_text(saved.begin(),saved.end());
    CHECK(saved_text.find("step: 0.25 # preserve this comment")!=std::string::npos);CHECK(saved_text.find("value: 10")!=std::string::npos);
    CHECK(store.read("edited","notes.txt",4096,saved).ok());CHECK(std::string(saved.begin(),saved.end())==notes);
    const auto recovered_manifest=store.read("edited","package.yaml",262144,saved);CHECK(recovered_manifest.ok());const auto decoded=decode_manifest(saved,Limits{});CHECK(decoded.ok);
    const auto updated=std::find_if(decoded.value.files.begin(),decoded.value.files.end(),[](const FileRecord& file){return file.path=="home.yaml";});
    CHECK(updated!=decoded.value.files.end());CHECK(updated->byte_length==saved_text.size());CHECK(updated->sha256==sha256_hex(reinterpret_cast<const uint8_t*>(saved_text.data()),saved_text.size()));

    // A same-package publication between opening and saving is merged against the
    // original document so unrelated edits survive while this edit is applied.
    auto current_manifest=manifest;
    Bytes current_screen_bytes;CHECK(store.read("source","home.yaml",4096,current_screen_bytes).ok());
    std::string current_screen(current_screen_bytes.begin(),current_screen_bytes.end());
    const auto value_position=current_screen.find("value: 10");CHECK(value_position!=std::string::npos);
    current_screen.replace(value_position,std::string("value: 10").size(),"value: 11");
    auto current_file=std::find_if(current_manifest.files.begin(),current_manifest.files.end(),[](const FileRecord& file){return file.path=="home.yaml";});
    current_file->byte_length=current_screen.size();current_file->sha256=sha256_hex(reinterpret_cast<const uint8_t*>(current_screen.data()),current_screen.size());
    const auto current_manifest_bytes=encode_manifest(current_manifest,Limits{});CHECK(current_manifest_bytes.ok);
    CHECK(store.begin_stage("concurrent",current_manifest_bytes.value.size()+current_screen.size()+notes.size()).ok());
    auto write_concurrent=[&](const std::string& path,const Bytes& bytes){CHECK(store.write_chunk("concurrent",path,0,bytes.data(),bytes.size(),true).ok());};
    write_concurrent("package.yaml",current_manifest_bytes.value);write_concurrent("home.yaml",Bytes(current_screen.begin(),current_screen.end()));write_concurrent("notes.txt",Bytes(notes.begin(),notes.end()));
    CHECK(store.seal("concurrent").ok());const auto concurrent_digest=sha256_hex(current_manifest_bytes.value.data(),current_manifest_bytes.value.size());
    Operation concurrent_publish({31,6},10000);CHECK(store.publication("concurrent",concurrent_digest,selected,concurrent_publish).ok());CHECK(store.select_verified(selected).ok());
    ScreenCustomization concurrent_edit;concurrent_edit.screen_id="home";concurrent_edit.node_id="amount";concurrent_edit.change.kind=ScreenCustomization::Kind::increment;concurrent_edit.change.step=0.5;
    Operation merged_operation({31,7},10000);const auto merged=apply_screen_edit_transaction(store,"source","home.yaml",concurrent_edit,"merged",Limits{},nullptr,merged_operation);
    CHECK(merged.ok);CHECK(merged.value.commit.changed);CHECK(merged.value.commit.base_revision=="source");CHECK(merged.value.commit.previous_revision=="concurrent");CHECK(store.selected()=="merged");
    CHECK(store.read("merged","home.yaml",4096,saved).ok());const std::string merged_text(saved.begin(),saved.end());
    CHECK(merged_text.find("step: 0.5 # preserve this comment")!=std::string::npos);CHECK(merged_text.find("value: 11")!=std::string::npos);

    Operation stale({31,8},10000);const auto conflict=apply_screen_edit_transaction(store,"source","home.yaml",edit,"stale",Limits{},nullptr,stale);
    CHECK(!conflict.ok);CHECK(conflict.error.code=="edit_conflict");CHECK(store.selected()=="merged");
    edit.node_id="missing";Operation invalid({31,9},10000);const auto invalid_target=apply_screen_edit_transaction(store,"merged","home.yaml",edit,"invalid",Limits{},nullptr,invalid);
    CHECK(!invalid_target.ok);CHECK(store.selected()=="merged");
    Operation cancelled({31,10},10000);CHECK(cancelled.cancel());const auto cancelled_result=apply_screen_edit_transaction(store,"merged","home.yaml",edit,"cancelled",Limits{},nullptr,cancelled);
    CHECK(!cancelled_result.ok);CHECK(cancelled_result.error.code=="cancelled");CHECK(store.selected()=="merged");
    CHECK(store.unmount().ok());
}
#endif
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
    const std::string gesture_path="shared/gestures-v1/context.yaml";
    fs::create_directories(directory/"shared/gestures-v1");
    {std::ofstream file(directory/gesture_path);file<<"shared gestures";}
    CHECK(store.read("interface-printer",gesture_path,1024,bytes).ok());
    CHECK(std::string(bytes.begin(),bytes.end())=="shared gestures");
    CHECK(store.read("interface-laser",gesture_path,1024,bytes).ok());
    CHECK(store.read("interface-printer","shared/gestures-v2/context.yaml",1024,bytes).code=="content_path_invalid");
    CHECK(store.read("interface-printer","shared/gestures-v1/../context.yaml",1024,bytes).code=="content_path_invalid");
    CHECK(store.read("interface-printer","shared/gestures-v1/Context.yaml",1024,bytes).code=="content_case_mismatch");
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
#ifdef SC_INTERFACE_CATALOGUE_TESTS
#include <smoothie_control/core.hpp>
#include <smoothie_control/interface_settings.hpp>
static void interface_settings_contract(){
 ScreenDefinition screen;screen.root.kind=PrimitiveKind::button;Action action;action.kind=Action::Kind::navigate;action.target=interface_selector_path;screen.root.events["activate"]={action};
 CHECK(valid_interface_settings(screen));
 CHECK(!valid_interface_route(screen,"settings.yaml"));screen.root.events["activate"][0].target="settings.yaml";CHECK(valid_interface_route(screen,"settings.yaml"));screen.root.events["activate"][0].target=interface_selector_path;
 ScreenVariant variant;variant.root.kind=PrimitiveKind::text;screen.variants.push_back(variant);CHECK(!valid_interface_settings(screen));screen.variants[0].root=screen.root;CHECK(valid_interface_settings(screen));
 screen.root.visible_when="true";CHECK(!valid_interface_settings(screen));screen.root.visible_when.reset();screen.root.enabled_when="true";CHECK(!valid_interface_settings(screen));screen.root.enabled_when.reset();
 screen.root.bindings["visible"]="true";CHECK(!valid_interface_settings(screen));screen.root.bindings.clear();screen.root.bindings["enabled"]="true";CHECK(!valid_interface_settings(screen));screen.root.bindings.clear();
 screen.root.events["activate"][0].condition="true";CHECK(!valid_interface_settings(screen));screen.root.events["activate"][0].condition.reset();
 NodeDefinition container;container.kind=PrimitiveKind::container;container.children={screen.root};screen.root=container;CHECK(valid_interface_settings(screen));screen.root.visible_when="true";CHECK(!valid_interface_settings(screen));
}
static void first_party_catalogue(const fs::path& directory){
 using Clock=std::chrono::steady_clock;
 const std::set<std::string> expected{"demo","cnc","laser","lathe","marlin","plotter","printer","prusa","smoothie-glcd","universal","universal-large","universal-small"};
 BoardProfile profile;profile.sd=Presence::present;profile.sd_cs={7};Board board(profile);CHECK(board.initialize(true).ok());
 RevisionStore store(board,directory.string());CHECK(store.mount().ok());
 std::vector<InterfaceInfo> catalogue;const auto discovery_started=Clock::now();
 const auto discovered=store.interfaces(catalogue);
 if(!discovered.ok())std::cerr<<"First-party discovery: "<<discovered.code<<" "<<discovered.message<<"\n";
 CHECK(discovered.ok());
 const auto discovery_ms=std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-discovery_started).count();
 std::set<std::string> actual;for(const auto& item:catalogue)actual.insert(item.id);
 if(actual!=expected){for(const auto& id:expected)if(!actual.count(id))std::cerr<<"Missing first-party interface "<<id<<"\n";}
 CHECK(actual==expected);CHECK(catalogue.size()==expected.size());
 std::cout<<"{\"type\":\"result\",\"suite\":\"first_party_sd_discovery\",\"interfaces\":"<<catalogue.size()<<",\"host_elapsed_ms\":"<<discovery_ms<<",\"status\":\"passed\"}\n";
 size_t total_inspected=0;uint32_t request_id=0;
 for(const auto& item:catalogue){
  CHECK(!item.title.empty());CHECK(!item.description.empty());const auto revision="interface-"+item.id;
  Bytes bytes;CHECK(store.read(revision,"package.yaml",262144,bytes).ok());
  auto manifest=decode_manifest(bytes,Limits{});CHECK(manifest.ok);
  std::vector<FileInfo> declared;for(const auto& file:manifest.value.files)declared.push_back({file.path,file.sha256,file.byte_length,{}});
  std::vector<std::string> inventory;CHECK(store.index(revision,4097,inventory,declared).ok());
  std::set<std::string> expected_paths{"package.yaml"};for(const auto& file:manifest.value.files)expected_paths.insert(file.path);
  CHECK(std::set<std::string>(inventory.begin(),inventory.end())==expected_paths);
  PackageConfig config;config.limits.max_pending_effects=64;config.limits.max_package_files=512;config.registry=&generated_component_registry();
  auto service=create_package_coordinator(config);CHECK(service.ok);const RequestKey request{77,++request_id};
  uint64_t now=1;size_t inspected=0,completed=0;const auto started=Clock::now();
  auto result=service.value->dispatch({now++,PackageRecover{request,revision,std::move(bytes),true}});CHECK(result.ok);
  std::deque<PackageEffect> pending;auto append=[&](std::vector<PackageEffect> batch){for(auto& effect:batch)pending.push_back(std::move(effect));};append(std::move(result.value));
  while(!pending.empty()){
   auto effect=std::move(pending.front());pending.pop_front();
   if(auto* inspect=std::get_if<InspectFile>(&effect)){
    FileInfo info;const auto status=store.inspect(revision,inspect->path,inspect->max_bytes,inspect->include_document_bytes,info);
    if(!status.ok())std::cerr<<item.id<<" "<<inspect->path<<": "<<status.code<<" "<<status.message<<"\n";
    CHECK(status.ok());++inspected;std::optional<Bytes> document;if(inspect->include_document_bytes)document=std::move(info.document);
    auto next=service.value->dispatch({now++,FileInspected{request,inspect->path,info.bytes,info.sha256,std::move(document)}});CHECK(next.ok);append(std::move(next.value));
   }else if(auto* complete=std::get_if<ActivationCompleted>(&effect)){
    if(!complete->result.ok)std::cerr<<item.id<<": "<<complete->result.error.code<<" "<<complete->result.error.message<<"\n";
    CHECK(complete->result.ok);++completed;
   }else CHECK(!std::holds_alternative<Publish>(effect));
  }
  CHECK(completed==1);CHECK(inspected==manifest.value.files.size());total_inspected+=inspected;
  const auto elapsed=std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-started).count();
  std::cout<<"{\"type\":\"result\",\"suite\":\"first_party_sd_admission\",\"interface\":\""<<item.id<<"\",\"files\":"<<inspected<<",\"host_elapsed_ms\":"<<elapsed<<",\"status\":\"passed\"}\n";
  service.value->dispose();
 }
 CHECK(store.unmount().ok());std::cout<<"{\"type\":\"summary\",\"suite\":\"first_party_sd_startup\",\"interfaces\":"<<catalogue.size()<<",\"inspected_files\":"<<total_inspected<<",\"rendered\":false,\"status\":\"passed\"}\n";
}
static void interface_catalogue(const fs::path& directory){
 BoardProfile profile;profile.sd=Presence::present;profile.sd_cs={7};Board board(profile);CHECK(board.initialize(true).ok());
 RevisionStore store(board,directory.string());CHECK(store.mount().ok());
 const std::string settings="schema_version: \"0.1\"\nid: settings\nroot:\n  id: choose-interface\n  kind: button\n  text: Interfaces\n  events:\n    activate:\n      - kind: navigate\n        target: shared/device-v1/responsive/interfaces.yaml\n";
 const std::string home="schema_version: \"0.1\"\nid: home\nroot:\n  id: open-settings\n  kind: button\n  text: Settings\n  events:\n    activate:\n      - kind: navigate\n        target: settings.yaml\n";
 const std::string selector="schema_version: \"0.1\"\nid: selector\nroot:\n  id: selector-title\n  kind: text\n  text: Interfaces\n";
 for(const auto& fixture:std::vector<std::pair<std::string,std::string>>{{"settings.yaml",settings},{"home.yaml",home},{"selector.yaml",selector}}){
  const auto decoded=decode_screen(Bytes(fixture.second.begin(),fixture.second.end()),Limits{},fixture.first,&generated_component_registry());
  if(!decoded.ok)std::cerr<<"Invalid catalogue fixture "<<fixture.first<<": "<<decoded.error.code<<" "<<decoded.error.message<<"\n";
  CHECK(decoded.ok);
 }
 auto install=[&](const std::string& id,const std::string& descriptor,bool pinned=true){
  fs::create_directories(directory/"interfaces"/id);
  {std::ofstream out(directory/"interfaces"/id/"interface.yaml");out<<descriptor;}
  std::ofstream out(directory/"interfaces"/id/"package.yaml");
  out<<"schema_version: \"0.1\"\npackage_id: \"custom.vendor.panel\"\npackage_version: \"1.0.0\"\nentry_screen: \"home.yaml\"\nfiles:\n";
  if(pinned)out<<"  -\n    path: \"interface.yaml\"\n    byte_length: "<<descriptor.size()<<"\n    sha256: \""<<sha256_hex(reinterpret_cast<const uint8_t*>(descriptor.data()),descriptor.size())<<"\"\n    media_type: \"application/vnd.smoothie-control.interface+yaml\"\n";
  for(const auto& document:std::vector<std::pair<std::string,std::string>>{{"settings.yaml",settings},{"shared/device-v1/responsive/interfaces.yaml",selector},{"home.yaml",home}}){
   const auto path=document.first.rfind("shared/",0)!=0?directory/"interfaces"/id/document.first:directory/document.first;
   fs::create_directories(path.parent_path());{std::ofstream file(path);file<<document.second;}
   out<<"  -\n    path: \""<<document.first<<"\"\n    byte_length: "<<document.second.size()<<"\n    sha256: \""<<sha256_hex(reinterpret_cast<const uint8_t*>(document.second.data()),document.second.size())<<"\"\n    media_type: \"application/yaml\"\n";
  }

 };
 auto descriptor=[](const std::string& id){return "schema_version: \"0.1\"\nid: \""+id+"\"\ntitle: \"Custom panel\"\ndescription: \"Installed custom interface\"\n";};
 install("custom-panel",descriptor("custom-panel"));install("wrong-id",descriptor("another"));install("missing",descriptor("missing"),false);install("broken","not metadata");
 std::vector<InterfaceInfo> catalogue;CHECK(store.interfaces(catalogue).ok());CHECK(catalogue.size()==1);CHECK(catalogue[0].id=="custom-panel");CHECK(catalogue[0].title=="Custom panel");
 fs::remove(directory/"interfaces/custom-panel/home.yaml");CHECK(store.interfaces(catalogue).ok());CHECK(catalogue.empty());install("custom-panel",descriptor("custom-panel"));
 fs::remove(directory/"interfaces/custom-panel/settings.yaml");CHECK(store.interfaces(catalogue).ok());CHECK(catalogue.empty());install("custom-panel",descriptor("custom-panel"));
 {std::ofstream tampered(directory/"shared/device-v1/responsive/interfaces.yaml",std::ios::app);tampered<<"corrupt";}CHECK(store.interfaces(catalogue).ok());CHECK(catalogue.empty());install("custom-panel",descriptor("custom-panel"));
 fs::create_directory(directory/"interfaces/Custom-panel");CHECK(store.interfaces(catalogue).ok());CHECK(catalogue.empty());fs::remove(directory/"interfaces/Custom-panel");
 {std::ofstream changed(directory/"interfaces/custom-panel/interface.yaml",std::ios::app);changed<<"changed";}
 CHECK(store.interfaces(catalogue).ok());CHECK(catalogue.empty());
 for(size_t i=0;i<70;++i){std::ofstream file(directory/"interfaces"/("note"+std::to_string(i)));file<<"not a folder";}
 CHECK(store.interfaces(catalogue).ok());CHECK(catalogue.empty());
 for(size_t i=0;i<70;++i)fs::remove(directory/"interfaces"/("note"+std::to_string(i)));
 for(size_t i=0;i<65;++i)fs::create_directory(directory/"interfaces"/("candidate"+std::to_string(i)));
 CHECK(store.interfaces(catalogue).code=="interface_limit");CHECK(catalogue.empty());
 for(size_t i=0;i<65;++i)fs::remove(directory/"interfaces"/("candidate"+std::to_string(i)));
 for(size_t i=0;i<257;++i){std::ofstream file(directory/"interfaces"/("note"+std::to_string(i)));}
 CHECK(store.interfaces(catalogue).code=="interface_limit");CHECK(catalogue.empty());
 for(size_t i=0;i<257;++i)fs::remove(directory/"interfaces"/("note"+std::to_string(i)));
 fs::create_directory_symlink(directory/"interfaces/wrong-id",directory/"interfaces/linked");CHECK(store.interfaces(catalogue).ok());CHECK(catalogue.empty());
 CHECK(store.unmount().ok());
}
#endif
int main(int argc,char** argv){if(argc!=2&&argc!=3)return 64;host_time_us=0;recovery_candidate_order();fs::path directory=fs::absolute(argv[1]);CHECK(!fs::exists(directory));fs::create_directories(directory);filesystem_recovery_and_immutability(directory);fs::remove_all(directory);fs::create_directories(directory);root_file_round_trip_and_isolation(directory);fs::remove_all(directory);fs::create_directories(directory);shared_library_isolation(directory);fs::remove_all(directory);
#ifdef SC_INTERFACE_CATALOGUE_TESTS
interface_settings_contract();fs::remove_all(directory);fs::create_directories(directory);screen_edit_transaction_round_trip(directory);fs::remove_all(directory);fs::create_directories(directory);interface_catalogue(directory);fs::remove_all(directory);
if(argc==3)first_party_catalogue(fs::absolute(argv[2]));
#endif
std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_revision_store\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
