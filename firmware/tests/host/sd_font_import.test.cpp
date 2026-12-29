#include "sc_platform/sd_font_import.hpp"
#include "sc_platform/sd_font_transfer.hpp"
#include <cassert>
#include <string>
#include <vector>
using namespace smoothie_control::platform;

struct MemoryFontStore final : FontImportStore {
    uint64_t generation=7;
    unsigned creates=0, writes=0, publications=0;
    bool fail_write=false, fail_publish=false;
    std::vector<uint8_t> staged;
    Status create(const FontImportDescriptor&,uint64_t& out) override { ++creates; out=generation; return {}; }
    Status append(const FontImportDescriptor&,uint64_t expected,uint64_t offset,const uint8_t* data,size_t count) override {
        ++writes;
        if (expected!=generation || fail_write) return {"storage_io_error","injected failure"};
        assert(offset==staged.size()); staged.insert(staged.end(),data,data+count); return {};
    }
    Status publish(const FontImportDescriptor&,uint64_t expected,const Cancelled& cancelled) override {
        if (cancelled && cancelled()) return {"cancelled","injected cancellation"};
        ++publications;
        return expected==generation && !fail_publish ? Status{} : Status{"storage_unavailable","publication failed"};
    }
};
int main() {
    // Check fractional sizes, tie direction and sparse compiled families
    // against the previous exhaustive comparison.
    for (unsigned mask = 1; mask < 512; ++mask) {
        std::vector<unsigned> available;
        for (size_t i = 0; i < sd_fonts::kSizes.size(); ++i)
            if (mask & (1u << i)) available.push_back(sd_fonts::kSizes[i]);
        for (size_t preferred : {size_t(0), size_t((mask & 3) == 3)}) {
            for (int step = 0; step <= 160; ++step) {
                const double size = step / 4.0;
                size_t best = preferred;
                for (size_t i = 0; i < available.size(); ++i)
                    if (std::abs(available[i]-size) < std::abs(available[best]-size)) best = i;
                assert(sd_fonts::closest_face(size, available.size(), [&](size_t i){return available[i];}, preferred) == best);
            }
        }
    }

    MemoryFontStore store;
    FontImportSession session(store);
    const std::string digest(64,'a'), name(32,'b');
    const uint8_t bytes[48]={1,2,3};
    assert(!session.begin(13,48,digest,name).ok() && store.creates==0);
    assert(!session.begin(12,48,std::string(64,'z'),name).ok() && store.creates==0);
    assert(!session.begin(12,47,digest,name).ok() && store.creates==0);
    assert(!session.begin(12,262145,digest,name).ok() && store.creates==0);
    assert(!session.begin(12,48,digest,"not-a-fresh-name").ok() && store.creates==0);
    assert(session.begin(12,48,digest,name).ok());
    assert(!session.begin(12,48,digest,name).ok());
    assert(!session.append(1,bytes,1).ok() && store.writes==0);
    assert(!session.append(0,bytes,73).ok() && store.writes==0);
    assert(!session.append(0,nullptr,1).ok() && store.writes==0);
    assert(session.append(0,bytes,2).ok());
    assert(!session.publish().ok() && store.publications==0);
    assert(session.append(2,bytes+2,46).ok());
    assert(!session.publish([] { return true; }).ok() && store.publications==0);
    assert(session.publish().ok() && store.publications==1);
    assert(!session.publish().ok());

    store.staged.clear();
    assert(session.begin(14,48,digest,std::string(32,'c')).ok());
    ++store.generation;
    assert(!session.append(0,bytes,48).ok());
    assert(!session.append(0,bytes,48).ok());
    assert(!session.publish().ok() && store.publications==1);
    session.abort();
    assert(session.begin(16,48,digest,std::string(32,'d')).ok());
    store.fail_write=true;
    assert(!session.append(0,bytes,48).ok());
    store.fail_write=false;
    assert(!session.append(0,bytes,48).ok());
    session.abort();
    store.staged.clear();
    assert(session.begin(18,48,digest,std::string(32,'e')).ok());
    assert(session.append(0,bytes,48).ok());
    store.fail_publish=true;
    assert(!session.publish().ok());
    store.fail_publish=false;
    assert(!session.publish().ok());
    assert(store.publications==2);
    session.abort();

    store.staged.clear();
    FontTransferSession transfer(store);
    ImportWireRequest request;
    request.operation="font-begin";
    request.font={12,48,digest,std::string(32,'f')};
    assert(transfer.apply(request).ok());
    request={}; request.operation="chunk"; request.payload="package-data";
    assert(!transfer.apply(request).ok());
    request={}; request.operation="font-chunk"; request.payload=std::string(48,'x');
    assert(transfer.apply(request).ok());
    request={}; request.operation="publish";
    assert(!transfer.apply(request,[] { return true; }).ok());
    assert(transfer.apply(request).ok());
}
