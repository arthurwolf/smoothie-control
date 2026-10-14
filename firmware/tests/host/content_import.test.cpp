// Execute the production importer and canonical parser. An in-memory storage
// double substitutes only the disk boundary and records observable mutations.
#include "sc_platform/content_update.hpp"
#include <iostream>
#include <cstring>
#include <openssl/evp.h>
using namespace smoothie_control;
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
namespace storage_double {unsigned stages=0,writes=0,seals=0;std::map<std::string,Bytes> files;Status next_write,next_record,next_seal;std::string provenance_digest;}
namespace smoothie_control::platform {
Status Board::shutdown(){return {};}
Status SdSelect::shutdown(){return {};}
Status RevisionStore::unmount(){return {};}
Status RevisionStore::begin_stage(const std::string&,uint64_t){++storage_double::stages;return {};}
Status RevisionStore::write_chunk(const std::string&,const std::string& path,uint64_t offset,const uint8_t* data,size_t count,bool){
    ++storage_double::writes;if(!storage_double::next_write.ok())return storage_double::next_write;
    auto& file=storage_double::files[path];if(file.size()!=offset)return {"content_offset_mismatch","test storage"};if(count)file.insert(file.end(),data,data+count);return {};
}
Status RevisionStore::read(const std::string&,const std::string& path,size_t limit,Bytes& out,const Operation*){auto found=storage_double::files.find(path);if(found==storage_double::files.end())return {"storage_path_missing","test storage"};if(found->second.size()>limit)return {"resource_limit","test storage"};out=found->second;return {};}
Status RevisionStore::record_import(const std::string&,const std::string&,const std::string& digest){storage_double::provenance_digest=digest;return storage_double::next_record;}
Status RevisionStore::seal(const std::string&){++storage_double::seals;return storage_double::next_seal;}
// Actual SHA256 at the substituted storage boundary; no constant provenance.
std::string sha256_hex(const uint8_t* bytes,size_t count){
    unsigned char digest[32];unsigned length=0;
    if(EVP_Digest(bytes,count,digest,&length,EVP_sha256(),nullptr)!=1||length!=32)return {};
    const char* alphabet="0123456789abcdef";std::string result;
    for(auto byte:digest){result+=alphabet[byte>>4];result+=alphabet[byte&15];}return result;
}
}
void authorization_and_provenance_reject_before_disk_mutation(){
    Board board({});RevisionStore store(board);ContentImport importer(store,Limits{});RequestKey key{10,20};
    CHECK(importer.begin(key,"candidate",10,"local",false).code=="permission_denied");CHECK(storage_double::stages==0);
    for(auto source:{std::string("https://user:pass@example.test"),std::string("local\nsecret"),std::string("local\tsecret"),std::string("local\0secret",12),std::string("local\x7fsecret")}){
        auto result=importer.begin(key,"candidate",10,source,true);CHECK(result.code=="content_source_invalid");CHECK(storage_double::stages==0);
    }
}
void cancellation_wrong_key_and_failed_write_preserve_offsets(){
    storage_double::files.clear();storage_double::stages=storage_double::writes=0;storage_double::next_write={};
    Board board({});RevisionStore store(board);Limits limits;limits.max_package_bytes=32;ContentImport importer(store,limits);RequestKey key{11,21};
    CHECK(importer.begin(key,"candidate",4,"local",true).ok());CHECK(storage_double::stages==1);
    CHECK(importer.begin(key,"other",4,"local",true).code=="content_update_busy");
    const uint8_t bytes[]={1,2};CHECK(importer.chunk({99,21},"asset.bin",0,bytes,2,false).code=="content_transaction_invalid");CHECK(storage_double::writes==0);
    CHECK(!importer.chunk(key,"../outside",0,bytes,2,false).ok());CHECK(storage_double::writes==0);
    CHECK(importer.chunk(key,"asset.bin",1,bytes,2,false).code=="content_offset_mismatch");CHECK(storage_double::writes==0);
    storage_double::next_write={"storage_removed","test removal"};CHECK(importer.chunk(key,"asset.bin",0,bytes,2,false).code=="storage_removed");
    storage_double::next_write={};CHECK(importer.chunk(key,"asset.bin",0,bytes,2,false).ok());CHECK(importer.chunk(key,"asset.bin",2,bytes,2,true).ok());
    CHECK(storage_double::files["asset.bin"]==Bytes({1,2,1,2}));CHECK(!importer.chunk(key,"asset.bin",4,bytes,0,true).ok());
    importer.abort({12,21});CHECK(importer.begin(key,"new",4,"local",true).code=="content_update_busy");
    importer.abort(key);CHECK(storage_double::files["asset.bin"].size()==4);CHECK(importer.begin({12,22},"new",4,"local",true).ok());
}
void finish_inventory_and_seal_retry(){
    storage_double::files.clear();storage_double::seals=0;
    Board board({});RevisionStore store(board);ContentImport importer(store,Limits{});RequestKey key{15,25};
    // Manifest-only fixture: bytes are never rendered or activated as a screen.
    const std::string manifest=R"({"schema_version":"0.1","package_id":"import-boundary-test","package_version":"1","entry_screen":"fixture.yaml","files":[{"path":"fixture.yaml","byte_length":3,"sha256":"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad","media_type":"application/yaml"}]})";
    const uint8_t payload[]={'a','b','c'};
    CHECK(importer.begin(key,"candidate",manifest.size()+3,"local",true).ok());
    CHECK(!importer.finish(key,{}).ok);
    CHECK(importer.chunk(key,"package.yaml",0,reinterpret_cast<const uint8_t*>(manifest.data()),manifest.size(),true).ok());
    CHECK(importer.chunk(key,"fixture.yaml",0,payload,3,false).ok());
    CHECK(importer.finish(key,{}).error.code=="content_transaction_incomplete");
    CHECK(importer.chunk(key,"fixture.yaml",3,nullptr,0,true).ok());
    CHECK(!importer.finish({99,25},{}).ok);CHECK(storage_double::seals==0);
    storage_double::next_record={"storage_io_error","injected provenance failure"};
    CHECK(importer.finish(key,{}).error.code=="storage_io_error");CHECK(storage_double::seals==0);
    storage_double::next_record={};storage_double::next_seal={"storage_io_error","injected seal failure"};
    CHECK(importer.finish(key,{}).error.code=="storage_io_error");CHECK(storage_double::seals==1);
    storage_double::next_seal={};auto finished=importer.finish(key,"previous");CHECK(finished.ok);
    CHECK(finished.value.key==key);CHECK(finished.value.revision=="candidate");CHECK(finished.value.previous_revision=="previous");
    CHECK(finished.value.manifest_bytes==Bytes(manifest.begin(),manifest.end()));
    CHECK(storage_double::provenance_digest==sha256_hex(reinterpret_cast<const uint8_t*>(manifest.data()),manifest.size()));
    CHECK(!importer.finish(key,{}).ok);CHECK(!importer.chunk(key,"extra",0,payload,3,true).ok());
    importer.abort(key);storage_double::files.clear();
    CHECK(importer.begin(key,"candidate-two",manifest.size()+3,"local",true).ok());
    CHECK(importer.chunk(key,"package.yaml",0,reinterpret_cast<const uint8_t*>(manifest.data()),manifest.size(),true).ok());
    CHECK(importer.chunk(key,"unexpected.wasm",0,payload,3,true).ok());
    CHECK(importer.finish(key,{}).error.code=="content_inventory_mismatch");
    CHECK(storage_double::seals==2);importer.abort(key);storage_double::files.clear();
    CHECK(importer.begin(key,"candidate-three",3,"local",true).ok());
    CHECK(importer.chunk(key,"package.yaml",0,payload,3,true).ok());CHECK(!importer.finish(key,{}).ok);
    CHECK(storage_double::seals==2);
}
int main(){authorization_and_provenance_reject_before_disk_mutation();cancellation_wrong_key_and_failed_write_preserve_offsets();finish_inventory_and_seal_retry();std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_content_import\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
