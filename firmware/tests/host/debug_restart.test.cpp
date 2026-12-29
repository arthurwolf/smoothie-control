#include "sc_platform/debug.hpp"
#include "sc_platform/usb_device.hpp"
#include <esp_timer.h>
#include <nvs.h>
#include <cassert>
#include <deque>
#include <iostream>
#include <string>
#include <vector>

namespace {
std::deque<uint8_t> receive;
std::string sent;
size_t write_limit=4096;
bool drained=false,fail_prepare=false,connected=true;
unsigned prepared=0,restarted=0,forced=0;
uint32_t output_epoch=0,discard_epoch=0;
std::vector<std::string> order;
struct Restarted {};
}
void esp_restart(){++restarted;order.push_back("restart");throw Restarted{};}
void host_register_write(unsigned address,unsigned value){assert(address==1&&value==2);++forced;order.push_back("download");}
namespace smoothie_control::platform {
std::string host_boot_trace_error;
static void (*detach_handler)()=nullptr;
void usb_device_set_dfu_handler(void (*handler)()){detach_handler=handler;}
Status usb_device_start(){assert(detach_handler);return {};}
void usb_device_stop(){}
int usb_device_read(uint8_t* bytes,size_t count,uint32_t epoch){
    if (!connected || epoch != output_epoch) return 0;
    count=std::min(count,receive.size());
    for (size_t i=0;i<count;++i) { bytes[i]=receive.front(); receive.pop_front(); }
    return int(count);
}
int usb_device_write(const uint8_t* bytes,size_t count,uint32_t epoch){
    if (!connected || epoch != output_epoch) return 0;
    count=std::min(count,write_limit);
    sent.append(reinterpret_cast<const char*>(bytes),count);
    return int(count);
}
bool usb_device_connected(){return connected;}
bool usb_device_output_drained(){return drained;}
uint32_t usb_device_output_epoch(){return output_epoch;}
uint32_t usb_device_output_discard_epoch(){return discard_epoch;}
Status usb_device_prepare_restart(){++prepared;order.push_back("prepare");return fail_prepare?Status::failure("usb_detach_failed","test detach failure"):Status{};}
void recovery_host_heartbeat(){}
bool recovery_usb_heartbeat_recent(){return true;}
}
using namespace smoothie_control::platform;
bool poll(){try{debug_poll();return false;}catch(const Restarted&){return true;}}
void feed(const std::string& command){
    for(uint8_t byte:std::string(1,char(2))+"1 "+command+"\n")receive.push_back(byte);
    for(unsigned i=0;i<4;++i)assert(!poll());
}
int main(int argc,char** argv){
    assert(argc==2);
    const std::string scenario=argv[1];
    const bool download=scenario=="download"||scenario=="download-error";
    const bool leaving=scenario=="maintenance-off";
    const bool rescue=scenario=="rescue";
    const bool partial=scenario=="partial"||scenario=="partial-missed-disconnect"||scenario=="zero-missed-disconnect";
    fail_prepare=scenario=="maintenance-error"||scenario=="download-error";
    nvs_double::records["1:maintenance"]={uint8_t(download||leaving)};
    debug_start(0,0,[](smoothie_control::InputEvent){return true;});
    if(scenario=="storage"){
        // `storage` reports the composition's provider (interface flash + MTP); without one it says so. No
        // volume handoff subcommands remain (USB file access is MTP).
        // A second line may have been prefetched in the same receive block.
        // On reconnect it must be discarded even if the first ACK drained.
        for (auto byte : std::string("11 hello\n12 hello\n")) receive.push_back(byte);
        assert(!poll() && receive.empty());
        assert(sent.find("SCDBG1 11 OK")!=std::string::npos && sent.find("SCDBG1 12")==std::string::npos);
        ++output_epoch;
        assert(!poll() && sent.find("SCDBG1 12")==std::string::npos);
        sent.clear();
        feed("storage");
        assert(sent.find("SCDBG1 1 OK storage=unavailable")!=std::string::npos);
        debug_storage_status([]{return std::string("flash=mounted mtp=idle mtp_session=0");});
        sent.clear();feed("storage");
        assert(sent.find("SCDBG1 1 OK flash=mounted mtp=idle mtp_session=0")!=std::string::npos);
        sent.clear();feed("storage sd host");
        assert(sent.find("SCDBG1 1 OK")==std::string::npos);
        sent.clear();feed("info");
        assert(sent.find(" flash=mounted mtp=idle mtp_session=0")!=std::string::npos);
        debug_stop();std::cout<<"storage status reply passed\n";
        return 0;
    }
    const bool normal=scenario=="normal"||scenario=="normal-error";
    if(normal){
        fail_prepare=scenario=="normal-error";
        debug_console_extension([](const std::vector<std::string>& args){
            assert(args.size()==3 && args[1]=="fs" && args[2]=="ota-reboot");
            assert(debug_schedule_normal_restart());
            assert(!debug_schedule_normal_restart());
            return std::string("OK rebooting");
        });
    }
    const std::string command=normal?"fs ota-reboot":download?"reboot download":rescue?"reboot rescue":leaving?"maintenance 0":"maintenance 1";
    if(partial)write_limit=scenario=="zero-missed-disconnect"?0:2;
    feed(command);
    assert(sent.find("SCDBG1 1 OK")!=std::string::npos||partial);
    host_time_us+=1000000;
    // Copying an ACK into the software queue does not establish transmission.
    // No reset mode may stop USB before the transport reports it drained.
    assert(!poll());
    assert(prepared==0&&restarted==0&&forced==0);
    if(scenario=="missed-disconnect"||scenario=="partial-missed-disconnect"||scenario=="zero-missed-disconnect"){
        // USB disconnect/drop/reconnect happened between scheduler visits.
        // A prefix (or zero accepted bytes) may already have drained, so only
        // the full-copy case necessarily advances the discarded-output epoch.
        ++output_epoch;
        if(scenario=="missed-disconnect")++discard_epoch;
        drained=true;write_limit=4096;
        const auto before=sent.size();
        assert(!poll()&&prepared==0&&restarted==0);
        assert(!poll()&&prepared==0&&restarted==0);
        assert(sent.size()==before); // Never send an old ACK suffix to the new session.
        const auto old=sent.size();feed("hello");
        assert(sent.size()>old&&prepared==0&&restarted==0);
        debug_stop();std::cout<<"missed USB disconnect cancels stale reset: "<<scenario<<"\n";
        return 0;
    }
    if(scenario=="disconnected"){
        connected=false;assert(!poll());
        connected=true;drained=true;
        assert(!poll()&&prepared==0&&restarted==0);
        debug_stop();
        std::cout<<"incomplete reset acknowledgement cancelled on disconnect\n";
        return 0;
    }
    drained=true;
    if(scenario=="completed-missed-disconnect")++output_epoch;
    if(scenario=="disconnected-complete")connected=false;
    if(scenario=="partial"){
        assert(!poll());assert(prepared==0&&restarted==0);
        write_limit=4096;assert(!poll());
    }
    const bool reset=poll();
    if(fail_prepare){
        assert(!reset&&prepared==1&&restarted==0&&forced==0);
        assert(!poll()&&prepared==1); // Terminal handoff failure is not retried.
    }else{
        assert(reset&&prepared==1&&restarted==1&&forced==unsigned(download));
        const std::vector<std::string> expected=download?std::vector<std::string>{"prepare","download","restart"}:std::vector<std::string>{"prepare","restart"};
        assert(order==expected);
    }
    debug_stop();
    std::cout<<"composite reset path passed: "<<scenario<<"\n";
}
