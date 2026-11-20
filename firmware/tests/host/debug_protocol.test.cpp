#include "sc_platform/debug_protocol.hpp"
#include <cassert>
#include <iostream>
using namespace smoothie_control::platform;
int main(){
 // Nine pixels require only two coverage bytes; guards catch byte-per-pixel writes.
 DebugProtocol packed;uint16_t packed_live[9]{},packed_frozen[9]{},row[3]{1,2,3};
 uint8_t guarded[11];std::memset(guarded,0xa5,sizeof guarded);
 packed.attach(3,3,packed_live,packed_frozen,guarded+1);
 assert(guarded[0]==0xa5&&guarded[3]==0xa5);
 packed.flush(0,0,2,0,reinterpret_cast<uint8_t*>(row));
 packed.flush(0,0,2,0,reinterpret_cast<uint8_t*>(row)); // overlaps do not count twice
 packed.flush(0,1,2,1,reinterpret_cast<uint8_t*>(row));
 packed.flush(0,2,1,2,reinterpret_cast<uint8_t*>(row));packed.complete(true);
 assert(packed.command("1 snapshot").find("not_ready")!=std::string::npos);
 packed.flush(2,2,2,2,reinterpret_cast<uint8_t*>(row+2));packed.complete(true);
 assert(packed.command("2 snapshot").find("OK 1 3 3")!=std::string::npos);
 packed.fail_frame();packed.flush(2,2,2,2,reinterpret_cast<uint8_t*>(row));packed.complete(true);
 assert(packed.command("3 snapshot").find("not_ready")!=std::string::npos);
 packed.flush(0,0,2,2,reinterpret_cast<uint8_t*>(packed_live));packed.complete(true);
 assert(packed.command("4 snapshot").find("OK 2 3 3")!=std::string::npos);
 assert(guarded[0]==0xa5&&guarded[3]==0xa5);
 DebugProtocol d; unsigned calls=0; d.input=[&](const DebugInput&){++calls;return true;};
 assert(d.command("1 hello").find("SCDBG1 1 OK") == 0);
 assert(d.command("2 input activate").find("disabled") != std::string::npos);
 assert(d.command("3 enable 1").find("OK") != std::string::npos);
 // `buttons` reports live GPIO diagnostics only when a provider is installed, and never needs input enabled.
 assert(d.command("90 buttons") == "SCDBG1 90 ERR unsupported\n");
 d.buttons=[]{return std::string("g0 raw=1 edges=0");};
 assert(d.command("91 buttons") == "SCDBG1 91 OK g0 raw=1 edges=0\n");
 assert(d.command("92 buttons extra").find("ERR") != std::string::npos);
 assert(d.command("4 input activate").find("OK") != std::string::npos && calls==1);
 // The sink can read the console request id of the input it is admitting, and only then.
 uint64_t seen_id=0; d.input=[&](const DebugInput&){seen_id=d.admitting_request_id();return true;};
 assert(d.admitting_request_id()==0);
 assert(d.command("41 input activate").find("OK") != std::string::npos && seen_id==41 && d.admitting_request_id()==0);
 d.input=[&](const DebugInput&){++calls;return true;};
 assert(d.command("5 input down nan 1").find("ERR") != std::string::npos);
 assert(d.command("6 input adjust 1 junk").find("ERR") != std::string::npos);
 assert(d.command("7 input down 1000 1").find("ERR") != std::string::npos);
 uint16_t live[4]{}, snapshot[4]{}; uint8_t seen[4]{};
 d.attach(2,2,live,snapshot,seen);
 assert(d.command("8 snapshot").find("not_ready") != std::string::npos);
 uint16_t top[]{0xf800,0x07e0}, bottom[]{0x001f,0xffff};
 d.flush(0,0,1,0,reinterpret_cast<uint8_t*>(top));d.complete(false);
 d.flush(0,1,1,1,reinterpret_cast<uint8_t*>(bottom));d.complete(true);
 assert(d.command("9 snapshot").find("OK 1 2 2")!=std::string::npos);
 assert(d.command("10 pixels 1 0 4").find("f80007e0001fffff")!=std::string::npos);
 assert(d.command("23 bmp 1 0 3")=="SCDBG1 23 OK Qk1G\n");
 assert(d.command("24 bmp 1 54 6")=="SCDBG1 24 OK AAD/AP8A\n");
 assert(d.command("25 bmp 1 69 2").find("ERR")!=std::string::npos);
 DebugProtocol bulk;uint16_t large_live[800]{},large_snapshot[800]{};uint8_t large_seen[800]{};
 bulk.attach(40,20,large_live,large_snapshot,large_seen);
 bulk.flush(0,0,39,19,reinterpret_cast<uint8_t*>(large_live));bulk.complete(true);
 assert(bulk.command("1 snapshot").find("OK 1 40 20")!=std::string::npos);
 const auto large_bmp=bulk.command("2 bmp 1 0 1152");
 assert(large_bmp.size()==std::string("SCDBG1 2 OK ").size()+1536+1);
 assert(bulk.command("3 bmp 1 0 1153").find("ERR range")!=std::string::npos);
 assert(d.command("26 input down 0 0").find("OK")!=std::string::npos);
 const auto before_cancel=calls;
 assert(d.command("27 enable 0").find("OK")!=std::string::npos&&calls==before_cancel+1);
 d.command("28 enable 1");
 d.flush(0,0,1,0,reinterpret_cast<uint8_t*>(bottom));d.complete(true);
 assert(d.command("11 pixels 1 0 4").find("f80007e0001fffff")!=std::string::npos);
 assert(d.command("12 pixels 1 3 2").find("ERR")!=std::string::npos);
 assert(d.command("13 snapshot").find("OK 2")!=std::string::npos);
 assert(d.command("14 pixels 1 0 1").find("stale")!=std::string::npos);
 d.command("15 trace 1");for(unsigned i=0;i<300;++i)d.record(100+i,"draw",i);
 assert(d.command("16 log 1").find("lost")!=std::string::npos);
 assert(d.command("17 log 300").find("draw 299")!=std::string::npos);
 d.command("18 trace 0");d.record(500,"draw",1);
 assert(d.command("19 log 301").find("end")!=std::string::npos);
 d.fail_frame();assert(d.command("20 snapshot").find("not_ready")!=std::string::npos);
 assert(d.command("21 enable 0").find("OK")!=std::string::npos);
 assert(d.command("22 input back").find("disabled")!=std::string::npos);
 // Disabling gates admission immediately while pointer cancellation retries.
 bool cancellation_ready=false;DebugInput admitted;
 d.input=[&](const DebugInput& event){admitted=event;return event.kind!="cancel"||cancellation_ready;};
 d.command("30 enable 1");d.command("31 input down 0 0");
 assert(d.command("32 enable 0").find("busy")!=std::string::npos);
 assert(d.command("33 input activate").find("disabled")!=std::string::npos);
 assert(d.command("34 enable 1").find("busy")!=std::string::npos);
 cancellation_ready=true;d.settle_input();
 assert(d.command("35 enable 1").find("OK")!=std::string::npos);
 assert(d.command("36 input text one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen").find("OK")!=std::string::npos);
 assert(admitted.text=="one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen");
 assert(d.command("37 input key Enter   ").find("OK")!=std::string::npos&&admitted.text=="Enter");
 assert(d.command("38 input act\rivate").find("syntax")!=std::string::npos);
 // Virtual button names and edges are validated, and disable cancels held gestures.
 DebugProtocol buttons;std::vector<DebugInput> button_events;bool cancel_ready=false;
 buttons.input=[&](const DebugInput& event){button_events.push_back(event);return event.kind!="button-cancel"||cancel_ready;};
 assert(buttons.command("1 input button-down boot").find("disabled")!=std::string::npos);
 buttons.command("2 enable 1");
 assert(buttons.command("3 input button-down unknown").find("syntax")!=std::string::npos);
 assert(buttons.command("4 input button-down boot extra").find("syntax")!=std::string::npos);
 assert(buttons.command("5 input button-down boot").find("OK")!=std::string::npos);
 assert(button_events.back().kind=="button-down"&&button_events.back().text=="boot");
 assert(buttons.command("6 input button-down pwr").find("OK")!=std::string::npos);
 assert(buttons.command("7 enable 0").find("busy")!=std::string::npos);
 assert(button_events.back().kind=="button-cancel");
 assert(buttons.command("8 enable 1").find("busy")!=std::string::npos);
 cancel_ready=true;buttons.settle_input();
 assert(buttons.command("9 enable 1").find("OK")!=std::string::npos);
 assert(buttons.command("10 input button-up boot").find("OK")!=std::string::npos);
 assert(button_events.back().kind=="button-up");
 // Navigation diagnostics omit scheduler noise without creating sequence gaps.
 DebugProtocol nav;
 assert(nav.command("1 trace navigation").find("OK")!=std::string::npos);
 for(unsigned i=0;i<1000;++i)nav.record(i,"scheduler",1);
 for(unsigned i=0;i<1000;++i){nav.record(i,"nav_heap_int",100,50);nav.record(i,"nav_heap_psram",200,100);}
 nav.record(1001,"frame_scene",7,10);
 nav.record(1002,"frame_assets",0,10);
 nav.record(1003,"frame_submit",5,10);
 nav.record(1004,"frame_complete",20,5);
 assert(nav.command("2 log 1").find("1 1001 frame_scene 7 10")!=std::string::npos);
 assert(nav.command("3 log 4").find("4 1004 frame_complete 20 5")!=std::string::npos);
 nav.record(1005,"nav_activate",30,12);
 assert(nav.command("6 log 5").find("nav_activate 30 12")!=std::string::npos);
 DebugProtocol startup_trace;
 startup_trace.trace_available(true);
 startup_trace.start_navigation_trace();
 startup_trace.record(1007,"frame_scene",7,11);
 startup_trace.record(1008,"frame_assets",0,11);
 startup_trace.record(1009,"frame_submit",6,11);
 startup_trace.record(1010,"frame_complete",21,6);
 assert(startup_trace.command("1 log 1").find("frame_scene 7 11")!=std::string::npos);
 assert(startup_trace.command("2 trace navigation").find("OK")!=std::string::npos);
 assert(nav.command("4 trace 1").find("OK")!=std::string::npos);
 nav.record(1006,"scheduler",1);
 assert(nav.command("5 log 6").find("scheduler")!=std::string::npos);
 nav.record(1007,"nav_heap_int",100,50);
 assert(nav.command("7 log 7").find("nav_heap_int 100 50")!=std::string::npos);
 std::cout<<"debug protocol regression cases passed\n";
}
