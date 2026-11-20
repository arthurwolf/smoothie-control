#include "sc_platform/screen_cache_pipeline.hpp"
#include <cassert>
#include <map>
#include <iostream>
#include <stdexcept>
using namespace smoothie_control;
using namespace smoothie_control::platform;
int main() {
    ScreenCacheKey key{};key.fill(7);
    std::map<std::pair<std::string,size_t>,Bytes> files;
    ScreenCachePipeline cache(key,"engine",4096,
        [&](const std::string& name,size_t index,Bytes& out){auto i=files.find({name,index});if(i==files.end())return false;out=i->second;return true;},
        [&](const std::string& name,const Bytes& value){files[{name,0}]=value;return true;});
    FileRecord declared{"home.yaml",3,std::string(64,'a'),"text/yaml"};
    FileInfo verified{"home.yaml",declared.sha256,3,Bytes{1,2,3}};
    Bytes envelope{4,5,6},out;
    assert(!cache.load("rev",declared,verified,out));
    assert(cache.publish("rev",declared,verified,envelope));
    assert(cache.load("rev",declared,verified,out) && out==envelope);
    auto changed=verified;changed.sha256=std::string(64,'b');
    assert(!cache.load("rev",declared,changed,out) && out.empty());
    assert(!cache.publish("rev",declared,changed,envelope));
    changed=verified;changed.document.pop_back();
    assert(!cache.load("rev",declared,changed,out) && out.empty());
    auto first=files.begin();files[{first->first.first,1}]=first->second;first->second.back()^=1;
    assert(cache.load("rev",declared,verified,out) && out==envelope);
    files.erase({first->first.first,1});
    assert(!cache.load("rev",declared,verified,out) && out.empty());
    assert(!cache.load("other",declared,verified,out) && out.empty());
    ScreenCachePipeline read_only(key,"engine",4096,
        [&](const std::string&,size_t,Bytes&){return false;},
        [&](const std::string&,const Bytes&){return false;});
    assert(!read_only.publish("rev",declared,verified,envelope));
    ScreenCachePipeline broken(key,"engine",4096,
        [&](const std::string&,size_t,Bytes&)->bool{throw std::runtime_error("read");},
        [&](const std::string&,const Bytes&)->bool{throw std::runtime_error("write");});
    assert(!broken.load("rev",declared,verified,out) && out.empty());
    assert(!broken.publish("rev",declared,verified,envelope));
    std::cout<<"{\"type\":\"result\",\"suite\":\"screen_cache_pipeline\",\"status\":\"passed\"}\n";
}
