#pragma once
#include "content_update.hpp"
#include "transport.hpp"
namespace smoothie_control::platform {
struct ContentDownload {
    RequestKey key;std::string revision,base_url;
    Bytes manifest_bytes;
    bool operator_authorized=false;
};
// Explicit destination, verified manifest inventory, bounded GET streaming.
// Does not discover endpoints, publish content or execute downloaded programs.
class PackageDownloader {
    ContentImport& importer_;Network& network_;Limits limits_;
    Status file(const ContentDownload&,const FileRecord&,const std::shared_ptr<Operation>&);
public:
    PackageDownloader(ContentImport& importer,Network& network,Limits limits):importer_(importer),network_(network),limits_(limits){}
    Result<PackageBegin> download(const ContentDownload&,std::optional<std::string> previous,const std::shared_ptr<Operation>&);
};
}
