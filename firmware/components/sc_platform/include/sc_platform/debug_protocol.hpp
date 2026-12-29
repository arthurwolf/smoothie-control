#pragma once
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace smoothie_control::platform {
struct DebugInput { std::string kind,text; double x=0,y=0,delta=0; };
// Scheduler-owned. Buffers are supplied by the platform so target allocations
// can require PSRAM and fail without consuming the normal UI heap.
class DebugProtocol {
    static constexpr size_t bmp_chunk_bytes_=1152;
    struct Record {uint64_t sequence=0,at=0,duration=0,value=0;const char* kind="";};
    #if defined(ESP_PLATFORM) && !CONFIG_SC_DEBUG_TRACE
    std::array<Record,1> records_{}; // No full trace ring in a trace-disabled target.
#else
    std::array<Record,256> records_{};
#endif
    uint64_t sequence_=0,generation_=0;
    uint64_t asset_failure_count_=0,asset_failure_frame_=0,asset_failure_path_=0,asset_failure_code_=0;
    bool navigation_trace_=false;
    bool enabled_=false,tracing_=false,trace_available_=true,ready_=false,pointer_active_=false,cancel_pending_=false;
    bool snapshot_valid_=false;
    uint64_t admitting_request_id_=0;
    unsigned held_buttons_=0;bool button_cancel_pending_=false;
    unsigned width_=0,height_=0;size_t covered_=0;
    uint16_t *live_=nullptr,*snapshot_=nullptr;uint8_t* seen_=nullptr;
    static bool integer(const std::string& s,uint64_t& out){
        if(s.empty())return false;
        auto r=std::from_chars(s.data(),s.data()+s.size(),out);
        return r.ec==std::errc{}&&r.ptr==s.data()+s.size();
    }
    static bool number(const std::string& s,double& out){
        if(s.empty())return false;
        char* end=nullptr;out=std::strtod(s.c_str(),&end);
        return end==s.c_str()+s.size()&&std::isfinite(out)&&std::abs(out)<=32767;
    }
public:
    static size_t coverage_bytes(size_t pixels){return pixels/8+(pixels%8!=0);}
    static size_t capture_bytes(size_t pixels){return 2*sizeof(uint16_t)*pixels+coverage_bytes(pixels);}
    const uint16_t *completed_pixels(unsigned width,unsigned height) const {
        return ready_ && width_==width && height_==height ? live_ : nullptr;
    }
    bool folder_base64 = false;
    std::function<bool(const DebugInput&)> input;
    // Optional scheduler-owned capture-memory lease; absent means legacy eager capture.
    std::function<bool(bool)> capture;
    /** Console request id of the input being admitted; non-zero only while `input` runs, so a sink can attribute the event it queues. */
    uint64_t admitting_request_id()const{return admitting_request_id_;}
    // Platform console returns an OK/ERR body, or empty for unsupported.
    std::function<std::string(const std::vector<std::string>&)> console;
    std::function<std::string(const std::vector<std::string>&)> extension;
    /** Live physical-button diagnostics (raw GPIO levels, interrupt edge counts); body of the `buttons` reply. */
    std::function<std::string()> buttons;
    std::function<uint64_t()> clock=[] {return uint64_t(0);};
    void disable_input(){enabled_=false;cancel_pending_=cancel_pending_||pointer_active_;button_cancel_pending_=button_cancel_pending_||held_buttons_;settle_input();}
    void settle_input(){
        if(button_cancel_pending_){DebugInput cancel;cancel.kind="button-cancel";if(input&&input(cancel)){held_buttons_=0;button_cancel_pending_=false;}}
        if(!cancel_pending_)return;
        DebugInput cancel;cancel.kind="cancel";
        if(input&&input(cancel)){pointer_active_=false;cancel_pending_=false;}
    }
    void trace_available(bool value){trace_available_=value;if(!value)tracing_=false;}
    void start_navigation_trace(){if(trace_available_){navigation_trace_=true;tracing_=true;}}
    void attach(unsigned w,unsigned h,uint16_t* live,uint16_t* frozen,uint8_t* seen){
        width_=w;height_=h;live_=live;snapshot_=frozen;seen_=seen;covered_=0;ready_=false;snapshot_valid_=false;
        if(seen_)std::memset(seen_,0,coverage_bytes(size_t(w)*h));
    }
    void flush(int x1,int y1,int x2,int y2,const uint8_t* pixels){
        ready_=false;
        if(!live_||!seen_||!pixels||x1<0||y1<0||x2<x1||y2<y1||unsigned(x2)>=width_||unsigned(y2)>=height_)return;
        if(x1==0&&y1==0&&unsigned(x2)+1==width_&&unsigned(y2)+1==height_){
            const auto count=size_t(width_)*height_;
            std::memmove(live_,pixels,count*sizeof(*live_));
            std::memset(seen_,0xff,coverage_bytes(count));covered_=count;
            return;
        }
        // Once every pixel is known, further strips cannot change coverage.
        // Copy whole rows without rechecking the coverage bit of each pixel.
        if(covered_==size_t(width_)*height_){
            auto* dest=live_+size_t(y1)*width_+x1;
            const auto bytes=size_t(x2-x1+1)*sizeof(*live_);
            if(x1==0&&unsigned(x2)+1==width_){
                std::memmove(dest,pixels,bytes*size_t(y2-y1+1));
            }else{
                for(int y=y1;y<=y2;++y){
                    std::memmove(dest+size_t(y-y1)*width_,pixels,bytes);
                    pixels+=bytes;
                }
            }
            return;
        }
        for(int y=y1;y<=y2;++y)for(int x=x1;x<=x2;++x){
            const auto i=size_t(y)*width_+x;
            // LVGL RGB565 is host-endian; target is little-endian. memcpy
            // avoids alignment assumptions on partial draw buffers.
            std::memcpy(live_+i,pixels,2);pixels+=2;
            const auto mask=uint8_t(1u<<(i%8));
            if(!(seen_[i/8]&mask)){seen_[i/8]|=mask;++covered_;}
        }
    }
    void complete(bool last){if(last&&live_&&covered_==size_t(width_)*height_)ready_=true;}
    void fail_frame(){ready_=false;covered_=0;if(seen_)std::memset(seen_,0,coverage_bytes(size_t(width_)*height_));}
    void record(uint64_t at,const char* kind,uint64_t duration=0,uint64_t value=0){
        // Scheduler-owned diagnostic status, separate from the opt-in trace.
        // Four integers retain the latest failure without paths or payloads,
        // allocation, frame-by-frame repetition, or a startup timing window.
        if(std::strcmp(kind,"asset_failed")==0){
            ++asset_failure_count_;asset_failure_frame_=value;
            asset_failure_path_=0;asset_failure_code_=0;
        }else if(std::strcmp(kind,"asset_path_hash")==0)asset_failure_path_=value;
        else if(std::strcmp(kind,"asset_code_hash")==0)asset_failure_code_=value;
        if(!tracing_||!trace_available_)return;
        // Filter before assigning sequence numbers: omissions are intentional,
        // while actual ring loss remains detectable by the normal log cursor.
        if(navigation_trace_ && std::strncmp(kind,"nav_heap_",9)==0)return;
        if(navigation_trace_ && std::strncmp(kind,"frame_",6)!=0 &&
           std::strncmp(kind,"scene_",6)!=0 && std::strncmp(kind,"core_",5)!=0 &&
           std::strncmp(kind,"navigate",8)!=0 && std::strncmp(kind,"nav_",4)!=0 &&
           std::strncmp(kind,"asset_",6)!=0 &&
           std::strncmp(kind,"title_",6)!=0 &&
           std::strcmp(kind,"flush_failed")!=0 && std::strcmp(kind,"storage_read")!=0 &&
           std::strcmp(kind,"content_decode")!=0 && std::strcmp(kind,"activate")!=0 &&
           std::strcmp(kind,"input_admitted")!=0 && std::strcmp(kind,"input_dispatch")!=0)return;
        const auto seq=++sequence_;records_[(seq-1)%records_.size()]={seq,at,duration,value,kind};
    }
    // max_line is 256 on the serial link; the HTTP console passes a larger bound for base64 file chunks.
    std::string command(const std::string& line,size_t max_line=256){
        if(line.size()>max_line||line.find_first_of("\r\n")!=std::string::npos)return "SCDBG1 0 ERR syntax\n";
        // A web upload can carry 2 KiB of base64. Copy each token just once,
        // without duplicating the whole request in a stream buffer.
        std::vector<std::string> args;
        args.reserve(7);
        constexpr auto whitespace = " \t\v\f";
        size_t start = line.find_first_not_of(whitespace);
        while (start != std::string::npos) {
            // Text is one argument, including internal and trailing whitespace.
            const bool text = args.size() == 3 && args[1] == "input" && args[2] == "text";
            const size_t end = text ? std::string::npos : line.find_first_of(whitespace, start);
            args.emplace_back(line, start, end - start);
            if (end == std::string::npos) break;
            start = line.find_first_not_of(whitespace, end);
        }
        uint64_t id=0;
        if(args.size()<2||!integer(args[0],id)||!id)return "SCDBG1 0 ERR syntax\n";
        const auto prefix="SCDBG1 "+std::to_string(id);
        auto ok=[&](const std::string& value=""){return prefix+" OK"+(value.empty()?"":" "+value)+"\n";};
        auto error=[&](const char* value){return prefix+" ERR "+value+"\n";};
        const auto& op=args[1];
        if(op=="asset-status"&&args.size()==2)return ok(
            "count="+std::to_string(asset_failure_count_)+" frame="+std::to_string(asset_failure_frame_)+
            " path_hash="+std::to_string(asset_failure_path_)+" code_hash="+std::to_string(asset_failure_code_));
        if(op=="buttons"&&args.size()==2)return buttons?ok(buttons()):error("unsupported");
        if(op=="hello"&&args.size()==2)return ok("1 input="+std::to_string(enabled_)+" trace="+std::to_string(tracing_)+" trace_available="+std::to_string(trace_available_)+" pixels="+std::to_string(live_!=nullptr)+(folder_base64 ? " folder_b64=108" : ""));
        if(op=="trace"&&args.size()==3&&args[2]=="navigation"){
            if(!trace_available_)return error("unavailable");
            start_navigation_trace();return ok();
        }
        if((op=="enable"||op=="trace")&&args.size()==3&&(args[2]=="0"||args[2]=="1")){
            if(op=="enable"){
                if(args[2]=="0"){disable_input();if(cancel_pending_||button_cancel_pending_)return error("busy");}
                else {settle_input();if(cancel_pending_||button_cancel_pending_)return error("busy");enabled_=true;}
            }
            else {if(!trace_available_)return error("unavailable");navigation_trace_=false;tracing_=args[2]=="1";}
            return ok();
        }
        if(op=="capture"&&args.size()==3&&(args[2]=="0"||args[2]=="1")){
            if(!capture)return error("unsupported");
            return capture(args[2]=="1")?ok():error("unavailable");
        }
        if(op=="snapshot"&&args.size()==2){
            if(!ready_||!snapshot_)return error("not_ready");
            if(capture)capture(true);
            std::memcpy(snapshot_,live_,size_t(width_)*height_*2);++generation_;snapshot_valid_=true;
            return ok(std::to_string(generation_)+" "+std::to_string(width_)+" "+std::to_string(height_));
        }
        if(op=="pixels"&&args.size()==5){
            uint64_t gen=0,offset=0,count=0;
            if(!integer(args[2],gen)||!integer(args[3],offset)||!integer(args[4],count)||!count||count>128)return error("range");
            if(!snapshot_valid_||!generation_||gen!=generation_)return error("stale");
            const uint64_t total=uint64_t(width_)*height_;
            if(offset>=total||count>total-offset)return error("range");
            if(capture)capture(true);
            static constexpr char hex[]="0123456789abcdef";std::string data;data.reserve(count*4);
            for(size_t i=offset;i<offset+count;++i){const auto p=snapshot_[i];for(int shift=12;shift>=0;shift-=4)data+=hex[(p>>shift)&15];}
            return ok(data);
        }
        // Independently decodable base64 chunks of a top-down 24-bit BMP.
        // Generating bytes on demand avoids a third full framebuffer.
        if(op=="bmp"&&args.size()==5){
            uint64_t gen=0,offset=0,count=0;
            if(!integer(args[2],gen)||!integer(args[3],offset)||!integer(args[4],count)||!count||count>bmp_chunk_bytes_)return error("range");
            if(!snapshot_valid_||!generation_||gen!=generation_)return error("stale");
            const uint32_t stride=(width_*3+3)&~3u,total=54+stride*height_;
            if(offset>=total||count>total-offset)return error("range");
            if(capture)capture(true);
            std::array<uint8_t,54> header{};
            auto word=[&](unsigned at,uint32_t value){for(unsigned j=0;j<4;++j)header[at+j]=uint8_t(value>>(8*j));};
            header[0]='B';header[1]='M';word(2,total);word(10,54);word(14,40);word(18,width_);word(22,uint32_t(-int32_t(height_)));header[26]=1;header[28]=24;word(34,stride*height_);
            // Start at any byte, including a partial pixel or row padding. Advance
            // linearly so a transfer reads each RGB565 word once from external RAM.
            const uint32_t first = offset < header.size() ? 0 : uint32_t(offset - header.size());
            uint32_t column = first % stride;
            size_t pixel = (first / stride) * width_ + column / 3;
            uint32_t channel = column % 3;
            uint32_t cursor = uint32_t(offset);
            uint16_t color = 0;
            auto next_byte = [&]() -> uint8_t {
                const uint32_t position = cursor++;
                if (position < header.size()) return header[position];
                if (column == stride) {
                    column = 0;
                    channel = 0;
                }
                if (column++ >= uint32_t(width_) * 3) return 0;
                if (!channel || position == offset) color = snapshot_[pixel];
                if (channel == 0) {
                    ++channel;
                    const auto blue = color & 31;
                    return uint8_t((blue << 3) | (blue >> 2));
                }
                if (channel == 1) {
                    ++channel;
                    const auto green = (color >> 5) & 63;
                    return uint8_t((green << 2) | (green >> 4));
                }
                channel = 0;
                ++pixel;
                const auto red = color >> 11;
                return uint8_t((red << 3) | (red >> 2));
            };
            static constexpr char alphabet[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
            // Emit into the final framed response. On a maximum-size chunk
            // this avoids holding extra copies of the 1536 encoded bytes.
            std::string data;
            data.reserve(prefix.size() + 5 + (count + 2) / 3 * 4);
            data.append(prefix).append(" OK ");
            for (size_t i = 0; i < count; i += 3) {
                uint32_t bits = uint32_t(next_byte()) << 16;
                if (i + 1 < count) bits |= uint32_t(next_byte()) << 8;
                if (i + 2 < count) bits |= next_byte();
                data += alphabet[bits >> 18];
                data += alphabet[(bits >> 12) & 63];
                data += i + 1 < count ? alphabet[(bits >> 6) & 63] : '=';
                data += i + 2 < count ? alphabet[bits & 63] : '=';
            }
            data += '\n';
            return data;
        }
#if !defined(ESP_PLATFORM) || CONFIG_SC_BOARD_EMULATED
        const bool batch=op=="log-batch";
#else
        constexpr bool batch=false;
#endif
        if((op=="log"||batch)&&args.size()==3){
            if(!trace_available_)return error("unavailable");
            uint64_t cursor=0;if(!integer(args[2],cursor))return error("range");
            const uint64_t oldest=sequence_>=records_.size()?sequence_-records_.size()+1:1;
            if(!cursor){if(oldest>1)return ok("lost "+std::to_string(oldest));cursor=oldest;}
            if(cursor<oldest)return ok("lost "+std::to_string(oldest));
            if(cursor>sequence_)return ok("end "+std::to_string(sequence_+1));
            auto format=[](const Record& r){
                return std::to_string(r.sequence)+" "+std::to_string(r.at)+" "+r.kind+" "+std::to_string(r.duration)+" "+std::to_string(r.value);
            };
            auto data=format(records_[(cursor-1)%records_.size()]);
            // A scheduler turn sees a stable window. Stay below the screenshot
            // response size without pausing recording during the UART transfer.
            if(batch)for(unsigned n=1;n<16 && cursor<sequence_;++n){
                auto next=format(records_[cursor%records_.size()]);
                if(data.size()+1+next.size()>1152)break;
                data+='|';data+=next;++cursor;
            }
            return ok(data);
        }
        if(op=="input"&&args.size()>=3){
            if(!enabled_)return error("disabled");
            DebugInput event;event.kind=args[2];const size_t n=args.size();
            const bool simple=event.kind=="activate"||event.kind=="back"||event.kind=="next"||event.kind=="previous"||event.kind=="cancel"||event.kind=="up"||event.kind=="down-direction"||event.kind=="left"||event.kind=="right";
            if(simple){if(n!=3)return error("syntax");}
            else if(event.kind=="button-down"||event.kind=="button-up"){
                if(n!=4||(args[3]!="boot"&&args[3]!="pwr"))return error("syntax");
                event.text=args[3];
            }else if(event.kind=="down"||event.kind=="move"||event.kind=="up-pointer"){
                if(n!=5||!number(args[3],event.x)||!number(args[4],event.y)||event.x<0||event.y<0||event.x>=width_||event.y>=height_)return error("range");
            }else if(event.kind=="adjust"){
                if(n!=4||!number(args[3],event.delta))return error("range");
            }else if(event.kind=="scroll"){
                if(n!=5||!number(args[3],event.x)||!number(args[4],event.y))return error("range");
            }else if(event.kind=="joystick"){
                // Normalized stick position after calibration/deadzone, -1..1 per axis (the emulated board has no ADC).
                if(n!=5||!number(args[3],event.x)||!number(args[4],event.y)||event.x<-1||event.x>1||event.y<-1||event.y>1)return error("range");
            }else if(event.kind=="key"||event.kind=="text"){
                if(n!=4)return error("syntax");
                event.text=std::move(args[3]);
            }else return error("unsupported");
            admitting_request_id_=id;
            const bool admitted=input&&input(event);
            admitting_request_id_=0;
            if(!admitted)return error("busy");
            if(event.kind=="button-down")held_buttons_|=event.text=="boot"?1:2;
            if(event.kind=="button-up")held_buttons_&=~(event.text=="boot"?1u:2u);
            if(event.kind=="down")pointer_active_=true;
            if(event.kind=="up-pointer"||event.kind=="cancel")pointer_active_=false;
            record(clock(),"input_admitted",0,id);return ok();
        }
        // Bare file-shell verbs ("ls /", "df") are accepted as shorthand for "fs ls /", "fs df".
        // `reboot rescue` and `reboot download` are the composite console's own recovery commands, never file-shell verbs.
        const bool console_reboot=args.size()==3&&args[1]=="reboot"&&(args[2]=="rescue"||args[2]=="download");
        if(args.size()>=2&&args[1]!="fs"&&!console_reboot){
            static const char* const verbs[]={"ls","stat","df","cat","put","mkdir","rm","rmdir","mv","cp","crc","close","settime","ota","ota-status","ota-reboot","reboot"};
            for(const char* v:verbs)if(args[1]==v){args.insert(args.begin()+1,"fs");break;}
        }
        if(console){const auto body=console(args);if(!body.empty())return prefix+" "+body+"\n";}
        if(extension){const auto body=extension(args);if(!body.empty())return prefix+" "+body+"\n";}
        return error("unsupported");
    }
};
}
