#include "sc_platform/endpoint.hpp"
#include <iostream>
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
int main(){
    for(auto url:{"http://smoothie.local","http://host/path@name?q=%20","https://192.0.2.1:443/command","http://host?query=1","https://[2001:db8::1]:8443/path"})CHECK(validate_endpoint(url).ok());
    for(auto url:{"ws://host/socket","wss://[::1]/socket"})CHECK(validate_endpoint(url,true).ok());
    for(auto url:{"","://host","ftp://host","http://","http://user:pass@host","http://host/#fragment","http://host/space here","http://host/\nline","http://:80/path","http://?query=1","http://[invalid]/path","http://[abcd]/path","http://[1:2:3]/path","http://host/%zz","http://host/%","http://host:garbage/path","http://host:0/path","http://host:65536/path","http://host/\x01""control","http://host/\x7f""control","http://host\\other/path","http://[::1/path"})CHECK(!validate_endpoint(url).ok());
    CHECK(!validate_endpoint("http://host",true).ok());CHECK(!validate_endpoint("ws://host").ok());CHECK(!validate_endpoint(std::string("http://host\0/path",17)).ok());CHECK(!validate_endpoint("http://"+std::string(2048,'h')).ok());
    std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_endpoints\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
