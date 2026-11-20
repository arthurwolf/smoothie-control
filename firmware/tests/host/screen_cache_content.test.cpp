#include "sc_platform/screen_cache_content.hpp"
#include "sc_platform/screen_cache_files.hpp"
#include <smoothie_control/core.hpp>
#include "internal.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace smoothie_control;
using namespace smoothie_control::platform;
using smoothie_control::detail::sha256;
namespace fs = std::filesystem;
struct Measure final : MeasurementPort {
    Result<TextMetrics> measure_text(const TextMeasureRequest &r) override { return Result<TextMetrics>::success({double(r.text.size()*8),16,12,std::nullopt,std::nullopt}); }
    Result<AssetMetrics> measure_asset(const AssetReference &) override { return Result<AssetMetrics>::success({32,32}); }
};
static Bytes bytes(const std::string &s) { return {s.begin(),s.end()}; }
static Bytes read_file(const fs::path &p) { std::ifstream f(p,std::ios::binary); assert(f); return {std::istreambuf_iterator<char>(f),{}}; }
static std::string document(const std::string &id) { return "{\"schema_version\":\"0.1\",\"id\":\""+id+"\",\"root\":{\"id\":\"root\",\"kind\":\"container\"}}"; }
int main(int argc,char **argv) {
    assert(argc==2);
    host_task task;executor_double::current=&task;assert(AllocationBoundary::initialize());
    const fs::path root=fs::path(argv[1])/"cache-content-fixture";
    assert(fs::create_directory(root));
    const ScreenCacheKey key=[] {ScreenCacheKey k{};k.fill(7);return k;}();
    const std::string engine(64,'b'),owner(64,'c');
    bool writable=true,fail_read_allocation=false,fail_write_allocation=false;unsigned writes=0;
    ScreenCacheFiles files(root.string(),owner,ScreenCacheFiles::max_entry_bytes);
    ScreenCachePipeline pipeline(key,engine,ScreenCacheFiles::max_entry_bytes,
        [&](const std::string &name,size_t candidate,Bytes &out){
            if(fail_read_allocation){host_fail_allocation=true;assert(!heap_caps_malloc(1,MALLOC_CAP_INTERNAL));host_fail_allocation=false;return false;}
            return files.read(name,candidate,out);},
        [&](const std::string &name,const Bytes &data){++writes;
            if(fail_write_allocation){host_fail_allocation=true;assert(!heap_caps_malloc(1,MALLOC_CAP_INTERNAL));host_fail_allocation=false;return false;}
            return writable&&files.write(name,data);});
    Measure measure;
    const auto theme=decode_theme(read_file(fs::path(argv[1])/"themes/light.yaml"),Limits{});assert(theme.ok);
    auto runtime=[&] {RuntimeConfig c;c.measurement_port=&measure;c.viewport.width=320;c.viewport.height=240;c.theme=theme.value;auto r=create_runtime(c);assert(r.ok);return std::move(r.value);};
    const auto source=bytes(document("home"));
    FileRecord declared;declared.path="home.yaml";declared.byte_length=source.size();declared.sha256=sha256(source);
    FileInfo verified;verified.path=declared.path;verified.bytes=source.size();verified.sha256=declared.sha256;verified.document=source;
    auto load=[&](const std::string &revision,const FileRecord &record,const FileInfo &info,bool expect_hit,const std::string &id,bool stale=false,bool replace_during_dispatch=false,bool reject_submission=false){
        auto core=runtime();uint64_t generation=1;
        auto start=core->dispatch(CoreEvent{1,CoreStart{revision,record.path}});assert(start.ok);
        const ReadContent *read=nullptr;for(const auto &e:start.value)if(auto p=std::get_if<ReadContent>(&e))read=p;assert(read);
        ScreenCacheContent hint{revision,record,read_screen_cache_hint(&pipeline,revision,record,info),generation};
        assert(!hint.envelope.empty()==expect_hit);
        if(stale)++generation;
        std::vector<ScreenCacheWrite> queued;
        deliver_screen_cache_content(hint,info.document,engine,
            [&]{return std::make_pair(static_cast<ScreenPreparation*>(core.get()),generation);},
            [&]{assert(hint.envelope.empty());
                auto r=core->dispatch(CoreEvent{2,ContentLoaded{read->key,read->path,info.document}});assert(r.ok);
                assert(core->get_snapshot().screen_id==std::optional<std::string>{id});
                // Export also looks up the compiled form and changes the counter;
                // observe actual dispatch consumption before export runs.
                assert(core->definition_cache_stats().compiled_hits==(expect_hit?1u:0u));
                if(replace_during_dispatch){core=runtime();++generation;}},
            [&](ScreenCacheWrite write){if(reject_submission)throw std::runtime_error("optional queue refused");queued.push_back(std::move(write));});
        if(stale||replace_during_dispatch){assert(!core->get_snapshot().screen_id);assert(queued.empty());return;}
        assert(core->get_snapshot().screen_id==std::optional<std::string>{id});
        if(stale)assert(queued.empty());
        for(const auto &q:queued)(void)publish_screen_cache_hint(&pipeline,q,generation);
    };
    load("revision",declared,verified,false,"home");assert(writes==1);
    load("revision",declared,verified,true,"home");assert(writes==1);
    load("revision",declared,verified,true,"home",true);assert(writes==1);
    const ScreenCacheWrite obsolete{"revision",declared,verified,read_screen_cache_hint(&pipeline,"revision",declared,verified),1};
    assert(!publish_screen_cache_hint(&pipeline,obsolete,2));assert(writes==1);
    load("revision",declared,verified,true,"home",false,true);assert(writes==1);
    ScreenCachePipeline other_engine(key,std::string(64,'d'),ScreenCacheFiles::max_entry_bytes,
        [&](const std::string &name,size_t candidate,Bytes &out){return files.read(name,candidate,out);},{});
    assert(read_screen_cache_hint(&other_engine,"revision",declared,verified).empty());
    // A changed revision cannot import the previous compiled screen.
    writable=false;load("other-revision",declared,verified,false,"home");
    load("optional-submit-failure",declared,verified,false,"home",false,false,true);
    fail_read_allocation=true;load("allocation-read",declared,verified,false,"home");fail_read_allocation=false;
    assert(!AllocationBoundary::is_failed());
    fail_write_allocation=true;load("allocation-write",declared,verified,false,"home");fail_write_allocation=false;
    assert(!AllocationBoundary::is_failed());
    const auto changed=bytes(document("changed"));auto changed_record=declared;changed_record.sha256=sha256(changed);changed_record.byte_length=changed.size();
    auto changed_info=verified;changed_info.document=changed;changed_info.sha256=changed_record.sha256;changed_info.bytes=changed.size();
    load("revision",changed_record,changed_info,false,"changed");
    // Corruption is discovered through the real filesystem, never imported.
    const auto name=screen_cache_record_name(key,"revision",declared.path,declared.sha256,engine);
    auto record_path=root/".smoothie-screen-cache-0"/(name+"-0");auto damaged=read_file(record_path);damaged[0]^=1;
    {std::ofstream f(record_path,std::ios::binary|std::ios::trunc);f.write(reinterpret_cast<const char*>(damaged.data()),damaged.size());}
    load("revision",declared,verified,false,"home");
    // Failed publication leaves source loading usable, then a later write can recover.
    writable=true;load("revision",declared,verified,false,"home");
    load("revision",declared,verified,true,"home");
    auto unverified=verified;unverified.sha256=std::string(64,'e');
    assert(read_screen_cache_hint(&pipeline,"revision",declared,unverified).empty());
    assert(!AllocationBoundary::is_failed());
    AllocationBoundary::release();executor_double::current=nullptr;
    fs::remove_all(root);
    std::cout<<"{\"type\":\"result\",\"suite\":\"screen_cache_content_real_runtime\",\"status\":\"passed\"}\n";
}
