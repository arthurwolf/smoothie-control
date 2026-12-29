#pragma once
#include "content_files.hpp"
#include <smoothie_control/probe_archive.hpp>

namespace smoothie_control::platform {
// Only the storage worker accesses this object. Old operations retain
// their own document across reconnects and cannot publish to a new session.
struct ProbeCardArchive {
    using Reply=Result<JsonValue>;
    using Rows=probe_archive::Rows;
    std::optional<Bytes> original;
    std::optional<uint64_t> mount;
    Rows earlier;
    std::string identity;

    Reply update(ContentFiles& files,const std::string& owner,const Rows& current,
                 std::string (*digest_of)(const uint8_t*,size_t)){
        auto fail=[](const char* reason){return Reply::failure(sc_error("probe_archive",reason));};
        if(owner.size()!=64||owner.find_first_not_of("0123456789abcdef")!=std::string::npos||
           (mount&&identity!=owner)||!digest_of)return fail("Invalid archive owner");
        const ContentPath path{ContentRoot::sd,"probe-"+owner.substr(0,24)+".bin"};
        if(!mount){
            const auto generation=files.generation(path.root);
            Bytes raw;
            auto read=files.read(path,probe_archive::limit,raw);
            if(read.ok()){
                if(raw.size()<64)return fail("Invalid archive");
                const auto digest=digest_of(raw.data(),raw.size()-64);
                if(digest.size()!=64||!std::equal(digest.begin(),digest.end(),raw.end()-64))
                    return fail("Invalid archive");
                auto decoded=probe_archive::decode(owner,Bytes(raw.begin(),raw.end()-64));
                if(!decoded)return fail("Invalid archive");
                earlier=std::move(*decoded);
                original=std::move(raw);
            }else if(read.code!="content_not_found")return fail("Archive unreadable");
            mount=generation;identity=owner;
        }
        if(files.generation(path.root)!=*mount)return fail("Card changed");
        auto visible=probe_archive::retain(earlier,current);
        if(!current.empty()){
            Rows all=current;
            all.insert(all.end(),visible.begin(),visible.end());
            auto bytes=probe_archive::encode(owner,all);
            if(!bytes)return fail("Invalid history");
            auto digest=digest_of(bytes->data(),bytes->size());
            if(digest.size()!=64)return fail("History not saved");
            bytes->insert(bytes->end(),digest.begin(),digest.end());
            const std::vector<ContentWriteExpectation> expected{{path,original?&*original:nullptr}};
            auto status=files.write_atomic_if(path,bytes->data(),bytes->size(),ChangeOrigin::config,expected,*mount);
            if(!status.ok())return fail(status.code=="edit_conflict"?"Archive changed elsewhere":"History not saved");
            Bytes check;
            if(!files.read(path,probe_archive::limit,check).ok()||check!=*bytes||files.generation(path.root)!=*mount)
                return fail("Save unverified");
            original=std::move(*bytes);
        }
        return Reply::success(probe_archive::projection(visible));
    }
};

}
