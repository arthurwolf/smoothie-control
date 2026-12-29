#include "sc_platform/sd_font_validation.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>
using smoothie_control::platform::sd_fonts::valid_generated_font;
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    unsigned checks=0;
    auto check=[&](bool condition, const char* name){++checks;if(!condition){std::cerr<<name<<"\n";std::exit(1);}};
    check(smoothie_control::platform::sd_fonts::validate_generated_font_file(nullptr,12)==
          smoothie_control::platform::sd_fonts::FontFileValidation::io_error,"null file admitted");
    for (unsigned size : {12,14,16,18,20,22,24,28,32}) {
        std::ifstream input(std::string(argv[1])+"/montserrat-"+std::to_string(size)+".bin",std::ios::binary);
        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(input)),{});
        check(!bytes.empty(),"generated font not readable");
        auto valid=[&](const auto& data){return valid_generated_font(data.data(),data.size(),size);};
        check(valid(bytes),"generated font rejected");
        size_t reads = 0, bytes_read = 0;
        auto stream_valid=[&](const auto& data, bool fail_reads=false){
            return smoothie_control::platform::sd_fonts::valid_generated_font_stream(
                data.size(),size,[&](size_t offset,uint8_t* out,size_t count){
                    if(fail_reads || offset>data.size() || count>data.size()-offset)return false;
                    ++reads;
                    bytes_read += count;
                    std::copy_n(data.data()+offset,count,out);return true;
                });
        };
        check(stream_valid(bytes),"streamed generated font rejected");
        std::cout << "{\"type\":\"result\",\"suite\":\"font_stream_reads\",\"size_px\":" << size
                  << ",\"file_bytes\":" << bytes.size() << ",\"reads\":" << reads
                  << ",\"bytes_read\":" << bytes_read << "}" << std::endl;
        // Allow extra sector visits at table boundaries, but never regress
        // to an index read and a glyph read for every character.
        check(reads <= 2 * ((bytes.size()+511)/512) + 16, "excessive font reads");
        const std::string path=std::string(argv[1])+"/montserrat-"+std::to_string(size)+".bin";
        FILE* file=std::fopen(path.c_str(),"rb");
        check(file!=nullptr,"generated font file open failed");
        check(smoothie_control::platform::sd_fonts::validate_generated_font_file(file,size)==
              smoothie_control::platform::sd_fonts::FontFileValidation::valid,"file font rejected");
        check(smoothie_control::platform::sd_fonts::validate_generated_font_file(file,size+1)==
              smoothie_control::platform::sd_fonts::FontFileValidation::invalid,"file wrong size admitted");
        check(std::fputc('X',file)==EOF,"read-only file accepted a write");
        check(smoothie_control::platform::sd_fonts::validate_generated_font_file(file,size)==
              smoothie_control::platform::sd_fonts::FontFileValidation::io_error,"file stream error admitted");
        std::fclose(file);
        check(!stream_valid(bytes,true),"streamed read failure admitted");
        check(!smoothie_control::platform::sd_fonts::valid_generated_font_stream(
            bytes.size(),size,[&](size_t offset,uint8_t* out,size_t count){
                if(offset>=512 || count>bytes.size()-offset)return false;
                std::copy_n(bytes.data()+offset,count,out);return true;
            }),"streamed later read failure admitted");
        check(!valid_generated_font(bytes.data(),bytes.size(),size+1),"wrong size admitted");
        auto read32=[&](size_t at){return size_t(bytes[at]) | size_t(bytes[at+1])<<8 | size_t(bytes[at+2])<<16 | size_t(bytes[at+3])<<24;};
        const size_t cmap=48,loca=cmap+read32(cmap),glyf=loca+read32(loca),kern=glyf+read32(glyf);
        auto damaged=bytes;damaged[cmap+22]=0xff;damaged[cmap+23]=0xff;check(!valid(damaged),"invalid glyph map admitted");
        damaged=bytes;for(size_t j=0;j<4;++j)damaged[loca+8+j]=0xff;check(!valid(damaged),"invalid glyph count admitted");
        damaged=bytes;for(size_t j=0;j<4;++j)damaged[loca+16+j]=0;check(!valid(damaged),"reversed glyph offset admitted");
        damaged=bytes;damaged[kern+16]=0xff;check(!valid(damaged),"invalid kern class admitted");
        check(!stream_valid(damaged),"streamed invalid kern class admitted");
        damaged=bytes;damaged.pop_back();check(!valid(damaged),"truncated font admitted");
        check(!stream_valid(damaged),"streamed truncated font admitted");
    }
    std::cout << "{\"type\":\"result\",\"suite\":\"sd_font_validation\",\"checks\":" << checks << ",\"status\":\"passed\"}\n";
}
