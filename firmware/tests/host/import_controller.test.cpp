#include "sc_platform/import_command_controller.hpp"
#include <cassert>
#include <openssl/evp.h>
using namespace smoothie_control::platform;
namespace smoothie_control::platform {
std::string sha256_hex(const uint8_t* bytes, size_t size) {
    unsigned char digest[32]; unsigned length=0;
    if (EVP_Digest(bytes,size,digest,&length,EVP_sha256(),nullptr)!=1 || length!=32) return {};
    const char* hex="0123456789abcdef"; std::string result;
    for (auto value:digest) { result+=hex[value>>4]; result+=hex[value&15]; }
    return result;
}
}
int main() {
    unsigned submitted = 0;
    ImportCommandController controller([&](const ImportWireRequest&) { ++submitted; return true; });
    const std::vector<std::string> begin={"1","sd-import","begin","7","1","test","10"};
    assert(controller.command(begin)=="ERR disabled");
    assert(controller.command({"1","sd-import","state"})=="ERR disabled");
    assert(controller.command({"2","sd-import","enable"})=="OK enabled");
    assert(controller.command({"2","sd-import","state"})=="OK last=0 active=0");
    assert(controller.command(begin)=="OK pending");
    assert(controller.command({"2","sd-import","state"})=="OK last=0 active=7");
    assert(controller.command(begin)=="OK pending");
    assert(submitted==1);
    assert(controller.command({"3","sd-import","begin","7","1","other","10"})=="ERR conflict");
    assert(controller.command({"4","sd-import","status","7","1"})=="OK pending");
    assert(controller.complete(7,1,"ok"));
    assert(controller.command({"5","sd-import","status","7","1"})=="OK complete result=ok");
    assert(controller.command({"6","sd-import","ack","7","1"})=="OK acknowledged");
    assert(controller.command(begin)=="ERR replay");
    assert(submitted==1);
    const std::vector<std::string> fragment={"7","sd-import","path-fragment","7","2","0","612f62"};
    assert(controller.command(fragment)=="OK pending");
    assert(controller.command(fragment)=="OK pending");
    assert(submitted==2);
    assert(controller.command({"8","sd-import","path-fragment","7","2","0","612f63"})=="ERR conflict");
    assert(controller.complete(7,2,"ok"));
    assert(controller.command(fragment)=="OK complete result=ok");
    assert(controller.command({"9","sd-import","path-begin","7","3","3"})=="OK pending");
    assert(controller.complete(7,3,"ok"));
    assert(controller.command({"10","sd-import","chunk","7","4","0","1","616263"})=="OK pending");
    assert(controller.command({"11","sd-import","chunk","7","4","0","0","616263"})=="ERR conflict");
    assert(controller.complete(7,4,"ok"));
    assert(controller.command({"12","sd-import","publish","7","5"})=="OK pending");
    assert(controller.complete(7,5,"ok"));
    assert(controller.command({"20","sd-import","begin","7","6","other","10"})=="ERR closed");
    assert(controller.command({"13","sd-import","ack","7","2"})=="OK acknowledged");
    assert(controller.command({"14","sd-import","ack","7","3"})=="OK acknowledged");
    assert(controller.command({"15","sd-import","ack","7","4"})=="OK acknowledged");
    assert(controller.command({"16","sd-import","ack","7","5"})=="OK acknowledged");
    assert(controller.command({"16","sd-import","state"})=="OK last=7 active=0");
    assert(controller.command(begin)=="ERR replay");
    assert(controller.command({"17","sd-import","begin","8","1","next","10"})=="OK pending");
    assert(controller.complete(8,1,"ok"));
    assert(controller.command({"18","sd-import","ack","8","1"})=="OK acknowledged");
    assert(controller.command({"19","sd-import","abort","8","2"})=="OK pending");
    const unsigned before_retry=submitted;
    assert(controller.command({"19","sd-import","abort","8","2"})=="OK pending");
    assert(submitted==before_retry);
    assert(controller.complete(8,2,"ok"));
    assert(controller.command({"19","sd-import","abort","8","2"})=="OK complete result=ok");
    assert(controller.command({"19","sd-import","begin","8","3","other","10"})=="ERR closed");
    assert(controller.command({"20","sd-import","ack","8","2"})=="OK acknowledged");
    assert(controller.command({"21","sd-import","begin","9","1","retry","10"})=="OK pending");

    unsigned font_submissions=0;
    ImportCommandController font_controller([&](const ImportWireRequest&) { ++font_submissions; return true; },true);
    assert(font_controller.command({"1","sd-import","enable"})=="OK enabled");
    const std::vector<std::string> font_begin={"1","sd-import","font-begin","30","1","12","1024",std::string(64,'a'),std::string(32,'b')};
    assert(controller.command(font_begin)=="ERR unsupported");
    assert(font_controller.command(font_begin)=="OK pending");
    assert(font_controller.command(font_begin)=="OK pending" && font_submissions==1);
    auto changed=font_begin; changed[7]=std::string(64,'c');
    assert(font_controller.command(changed)=="ERR conflict");
    changed=font_begin; changed[8]=std::string(32,'c');
    assert(font_controller.command(changed)=="ERR conflict");
    changed=font_begin; changed[5]="14";
    assert(font_controller.command(changed)=="ERR conflict");
    changed=font_begin; changed[6]="1025";
    assert(font_controller.command(changed)=="ERR conflict");
    assert(font_controller.command({"1","sd-import","begin","31","1","other","10"})=="ERR busy");
    assert(font_controller.complete(30,1,"ok"));
    assert(font_controller.command({"1","sd-import","ack","30","1"})=="OK acknowledged");
    assert(font_controller.command({"1","sd-import","font-chunk","30","2","0","616263"})=="OK pending");
}
