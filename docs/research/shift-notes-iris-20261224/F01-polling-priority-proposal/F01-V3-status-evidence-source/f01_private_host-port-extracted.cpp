// Exact private host URL parsing block; no host startup or connection.
#include <string>
#include <vector>
#include <cassert>
#include <iostream>
bool port_valid(const std::string& address) {
    const std::vector<std::string> args(10,"");
    auto bind=args; bind.push_back(address);
    const auto& original=bind;
            const std::string prefix="ws://127.0.0.1:", suffix="/command";
            const auto& url=original[10];
            const bool shape=url.size()>prefix.size()+suffix.size() && url.rfind(prefix,0)==0 &&
                url.compare(url.size()-suffix.size(),suffix.size(),suffix)==0;
            const auto digits=shape?url.substr(prefix.size(),url.size()-prefix.size()-suffix.size()):std::string{};
            unsigned port=0;
            bool valid_port=!digits.empty() && digits.size()<=5 && digits.front()!='0';
            for(char c:digits) {if(c<'0'||c>'9'){valid_port=false;break;}port=port*10+unsigned(c-'0');}
            valid_port=valid_port&&port>0&&port<=65535;
    return valid_port;
}
int main(){
 for(const auto& a:{"ws://127.0.0.1:1/command","ws://127.0.0.1:65535/command","ws://127.0.0.1:20352/command"})assert(port_valid(a));
 for(const auto& a:{"ws://127.0.0.1:0/command","ws://127.0.0.1:65536/command","ws://127.0.0.1:020352/command","ws://127.0.0.1:/command","ws://127.0.0.1:20352/command/","ws://127.0.0.2:20352/command","ws://localhost:20352/command","ws://127.0.0.1:+1/command","ws://127.0.0.1:2x/command","ws://127.0.0.1:123456789/command"})assert(!port_valid(a));
 std::cout<<"exact host port parser: 13 isolated cases passed\n";
}
