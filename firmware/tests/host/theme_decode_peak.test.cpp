// Reports the peak live heap of decode_theme for the built-in themes, so small targets (ESP32-C6, no PSRAM) can be sized from a measurement.
#include <smoothie_control/core.hpp>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <iterator>
#include <malloc.h>
#include <new>
static long live = 0, peak = 0, calls = 0;
void* operator new(std::size_t n){void* p=std::malloc(n);if(!p)throw std::bad_alloc();live+=long(malloc_usable_size(p));calls++;if(live>peak)peak=live;return p;}
void operator delete(void* p) noexcept{if(!p)return;live-=long(malloc_usable_size(p));std::free(p);}
void operator delete(void* p,std::size_t) noexcept{operator delete(p);}
int main(){
    int bad=0;
    {
        std::ifstream in("demos/3d-printer/package.yaml",std::ios::binary);
        smoothie_control::Bytes bytes((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        long base=live;peak=live;calls=0;
        auto r=smoothie_control::decode_package_metadata(bytes,smoothie_control::Limits{});
        std::printf("package.yaml metadata: bytes=%zu ok=%d peak_over_base=%ld allocations=%ld retained=%ld\n",bytes.size(),int(r.ok),peak-base,calls,live-base);
        if(!r.ok){std::printf("  error: %s\n",r.error.message.c_str());bad=1;}
    }
    for(const char* name:{"themes/light.yaml","themes/material-dark.yaml","themes/light.yaml#no-components","themes/material-dark.yaml#no-components"}){
        std::string path(name);bool strip=path.find("#no-components")!=std::string::npos;if(strip)path=path.substr(0,path.find('#'));
        std::ifstream in(path,std::ios::binary);
        smoothie_control::Bytes bytes((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        if(strip){std::string text(bytes.begin(),bytes.end());auto at=text.find("\ncomponents:");if(at!=std::string::npos){auto next=text.find("\n",at+1);(void)next;size_t end=text.size();for(size_t i=at+1;i<text.size();){size_t nl=text.find('\n',i);if(nl==std::string::npos)break;i=nl+1;if(i<text.size()&&text[i]!=' '&&text[i]!='#'&&text[i]!='\n'){end=i;break;}}text.erase(at+1,end-(at+1));}bytes.assign(text.begin(),text.end());}
        smoothie_control::Limits limits;
        limits.max_nodes=1024;
        long base=live;peak=live;calls=0;
        auto r=smoothie_control::decode_theme(bytes,limits,name);
        std::printf("%s: bytes=%zu ok=%d peak_over_base=%ld allocations=%ld retained=%ld\n",name,bytes.size(),int(r.ok),peak-base,calls,live-base);
        if(!r.ok){std::printf("  error: %s\n",r.error.message.c_str());bad=1;}
    }
    return bad;
}
