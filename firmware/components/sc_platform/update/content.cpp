#include "sc_platform/content_update.hpp"
#include "sc_platform/import_identity.hpp"
namespace smoothie_control::platform {
Status ContentImport::begin(RequestKey key,std::string revision,uint64_t expected,std::string source,bool authorized){
    if(!authorized)return Status::failure("permission_denied","Explicit content import authorization required");
    if(key_)return Status::failure("content_update_busy","One candidate transaction at a time");
    if(!key.session_id||!key.request_id||!expected||expected>limits_.max_package_bytes||source.empty()||source.size()>2048)
        return Status::failure("resource_limit","Candidate identity, size or provenance bound");
    // Provenance is identity only: reject embedded URL credentials and control bytes.
    if(!valid_import_source_identity(source))
        return Status::failure("content_source_invalid","Source identity must not contain credentials/control bytes");
    auto s=store_.begin_stage(revision,expected);if(!s.ok())return s;
    key_=key;revision_=std::move(revision);source_identity_=std::move(source);expected_=expected;written_=0;sealed_=false;offsets_.clear();completed_.clear();return {};
}
Status ContentImport::chunk(RequestKey key,const ContentPath& path,uint64_t offset,const uint8_t* bytes,size_t size,bool last){
    if(!key_||!(key==*key_)||sealed_)return Status::failure("content_transaction_invalid","Candidate key no longer receiving");
    auto normalized=normalize_content_path(path);if(!normalized.ok)return {normalized.error.code,normalized.error.message};
    if(size>16384||(!bytes&&size)||written_+size>expected_||written_+size>limits_.max_package_bytes)
        return Status::failure("resource_limit","Import chunk/aggregate bound");
    auto found=offsets_.find(path);
    if(found==offsets_.end()){
        if(offsets_.size()>=limits_.max_package_files+1)return Status::failure("resource_limit","Import file count");
        if(offset)return Status::failure("content_offset_mismatch","First chunk offset must be zero");
    }else if(found->second!=offset||completed_[path])return Status::failure("content_offset_mismatch","Import append or completed file");
    auto s=store_.write_chunk(revision_,path,offset,bytes,size,last);if(!s.ok())return s;
    written_+=size;offsets_[path]=offset+size;completed_[path]=last;return {};
}
Result<PackageBegin> ContentImport::finish(RequestKey key,std::optional<std::string> previous){
    if(!key_||!(key==*key_)||sealed_||written_!=expected_)return Result<PackageBegin>::failure(sc_error("content_transaction_incomplete","Import byte count/key"));
    for(const auto& file:completed_)if(!file.second)return Result<PackageBegin>::failure(sc_error("content_transaction_incomplete","Open file: "+file.first));
    Bytes manifest;auto s=store_.read(revision_,"package.yaml",std::max(limits_.max_document_bytes,limits_.max_package_bytes),manifest);if(!s.ok())return Result<PackageBegin>::failure(sc_error(s.code,s.message));
    auto decoded=decode_manifest(manifest,limits_);if(!decoded.ok)return Result<PackageBegin>::failure(decoded.error);
    // Reject unlisted payload files, including executable content; package.yaml
    // is deliberately not in its own digest inventory.
    if(decoded.value.files.size()+1!=offsets_.size())return Result<PackageBegin>::failure(sc_error("content_inventory_mismatch","Imported and declared file counts differ"));
    for(const auto& file:decoded.value.files){
        auto found=offsets_.find(file.path);
        if(file.path=="package.yaml"||found==offsets_.end()||found->second!=file.byte_length)
            return Result<PackageBegin>::failure(sc_error("content_inventory_mismatch",file.path));
    }
    s=store_.record_import(revision_,source_identity_,sha256_hex(manifest.data(),manifest.size()));if(!s.ok())return Result<PackageBegin>::failure(sc_error(s.code,s.message));
    s=store_.seal(revision_);if(!s.ok())return Result<PackageBegin>::failure(sc_error(s.code,s.message));
    sealed_=true;return Result<PackageBegin>::success({key,revision_,previous,std::move(manifest)});
}
void ContentImport::abort(RequestKey key){
    if(!key_||!(key==*key_))return;
    // Keep incomplete candidate evidence. No automatic directory deletion or
    // selected-revision alteration occurs on abort.
    key_.reset();offsets_.clear();completed_.clear();sealed_=false;written_=0;
}
}
