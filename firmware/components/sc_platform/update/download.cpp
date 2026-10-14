#include "sc_platform/download.hpp"
#include <esp_crt_bundle.h>
#include <mbedtls/sha256.h>
namespace smoothie_control::platform {
namespace {
std::string escaped_path(const std::string& path){static const char hex[]="0123456789ABCDEF";std::string result;result.reserve(path.size()*3);
    for(unsigned char c:path){if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||c=='~'||c=='/')result+=char(c);else{result+='%';result+=hex[c>>4];result+=hex[c&15];}}return result;}
ScError failure(const Status& status){return sc_error(status.code,status.message);}
}
Status PackageDownloader::file(const ContentDownload& request,const FileRecord& record,const std::shared_ptr<Operation>& operation){
    if(operation->cancelled()||operation->expired())return {"cancelled","Content download cancelled/deadline"};
    auto path=normalize_content_path(record.path);if(!path.ok)return {path.error.code,path.error.message};
    std::string url=request.base_url;if(!url.empty()&&url.back()!='/')url+='/';url+=escaped_path(record.path);
    esp_http_client_config_t config{};config.url=url.c_str();config.disable_auto_redirect=true;
    config.timeout_ms=10000;config.buffer_size=4096;config.crt_bundle_attach=esp_crt_bundle_attach;
    HttpClientOwner client{esp_http_client_init(&config)};if(!client)return {"resource_limit","Content HTTP client"};
    auto status=idf_status(esp_http_client_open(client,0),"content HTTP open");
    if(status.ok()){
        const auto length=esp_http_client_fetch_headers(client);const auto code=esp_http_client_get_status_code(client);
        if(code!=200)status={"content_http_status","Content server did not return 200; redirects are disabled"};
        else if(length<0||(length>0&&uint64_t(length)!=record.byte_length))status={"content_length_mismatch","HTTP length differs from manifest"};
    }
    uint64_t received=0;std::array<uint8_t,4096> buffer;
    mbedtls_sha256_context hash;mbedtls_sha256_init(&hash);ScopeExit release_hash([&]{mbedtls_sha256_free(&hash);});
    if(mbedtls_sha256_starts(&hash,0)!=0)status={"hash_failed","Download SHA-256 initialization"};
    while(status.ok()&&received<record.byte_length){
        if(operation->cancelled()||operation->expired()){status={"cancelled","Content download cancelled/deadline"};break;}
        const auto wanted=std::min<uint64_t>(buffer.size(),record.byte_length-received);
        int count=esp_http_client_read(client,reinterpret_cast<char*>(buffer.data()),wanted);
        if(count<=0){status={"content_truncated","HTTP content ended before declared length"};break;}
        if(mbedtls_sha256_update(&hash,buffer.data(),count)!=0){status={"hash_failed","Download SHA-256 update"};break;}
        status=importer_.chunk(request.key,record.path,received,buffer.data(),count,received+count==record.byte_length);
        received+=count;
    }
    if(status.ok()&&record.byte_length==0)status=importer_.chunk(request.key,record.path,0,nullptr,0,true);
    if(status.ok()){
        uint8_t extra;const int count=esp_http_client_read(client,reinterpret_cast<char*>(&extra),1);
        if(count!=0||!esp_http_client_is_complete_data_received(client))status={"content_length_mismatch","HTTP content grew or ended incompletely"};
    }
    uint8_t digest[32];if(status.ok()&&mbedtls_sha256_finish(&hash,digest)!=0)status={"hash_failed","Download SHA-256 finish"};
    esp_http_client_close(client);client.close();
    if(status.ok()){
        static const char hex[]="0123456789abcdef";std::string actual;for(auto byte:digest){actual+=hex[byte>>4];actual+=hex[byte&15];}
        if(actual!=record.sha256)status={"content_digest_mismatch","Downloaded content differs from manifest"};
    }
    return status;
}
Result<PackageBegin> PackageDownloader::download(const ContentDownload& request,std::optional<std::string> previous,const std::shared_ptr<Operation>& operation){
    auto reject=[](Status status){return Result<PackageBegin>::failure(failure(status));};
    if(!request.operator_authorized)return reject({"permission_denied","Explicit content source authorization required"});
    if(!network_.connected())return reject({"network_unavailable","Content download requires configured Wi-Fi station"});
    auto endpoint=validate_endpoint(request.base_url);if(!endpoint.ok())return reject(endpoint);
    if(request.base_url.find('?')!=std::string::npos)return reject({"content_source_invalid","Base URL must not contain a query"});
    auto manifest=decode_manifest(request.manifest_bytes,limits_);if(!manifest.ok)return Result<PackageBegin>::failure(manifest.error);
    uint64_t total=request.manifest_bytes.size();
    for(const auto& entry:manifest.value.files){if(entry.byte_length>limits_.max_package_bytes-total)return reject({"resource_limit","Content aggregate download size"});total+=entry.byte_length;}
    auto status=importer_.begin(request.key,request.revision,total,request.base_url,true);if(!status.ok())return reject(status);
    // The supplied manifest is source evidence, not a generated/example package.
    for(size_t cursor=0;status.ok()&&cursor<request.manifest_bytes.size();){const auto count=std::min<size_t>(16384,request.manifest_bytes.size()-cursor);
        status=importer_.chunk(request.key,"package.yaml",cursor,request.manifest_bytes.data()+cursor,count,cursor+count==request.manifest_bytes.size());cursor+=count;}
    for(const auto& record:manifest.value.files){if(!status.ok())break;status=file(request,record,operation);}
    if(!status.ok()){importer_.abort(request.key);return reject(status);}
    auto result=importer_.finish(request.key,std::move(previous));if(!result.ok)importer_.abort(request.key);return result;
}
}
