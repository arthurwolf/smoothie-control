#include "sc_platform/sd_font_validation.hpp"
#include "sd_font_decoder.hpp"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>
using namespace smoothie_control::platform::sd_fonts;
int main(int argc,char **argv) {
    if(argc!=2)return 2;
    unsigned checks=0;
    auto check=[&](bool ok,const char *message){++checks;if(!ok){std::cerr<<message<<'\n';std::exit(1);}};
    for(unsigned size:{12,14,16,18,20,22,24,28,32}) {
        std::ifstream in(std::string(argv[1])+"/montserrat-"+std::to_string(size)+".bin",std::ios::binary);
        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)),{});
        check(valid_generated_font(bytes.data(),bytes.size(),size),"generated font rejected");
        font_decoder_test::fail_allocation=true;
        check(decode_generated_font(bytes.data())==nullptr,"allocation failure admitted");
        check(font_decoder_test::live==0,"failed allocation leaked");
        font_decoder_test::fail_allocation=false;
        auto *face=decode_generated_font(bytes.data());
        check(face!=nullptr,"generated font decode failed");
        check(face->font.dsc==&face->descriptor && face->font.line_height>0,"font descriptor invalid");
        check(face->descriptor.cmaps==face->cmaps && face->descriptor.cmap_num==2,"character maps invalid");
        destroy_decoded_font(face);
        check(font_decoder_test::live==0,"decoded face leaked");
    }
    destroy_decoded_font(nullptr);
    check(font_decoder_test::live==0,"null destroy changed ownership");
    std::cout<<"{\"type\":\"result\",\"suite\":\"sd_font_decoder\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";
}
