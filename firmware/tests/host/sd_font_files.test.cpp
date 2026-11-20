#include "sc_platform/sd_font_files.hpp"
#include "sc_platform/sd_font_transfer.hpp"
#include "sc_platform/import_command_controller.hpp"
#include <openssl/evp.h>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
using namespace smoothie_control::platform;
namespace fs=std::filesystem;

static std::vector<uint8_t> read(const fs::path& path) {
    std::ifstream file(path,std::ios::binary);
    assert(file);
    return {std::istreambuf_iterator<char>(file),{}};
}
static std::string digest(const std::vector<uint8_t>& data) {
    uint8_t hash[32]{}; unsigned n=0;
    assert(EVP_Digest(data.data(),data.size(),hash,&n,EVP_sha256(),nullptr)==1 && n==32);
    const char* digits="0123456789abcdef"; std::string out;
    for (auto byte:hash) { out+=digits[byte>>4]; out+=digits[byte&15]; }
    return out;
}
namespace smoothie_control::platform {
std::string sha256_hex(const uint8_t* bytes,size_t size) {
    return digest(std::vector<uint8_t>(bytes,bytes+size));
}
}
static Status upload(FontImportSession& session,unsigned size,const std::vector<uint8_t>& data,char id) {
    auto status=session.begin(size,data.size(),digest(data),std::string(32,id));
    if (!status.ok()) return status;
    for (size_t offset=0;offset<data.size();offset+=72) {
        const auto count=std::min<size_t>(72,data.size()-offset);
        status=session.append(offset,data.data()+offset,count);
        if (!status.ok()) return status;
    }
    return session.publish();
}
static bool no_hidden_leftovers(const fs::path& folder) {
    for (const auto& entry:fs::directory_iterator(folder))
        if (entry.path().filename().string()[0]=='.') return false;
    return true;
}
int main(int argc,char** argv) {
    assert(argc==3);
    const fs::path root=argv[1], fonts=argv[2];
    fs::remove_all(root);
    fs::create_directories(root);
    ContentFiles files(root.string(),"");
    std::vector<ChangeEvent> events;
    files.subscribe([&](const ChangeEvent& event){ events.push_back(event); });
    SdFontFileStore store(files);
    FontImportSession session(store);
    const auto font12=read(fonts/"montserrat-12.bin");
    assert(upload(session,12,font12,'a').ok());
    const auto target=root/"data/fonts/montserrat-12.bin";
    assert(read(target)==font12);
    // Every write went through ContentFiles with the fonts origin, ending in the rename into place.
    assert(!events.empty());
    for (const auto& event:events) assert(event.origin==ChangeOrigin::fonts);
    assert(events.back().kind==ChangeKind::removed || events.back().kind==ChangeKind::renamed_to);
    bool published=false;
    for (const auto& event:events)
        published|=event.kind==ChangeKind::renamed_to && event.path.relative=="data/fonts/montserrat-12.bin";
    assert(published);
    assert(upload(session,12,font12,'b').ok());
    assert(read(target)==font12);
    assert(no_hidden_leftovers(root/"data/fonts"));

    const auto font14=read(fonts/"montserrat-14.bin");
    const auto conflict=root/"data/fonts/montserrat-14.bin";
    {std::ofstream file(conflict,std::ios::binary);file<<"preserve";assert(file);}
    assert(!upload(session,14,font14,'c').ok());
    assert(read(conflict)==std::vector<uint8_t>({'p','r','e','s','e','r','v','e'}));
    session.abort();
    assert(no_hidden_leftovers(root/"data/fonts"));

    auto corrupt=read(fonts/"montserrat-16.bin");
    corrupt[0]=0;
    assert(!upload(session,16,corrupt,'d').ok());
    assert(!fs::exists(root/"data/fonts/montserrat-16.bin"));
    session.abort();
    assert(no_hidden_leftovers(root/"data/fonts"));

    // A remount during the transfer fails the next chunk and publishes nothing.
    const auto font18=read(fonts/"montserrat-18.bin");
    assert(session.begin(18,font18.size(),digest(font18),std::string(32,'e')).ok());
    files.notify_volume_reset(ContentRoot::sd);
    assert(!session.append(0,font18.data(),72).ok());
    assert(!fs::exists(root/"data/fonts/montserrat-18.bin"));
    session.abort();
    // ContentFiles never unlinks into a volume it no longer owns, so the old mount's hidden
    // temporary file stays (the background checker sweeps .sc-tmp-* orphans); only it may remain.
    for (const auto& entry:fs::directory_iterator(root/"data/fonts")) {
        const auto name=entry.path().filename().string();
        if (name[0]=='.') { assert(name.find(".sc-tmp-")!=std::string::npos); fs::remove(entry.path()); }
    }
    assert(no_hidden_leftovers(root/"data/fonts"));

    // An abort after some chunks leaves neither the font nor a staging file.
    assert(session.begin(18,font18.size(),digest(font18),std::string(32,'f')).ok());
    assert(session.append(0,font18.data(),72).ok());
    assert(!session.append(0,font18.data(),72).ok());  // offsets must be contiguous
    session.abort();
    assert(!fs::exists(root/"data/fonts/montserrat-18.bin"));
    assert(no_hidden_leftovers(root/"data/fonts"));

    FontImportDescriptor invalid{18,font18.size(),digest(font18),"../../escape"};
    uint64_t created_generation=0;
    assert(!store.create(invalid,created_generation).ok());

    // Cancellation observed after validating complete staging bytes must not publish them.
    const auto font20=read(fonts/"montserrat-20.bin");
    FontImportDescriptor cancelled{20,font20.size(),digest(font20),std::string(32,'1')};
    assert(store.create(cancelled,created_generation).ok());
    for (size_t offset=0;offset<font20.size();offset+=72) {
        const auto count=std::min<size_t>(72,font20.size()-offset);
        assert(store.append(cancelled,created_generation,offset,font20.data()+offset,count).ok());
    }
    assert(!store.publish(cancelled,created_generation,[] { return true; }).ok());
    assert(!fs::exists(root/"data/fonts/montserrat-20.bin"));
    assert(no_hidden_leftovers(root/"data/fonts"));

    // Exercise decoded transfer operations against the real file adapter.
    const auto font22=read(fonts/"montserrat-22.bin");
    FontTransferSession transfer(store);
    ImportWireRequest request;
    request.operation="font-begin";
    request.font={22,font22.size(),digest(font22),std::string(32,'2')};
    assert(transfer.apply(request).ok());
    for (size_t offset=0;offset<font22.size();offset+=72) {
        const auto count=std::min<size_t>(72,font22.size()-offset);
        request={}; request.operation="font-chunk"; request.offset=offset;
        request.payload.assign(reinterpret_cast<const char*>(font22.data()+offset),count);
        assert(transfer.apply(request).ok());
    }
    request={}; request.operation="publish";
    assert(transfer.apply(request).ok());
    assert(read(root/"data/fonts/montserrat-22.bin")==font22);

    // Include scheduler admission, duplicate detection, acknowledgements and
    // the real file store in one transfer. The callback captures work for the
    // worker, so retries cannot perform the write twice.
    const auto font24=read(fonts/"montserrat-24.bin");
    FontTransferSession routed(store);
    ImportWireRequest admitted;
    unsigned submissions=0;
    ImportCommandController controller([&](const ImportWireRequest& value) {
        admitted=value; ++submissions; return true;
    },true);
    assert(controller.command({"1","sd-import","enable"})=="OK enabled");
    uint64_t sequence=0;
    auto send=[&](std::vector<std::string> args) {
        const auto before=submissions;
        assert(controller.command(args)=="OK pending");
        assert(controller.command(args)=="OK pending");
        assert(submissions==before+1);
        const auto status=routed.apply(admitted);
        assert(status.ok());
        assert(controller.complete(41,sequence,"ok"));
        assert(controller.command({"1","sd-import","ack","41",std::to_string(sequence)})=="OK acknowledged");
    };
    ++sequence;
    send({"1","sd-import","font-begin","41",std::to_string(sequence),"24",std::to_string(font24.size()),digest(font24),std::string(32,'3')});
    const char* hex="0123456789abcdef";
    for (size_t offset=0;offset<font24.size();offset+=72) {
        std::string payload;
        for (size_t i=offset;i<std::min(offset+72,font24.size());++i) {
            payload+=hex[font24[i]>>4]; payload+=hex[font24[i]&15];
        }
        ++sequence;
        send({"1","sd-import","font-chunk","41",std::to_string(sequence),std::to_string(offset),payload});
    }
    ++sequence;
    send({"1","sd-import","publish","41",std::to_string(sequence)});
    assert(read(root/"data/fonts/montserrat-24.bin")==font24);
}
