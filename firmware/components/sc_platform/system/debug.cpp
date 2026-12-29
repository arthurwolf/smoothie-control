#include "sc_platform/dev_watchdog.hpp"
#include "sc_platform/bulk_memory.hpp"
#include "sc_platform/debug.hpp"
#include "sc_platform/base.hpp"
#include "sc_platform/recovery_boot.hpp"
#if CONFIG_SC_DEBUG_USB || CONFIG_SC_USB_COMPOSITE
#include "sc_platform/debug_protocol.hpp"
#if CONFIG_SC_USB_COMPOSITE
#include "sc_platform/usb_device.hpp"
#include "sc_platform/debug_maintenance.hpp"
#include <atomic>
#include <esp_system.h>
#include <esp_app_desc.h>
#include <nvs.h>
#include <soc/rtc_cntl_reg.h>
#elif CONFIG_SC_DEBUG_UART
#include <driver/uart.h>
#include "sc_platform/emulated_sd.hpp"
#else
#include <driver/usb_serial_jtag.h>
#include <driver/usb_serial_jtag_select.h>
#endif
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_heap_caps.h>
#include <esp_log.h>
#include <memory>
#include <mutex>
#include <condition_variable>
#include <chrono>
namespace smoothie_control::platform {
namespace {
// Single-slot mailbox between the HTTP console task and the scheduler (debug_poll).
struct RemoteSlot {
    std::mutex gate;                 // serialises callers
    std::mutex m;                    // guards the fields below
    std::condition_variable cv;
    // A speculative load lets an idle scheduler skip the lock. Transitions
    // and access to the borrowed callback are still serialized by m.
    enum class State {idle,queued,running,done,cancelled,failed};
    std::atomic<State> state{State::idle};
    bool accepting=false;
    std::function<void(DebugProtocol&)> work;
};
RemoteSlot remote;
#if CONFIG_SC_WEB_CONSOLE
std::function<bool(http_file::Download&)> download_provider;
#endif
// True while a debug_remote_command (web console) line runs, so storage writes record origin web.
std::atomic<bool> remote_running{false};
struct Session {
    DebugProtocol protocol;
    std::function<bool(InputEvent)> sink;
    void* buffers=nullptr;
    void* snapshot_buffer=nullptr;
    void* coverage_buffer=nullptr;
    const char* capture_stage="idle";
    OptionalAllocationAdmission capture_admission=OptionalAllocationAdmission::admitted;
    bool capture_admission_attempted=false;
    size_t capture_free[4]{},capture_largest[4]{};
    void capture_measure(unsigned index){
        constexpr unsigned caps=MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT;
        capture_free[index]=heap_caps_get_free_size(caps);
        capture_largest[index]=heap_caps_get_largest_free_block(caps);
    }
    std::string capture_info()const{
        std::string out=" capture_stage="+std::string(capture_stage)+
            " capture_admission="+(capture_admission_attempted?optional_admission_name(capture_admission):"not_attempted");
        constexpr const char* names[]={"preflight","live","snapshot","coverage"};
        for(unsigned i=0;i<4;++i)out+=" capture_"+std::string(names[i])+"_free="+std::to_string(capture_free[i])+
            " capture_"+names[i]+"_largest="+std::to_string(capture_largest[i]);
        return out;
    }
    void clear_capture_buffers(){
        heap_caps_free(buffers);heap_caps_free(snapshot_buffer);heap_caps_free(coverage_buffer);
        buffers=nullptr;snapshot_buffer=nullptr;coverage_buffer=nullptr;
    }
    bool last=false,discard=false,carriage_return=false,quarantine=false;
#if CONFIG_SC_BOARD_WS_349_BAR
    bool poll_recorded=false,receive_recorded=false,transmit_recorded=false;
#endif
    // A single transport read can span multiple lines. Only one line may
    // execute per turn, so retain its suffix until the reply has drained.
    uint8_t received[64]{};
    size_t cursor=0,available=0;
    std::string request,response;size_t sent=0;
    uint64_t partial_at=0,flush_at=0,flush_revision=0,reboot_at=0;
    unsigned reboot=0;
    uint32_t output_epoch=0,reboot_discard_epoch=0;
    bool maintenance=false,maintenance_valid=false,refresh_active=false;
    uint64_t presentation=0,refresh_presentation=0;
    uint64_t capture_activity=0;
    std::function<void()> repaint;
    ~Session(){clear_capture_buffers();}
};
std::unique_ptr<Session> session;
#if CONFIG_SC_USB_COMPOSITE
void schedule_restart(Session& owner,unsigned mode){
    owner.reboot=mode;owner.reboot_at=esp_timer_get_time()+300000;
    owner.reboot_discard_epoch=usb_device_output_discard_epoch();
}
#endif
struct StatusProviders {std::function<std::string()> network,settings,boot,storage;};
StatusProviders status_providers;
[[maybe_unused]] std::string storage_status(){return status_providers.storage?status_providers.storage():std::string("storage=unavailable");}
std::function<std::string()> button_status_provider;
std::function<std::string(const std::vector<std::string>&)> console_extension;
#if CONFIG_SC_USB_COMPOSITE
int serial_read(uint8_t* bytes,size_t count){return usb_device_read(bytes,count,session->output_epoch);}
int serial_write(const void* bytes,size_t count){return usb_device_write(static_cast<const uint8_t*>(bytes),count,session->output_epoch);}
#elif CONFIG_SC_DEBUG_UART
constexpr uart_port_t debug_uart=UART_NUM_1;
#if CONFIG_SC_BOARD_EMULATED
// UART1 is shared with the emulated SD card link, which demultiplexes it.
int serial_read(uint8_t* bytes,size_t count){return emulated_link_read(bytes,count);}
int serial_write(const void* bytes,size_t count){return emulated_link_write(bytes,count);}
#else
int serial_read(uint8_t* bytes,size_t count){return uart_read_bytes(debug_uart,bytes,count,0);}
int serial_write(const void* bytes,size_t count){return uart_tx_chars(debug_uart,static_cast<const char*>(bytes),count);}
#endif
#else
int serial_read(uint8_t* bytes,size_t count){return usb_serial_jtag_read_bytes(bytes,count,0);}
int serial_write(const void* bytes,size_t count){return usb_serial_jtag_write_bytes(bytes,count,0);}
#endif
bool next_byte(Session& s, uint8_t& byte) {
    if (!s.available) {
        const int count = serial_read(s.received, sizeof s.received);
        if (count <= 0) return false;
        s.cursor = 0;
        s.available = size_t(count);
    }
    byte = s.received[s.cursor++];
    --s.available;
    return true;
}

void send_response(Session& s) {
    const int n = serial_write(s.response.data() + s.sent, s.response.size() - s.sent);
    if (n <= 0) return;
#if CONFIG_SC_BOARD_WS_349_BAR
    if (!s.transmit_recorded) {
        s.transmit_recorded = true;
        boot_trace_error("usb_debug_transmitted");
    }
#endif
    s.sent += std::min<size_t>(size_t(n), s.response.size() - s.sent);
}

InputEvent event_from(const DebugInput& d){
    InputEvent e;e.source=InputEvent::Source::platform;e.timestamp=uint64_t(esp_timer_get_time())/1000;
    using K=InputEvent::Kind;
    if(d.kind=="activate")e.kind=K::activate;
    else if(d.kind=="back")e.kind=K::back;
    else if(d.kind=="next")e.kind=K::focus_next;
    else if(d.kind=="previous")e.kind=K::focus_previous;
    else if(d.kind=="down")e.kind=K::pointer_down;
    else if(d.kind=="move")e.kind=K::pointer_move;
    else if(d.kind=="up-pointer")e.kind=K::pointer_up;
    else if(d.kind=="cancel")e.kind=K::pointer_cancel;
    else if(d.kind=="adjust")e.kind=K::adjust;
    else if(d.kind=="scroll")e.kind=K::scroll;
    else if(d.kind=="joystick"){e.kind=K::joystick;e.source=InputEvent::Source::joystick;}
    else if(d.kind=="key")e.kind=K::key;
    else if(d.kind=="text")e.kind=K::text;
    else {e.kind=K::focus_move;e.direction=d.kind=="up"?InputEvent::Direction::up:d.kind=="down-direction"?InputEvent::Direction::down:d.kind=="left"?InputEvent::Direction::left:InputEvent::Direction::right;}
    // Debug pointer commands simulate the panel touchscreen on either host.
    if(e.kind==K::pointer_down||e.kind==K::pointer_move||e.kind==K::pointer_up||e.kind==K::pointer_cancel)
        e.source=InputEvent::Source::touch;
    e.x=d.x;e.y=d.y;e.dx=d.x;e.dy=d.y;e.delta=d.delta;e.key=d.text;e.text=d.text;e.pressed=e.kind==K::pointer_down||e.kind==K::key;
    return e;
}
}
static const char* volatile boot_stage="none";
namespace {
// Boot timeline for the `stages` command: stage name (a string literal) and milliseconds since reset, first 64 stages.
struct StageStamp{const char* name;uint32_t ms;};
StageStamp stage_log[64];
volatile unsigned stage_count=0;
}
void debug_stage(const char* name){
    boot_stage=name;boot_trace_stage(name);
    const unsigned n=stage_count;
    if(n<64){stage_log[n]={name,uint32_t(esp_timer_get_time()/1000)};stage_count=n+1;}
}
std::string debug_stage_timeline(){
    std::string out;
    for(unsigned i=0;i<stage_count&&i<64;++i){out+=(out.empty()?"":" ");out+=stage_log[i].name;out+='=';out+=std::to_string(stage_log[i].ms);}
    return out;
}
void debug_start(unsigned width,unsigned height,std::function<bool(InputEvent)> sink,std::function<bool(const std::string&,bool,bool)> buttons,std::function<void()> repaint){
    if(session)return;
    auto candidate=std::make_unique<Session>();candidate->sink=std::move(sink);
    candidate->protocol.attach(width,height,nullptr,nullptr,nullptr);
    candidate->repaint=std::move(repaint);
#if !CONFIG_SC_BOARD_CROWPANEL_ADVANCE_50
    if(width&&height&&width<=1024&&height<=1024){
        const size_t count=size_t(width)*height;
        const unsigned caps=MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT;
        const size_t bytes=DebugProtocol::capture_bytes(count);
        if(smoothie_control::platform::kHasBulkMemory&&heap_caps_get_largest_free_block(caps)>=bytes) // no screenshot shadow without PSRAM
            candidate->buffers=heap_caps_calloc(1,bytes,caps);
        if(candidate->buffers){auto* live=static_cast<uint16_t*>(candidate->buffers);candidate->protocol.attach(width,height,live,live+count,reinterpret_cast<uint8_t*>(live+2*count));}
    }
#else
    // Two RGB565 images and a coverage bitmap use 1,584,000 bytes at 800x480.
    // Retain them only while the host is reading a screenshot.
    // The callback runs from debug_poll on the scheduler; repaint only invalidates LVGL here.
    candidate->protocol.capture=[width,height](bool acquire){
        if(!session)return false;
        auto& s=*session;
        if(!acquire){
            s.protocol.attach(width,height,nullptr,nullptr,nullptr);
            s.clear_capture_buffers();s.capture_activity=0;return true;
        }
        if(s.buffers){s.capture_activity=esp_timer_get_time();return true;}
        s.capture_stage="arguments";s.capture_admission_attempted=false;
        for(unsigned i=0;i<4;++i){s.capture_free[i]=0;s.capture_largest[i]=0;}
        if(!width||!height||width>1024||height>1024||!s.repaint)return false;
        const size_t count=size_t(width)*height;
        const size_t coverage_bytes=DebugProtocol::coverage_bytes(count);
        constexpr unsigned caps=MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT;
        // Separate blocks fit fragmented PSRAM; checks are advisory because other tasks allocate.
        s.capture_measure(0);s.capture_stage="bulk";
        if(!kHasBulkMemory)return false;
        s.capture_stage="free";if(s.capture_free[0]<count*4+coverage_bytes)return false;
        s.capture_stage="largest";if(s.capture_largest[0]<count*2)return false;
        using Block=std::unique_ptr<void,decltype(&heap_caps_free)>;
        Block live(nullptr,heap_caps_free),snapshot(nullptr,heap_caps_free),coverage(nullptr,heap_caps_free);
        {
            s.capture_stage="optional";
            OptionalAllocationScope allocation;s.capture_admission=allocation.admission();s.capture_admission_attempted=true;
            if(!allocation)return false;
            s.capture_stage="live";s.capture_measure(1);
            live.reset(heap_caps_calloc(count,2,caps));
            if(live){s.capture_stage="snapshot";s.capture_measure(2);snapshot.reset(heap_caps_calloc(count,2,caps));}
            if(snapshot){s.capture_stage="coverage";s.capture_measure(3);coverage.reset(heap_caps_calloc(coverage_bytes,1,caps));}
        }
        if(!live||!snapshot||!coverage)return false;
        s.buffers=live.release();s.snapshot_buffer=snapshot.release();s.coverage_buffer=coverage.release();
        s.protocol.attach(width,height,static_cast<uint16_t*>(s.buffers),
                          static_cast<uint16_t*>(s.snapshot_buffer),static_cast<uint8_t*>(s.coverage_buffer));
        s.capture_stage="ready";s.capture_activity=esp_timer_get_time();s.repaint();return true;
    };
#endif
    #if CONFIG_SC_DEBUG_TRACE
    candidate->protocol.trace_available(true);
#if CONFIG_SC_BOARD_EMULATED || CONFIG_SC_BOARD_WS_349_BAR
    // QEMU connects after application startup has begun; retain the first package
    // presentation so the runner can qualify Home even when it arrives late.
    candidate->protocol.start_navigation_trace();
#endif
#else
    candidate->protocol.trace_available(false);
#endif
    candidate->protocol.clock=[] {return uint64_t(esp_timer_get_time());};
#if CONFIG_SC_DEBUG_USB || CONFIG_SC_USB_COMPOSITE
    candidate->protocol.folder_base64 = true;
#endif
    candidate->protocol.extension=[](const std::vector<std::string>& args){return console_extension?console_extension(args):std::string();};
    candidate->protocol.buttons=[] {return button_status_provider?button_status_provider():std::string();};
#if !CONFIG_SC_USB_COMPOSITE
    // The legacy debug transports also need read-only status for physical qualification.
    candidate->protocol.console=[](const std::vector<std::string>& args)->std::string {
        if(args.size()!=2)return "";
        if(args[1]=="network"&&status_providers.network)return "OK "+status_providers.network();
        if(args[1]=="settings"&&status_providers.settings)return "OK "+status_providers.settings();
        if(args[1]=="health"&&status_providers.boot)return "OK "+status_providers.boot();
        if(args[1]=="info") { // Read-only RAM budget and stack headroom (bytes never used), same fields as the composite reply.
            std::string result="OK uptime_us="+std::to_string(esp_timer_get_time())+
                " int8_free="+std::to_string(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT))+
                " int8_largest="+std::to_string(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT))+
                " int8_min="+std::to_string(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT))+
                " ext8_free="+std::to_string(heap_caps_get_free_size(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT))+
                " ext8_largest="+std::to_string(heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
            for(const char* task:{"main","sc_storage","sc_compile","sc_transport","sc_audio","sc_guest","sc_update","sc_net","btn_poll"})
                if(auto handle=xTaskGetHandle(task))result+=std::string(" hw_")+task+"="+std::to_string(uxTaskGetStackHighWaterMark(handle));
            if(session)result+=session->capture_info();
            return result;
        }
        return "";
    };
#endif
    Session* owner=candidate.get();candidate->protocol.input=[owner,buttons=std::move(buttons)](const DebugInput& d){
        if(d.kind=="button-down"||d.kind=="button-up"||d.kind=="button-cancel")
            return buttons&&buttons(d.text,d.kind=="button-down",d.kind=="button-cancel");
        return owner->sink(event_from(d));
    };
#if CONFIG_SC_USB_COMPOSITE
    const auto maintenance=read_debug_maintenance();
    candidate->maintenance=maintenance.active;
    candidate->maintenance_valid=maintenance.valid;
    candidate->protocol.console=[owner](const std::vector<std::string>& args)->std::string{
        const auto& op=args[1];
        if(op=="recovery-ping"&&args.size()==2){recovery_host_heartbeat();return "OK recovery_lease_renewed";}
        if(op=="help"&&args.size()==2)return "OK hello info enable input snapshot bmp pixels trace log storage network settings maintenance reboot watchdog compile checked";
        if(op=="info"&&args.size()==2){
            std::string result="OK firmware="+std::string(esp_app_get_description()->version)+
                " uptime_us="+std::to_string(esp_timer_get_time())+" stage="+
                std::string(boot_stage)+" prev_stage=["+boot_trace_previous_stage()+"] prev_catalogue_unverified=["+boot_trace_previous_catalogue()+"] prev_selection_unverified=["+boot_trace_previous_selection()+"] catalogue_write_failed="+std::to_string(boot_trace_catalogue_write_failed())+" maintenance="+std::to_string(owner->maintenance)+
                " "+storage_status();
            // DIAG(wifi-2026-11-07): internal-RAM budget and per-task stack headroom (words*4 = bytes never used).
            result+=" int8_free="+std::to_string(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT))+
                " int8_largest="+std::to_string(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT))+
                " int8_min="+std::to_string(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT))+
                " ext8_free="+std::to_string(heap_caps_get_free_size(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT))+
                " ext8_largest="+std::to_string(heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
            for(const char* task:{"main","sc_storage","sc_compile","sc_transport","sc_audio","sc_guest","sc_update","sc_net","sc_usb","btn_poll"})
                if(auto handle=xTaskGetHandle(task))result+=std::string(" hw_")+task+"="+std::to_string(uxTaskGetStackHighWaterMark(handle));
            if(status_providers.boot)result+=" "+status_providers.boot();
            result+=owner->capture_info();
            return result;
        }
        if(op=="storage"&&args.size()==2)return "OK "+storage_status();
        if(op=="network"&&args.size()==2&&status_providers.network)return "OK "+status_providers.network();
        if(op=="settings"&&args.size()==2&&status_providers.settings)return "OK "+status_providers.settings();
        if(op=="maintenance"&&args.size()==3&&(args[2]=="0"||args[2]=="1")){
            nvs_handle_t handle=0;auto status=nvs_open("sc_debug",NVS_READWRITE,&handle);
            if(status!=ESP_OK)return "ERR settings_unavailable";
            status=nvs_set_u8(handle,"maintenance",args[2]=="1");
            if(status==ESP_OK)status=nvs_commit(handle);
            nvs_close(handle);
            if(status!=ESP_OK)return "ERR settings_write_failed";
            schedule_restart(*owner,1);
            return "OK rebooting";
        }
        if(op=="watchdog"&&args.size()<=3)return dev_watchdog_command(args.size()==3?args[2]:"");
        if(op=="reboot"&&args.size()==3&&args[2]=="download"){
            if(!owner->maintenance)return "ERR maintenance_required";
            schedule_restart(*owner,2);return "OK entering_rom_download";
        }
        if(op=="reboot"&&args.size()==3&&args[2]=="rescue"){
            schedule_restart(*owner,1);return "OK entering_rescue";
        }
        return "";
    };
    usb_device_set_dfu_handler([]{if(session)schedule_restart(*session,2);});
    const auto started=usb_device_start();
    if(!started.ok()){boot_trace_error(started.code.c_str());ESP_LOGE("sc_debug","Composite USB unavailable: %s",started.code.c_str());return;}
    candidate->output_epoch=usb_device_output_epoch();
#elif CONFIG_SC_DEBUG_UART
#if CONFIG_SC_BOARD_EMULATED
    if(!emulated_link_open()){ESP_LOGE("sc_debug","UART1 debug driver unavailable");return;}
#else
    uart_config_t uart{};uart.baud_rate=115200;uart.data_bits=UART_DATA_8_BITS;uart.parity=UART_PARITY_DISABLE;uart.stop_bits=UART_STOP_BITS_1;uart.source_clk=UART_SCLK_DEFAULT;
#if CONFIG_SC_BOARD_CROWPANEL_ADVANCE_50 && defined(CONFIG_SC_DEBUG_UART_BAUD_RATE)
    uart.baud_rate=CONFIG_SC_DEBUG_UART_BAUD_RATE;
#endif
#if CONFIG_SC_BOARD_CROWPANEL_ADVANCE_50
    // The CrowPanel exposes its CH340 on the UART0 pins; GPIO17/18 belong to the LCD.
    constexpr int tx_pin=43,rx_pin=44;
#else
    constexpr int tx_pin=17,rx_pin=18;
#endif
    if(uart_driver_install(debug_uart,2048,0,0,nullptr,0)!=ESP_OK){ESP_LOGE("sc_debug","UART1 debug driver unavailable");return;}
    if(uart_param_config(debug_uart,&uart)!=ESP_OK||
       uart_set_pin(debug_uart,tx_pin,rx_pin,UART_PIN_NO_CHANGE,UART_PIN_NO_CHANGE)!=ESP_OK){
        uart_driver_delete(debug_uart); // Only release the driver installed by this attempt.
        ESP_LOGE("sc_debug","UART1 debug configuration failed");return;
    }
#endif
#else
    usb_serial_jtag_driver_config_t config{};config.rx_buffer_size=512;config.tx_buffer_size=2048;
    // Install fails if another owner has the peripheral. Never uninstall it.
    if(usb_serial_jtag_driver_install(&config)!=ESP_OK){boot_trace_error("usb_serial_jtag_install_failed");ESP_LOGE("sc_debug","USB debug driver unavailable");return;}
#endif
    session=std::move(candidate);
    std::lock_guard<std::mutex> lock(remote.m);
    remote.accepting=true;
}
void debug_stop(){
    {
        std::lock_guard<std::mutex> lock(remote.m);
        remote.accepting=false;
        if(remote.state==RemoteSlot::State::queued){
            remote.work={};
            remote.state=RemoteSlot::State::cancelled;
            remote.cv.notify_one();
        }
    }
    if(session){
#if CONFIG_SC_USB_COMPOSITE
    usb_device_stop();
#elif CONFIG_SC_DEBUG_UART
    uart_driver_delete(debug_uart);
#else
    usb_serial_jtag_driver_uninstall();
#endif
    session.reset();}
    console_extension={};
#if CONFIG_SC_WEB_CONSOLE
    download_provider={};
#endif
}

namespace {
// The caller owns the buffers. Withdrawing work is safe only while queued.
// Once the scheduler starts, it must finish before the caller can return.
using RemoteState=RemoteSlot::State;
RemoteState submit_remote(std::function<void(DebugProtocol&)> work, unsigned timeout_ms) {
    std::lock_guard<std::mutex> caller(remote.gate);
    std::unique_lock<std::mutex> lock(remote.m);
    if (!remote.accepting) return RemoteState::cancelled;
    remote.work=std::move(work);
    remote.state=RemoteSlot::State::queued;
    auto done=[] {
        const auto state=remote.state.load();
        return state==RemoteState::done || state==RemoteState::cancelled || state==RemoteState::failed;
    };
    if (!remote.cv.wait_for(lock,std::chrono::milliseconds(timeout_ms),done)) {
        if (remote.state==RemoteSlot::State::queued) {
            remote.work={};
            remote.state=RemoteSlot::State::idle;
            return RemoteState::cancelled;
        }
        remote.cv.wait(lock,done);
    }
    return remote.state.exchange(RemoteState::idle);
}
}

bool debug_remote_command(const std::string& line,std::string& reply,unsigned timeout_ms){
    const auto state=submit_remote([&](DebugProtocol& protocol) {
        reply=protocol.command("1 "+line,4096);
        constexpr char head[]="SCDBG1 1 ";
        if(reply.compare(0,sizeof(head)-1,head)==0)reply.erase(0,sizeof(head)-1);
        while(!reply.empty()&&(reply.back()=='\n'||reply.back()=='\r'))reply.pop_back();
    },timeout_ms);
    // A failed command might already have acted. Never describe it as
    // unaccepted or retry it as an ordinary queue timeout.
    if(state==RemoteState::failed)reply="ERR uncertain";
    return state!=RemoteState::cancelled;
}

#if CONFIG_SC_WEB_CONSOLE
void debug_download_provider(std::function<bool(http_file::Download&)> provider) {
    download_provider=std::move(provider);
}
bool debug_remote_download(http_file::Download& file,unsigned timeout_ms) {
    bool served=false;
    const auto completed=submit_remote([&](DebugProtocol&) {
        served=download_provider && download_provider(file);
    },timeout_ms);
    return completed==RemoteState::done && served;
}
#endif
bool debug_maintenance_mode(){return session&&session->maintenance;}
bool debug_recovery_usable(bool sdk_valid_at_boot){
#if CONFIG_SC_USB_COMPOSITE
    return session && session->maintenance_valid && !session->maintenance &&
           (sdk_valid_at_boot ||
            (usb_device_connected() && recovery_usb_heartbeat_recent()));
#else
    (void)sdk_valid_at_boot;
    return false;
#endif
}
uint64_t debug_input_request_id(){return session?session->protocol.admitting_request_id():0;}
bool debug_command_from_web(){return remote_running.load();}
#if CONFIG_SC_USB_COMPOSITE
bool debug_schedule_normal_restart(){
    if(!session || session->reboot || debug_command_from_web())return false;
    schedule_restart(*session,1);
    return true;
}
#endif
void debug_console_extension(std::function<std::string(const std::vector<std::string>&)> provider){console_extension=std::move(provider);}
void debug_status_providers(std::function<std::string()> network_json,
                            std::function<std::string()> settings_dump,
                            std::function<std::string()> boot_status){
    status_providers.network=std::move(network_json);
    status_providers.settings=std::move(settings_dump);
    status_providers.boot=std::move(boot_status);
}
void debug_button_status(std::function<std::string()> provider){button_status_provider=std::move(provider);}
void debug_storage_status(std::function<std::string()> provider){status_providers.storage=std::move(provider);}
void debug_poll(){
    if(!session)return;
    auto& s=*session;
#if CONFIG_SC_BOARD_CROWPANEL_ADVANCE_50
    // Bound abandoned captures even if a host stops reading its outstanding response.
    if(s.buffers&&uint64_t(esp_timer_get_time())-s.capture_activity>30000000)
        s.protocol.capture(false);
#endif
#if CONFIG_SC_BOARD_WS_349_BAR
    // The legacy USB endpoint is serviced by the main scheduler, not a USB task.
    // Record its first visit once so a silent port can be distinguished from
    // a driver-install failure or a scheduler that never reached this point.
    if(!s.poll_recorded){s.poll_recorded=true;boot_trace_error("usb_debug_polled");}
#endif
#if CONFIG_SC_USB_COMPOSITE
    if(s.reboot && s.reboot_discard_epoch!=usb_device_output_discard_epoch())s.reboot=0;
    const auto output_epoch=usb_device_output_epoch();
    if(!usb_device_connected() || s.output_epoch!=output_epoch){
        // A discarded ACK must not leave a reboot armed for unrelated output
        // after reconnect. A completed ACK may still finish its scheduled reset.
        if(s.reboot && (s.sent<s.response.size() || !usb_device_output_drained()))s.reboot=0;
        s.protocol.disable_input();s.request.clear();s.response.clear();s.sent=0;
        s.partial_at=0;s.discard=false;s.carriage_return=false;
        s.cursor=s.available=0;
        s.output_epoch=output_epoch;
    }
    if(s.reboot&&uint64_t(esp_timer_get_time())>=s.reboot_at&&s.sent>=s.response.size()&&usb_device_output_drained()){
        const auto prepared=usb_device_prepare_restart();
        if(!prepared.ok()){s.reboot=0;return;}
        if(s.reboot==2){dev_watchdog_keep_download_request();REG_WRITE(RTC_CNTL_OPTION1_REG,RTC_CNTL_FORCE_DOWNLOAD_BOOT);}
        esp_restart();
    }
#endif
    s.protocol.settle_input();
#if !CONFIG_SC_USB_COMPOSITE
#if CONFIG_SC_DEBUG_UART
#if CONFIG_SC_BOARD_EMULATED
    size_t pending_bytes=emulated_link_debug_pending();
#else
    size_t pending_bytes=0;uart_get_buffered_data_len(debug_uart,&pending_bytes);
#endif
    if(pending_bytes+s.available>=384){
#else
    if(usb_serial_jtag_get_read_bytes_available()+s.available>=384){
#endif
        s.protocol.disable_input();s.request.clear();s.discard=true;s.quarantine=true;s.carriage_return=false;
    }
    if(s.quarantine){
        uint8_t dropped=0;unsigned drain_budget=64;
        while(drain_budget--&&next_byte(s,dropped)){
            if(dropped=='\n'){s.quarantine=false;s.discard=false;s.partial_at=0;break;}
        }
        return;
    }
#endif
    if(s.partial_at&&uint64_t(esp_timer_get_time())-s.partial_at>2000000){
#if CONFIG_SC_BOARD_EMULATED
        if(!s.discard)ESP_LOGW("sc_debug", "emulated partial request expired: %u bytes", unsigned(s.request.size()));
#endif
        s.request.clear();s.discard=true;
    }
    // A slow/disconnected computer can stall only this response, never the UI.
    if(s.sent<s.response.size()){
        send_response(s);
        return;
    }
    s.response.clear();s.sent=0;
    if(s.request.empty() && remote.state.load(std::memory_order_relaxed)==RemoteState::queued){
        std::function<void(DebugProtocol&)> work;
        {
            std::lock_guard<std::mutex> lock(remote.m);
            if(remote.state==RemoteSlot::State::queued){
                work=std::move(remote.work);
                remote.state=RemoteSlot::State::running;
            }
        }
        if(work){
            remote_running=true;
            auto outcome=RemoteState::done;
            try { work(s.protocol); }
            catch (...) { outcome=RemoteState::failed; }
            remote_running=false;
            work={};
            {
                std::lock_guard<std::mutex> lock(remote.m);
                remote.state=outcome;
            }
            remote.cv.notify_one();
            return;
        }
    }
    uint8_t byte=0;
    // A complete maximum-size frame including STX and newline can be
    // admitted in one turn. Stop immediately at the first line boundary.
    unsigned budget=258;
    while(budget--&&next_byte(s,byte)){
#if CONFIG_SC_BOARD_WS_349_BAR
        if(!s.receive_recorded){s.receive_recorded=true;boot_trace_error("usb_debug_received");}
#endif
        if(byte==2){s.request.clear();s.discard=false;s.partial_at=0;s.carriage_return=false;continue;}
        if(byte=='\r'){if(s.carriage_return)s.discard=true;s.carriage_return=true;continue;}
        if(byte=='\n'){
            if(s.partial_at&&uint64_t(esp_timer_get_time())-s.partial_at>2000000)s.discard=true;
            if (s.discard) s.response="SCDBG1 0 ERR line_too_long\n";
            else if (!s.request.empty() && (s.request.front()<'0' || s.request.front()>'9'))
                s.response=s.protocol.command("1 "+s.request);
            else s.response=s.protocol.command(s.request);
            s.request.clear();s.discard=false;s.partial_at=0;s.carriage_return=false;
            send_response(s);
            return;
        }
        if(s.carriage_return){s.discard=true;s.request.clear();s.carriage_return=false;}
        if(!s.partial_at)s.partial_at=esp_timer_get_time();
        if(byte<32||byte>126||s.request.size()==256){s.discard=true;s.request.clear();}
        if(!s.discard)s.request+=char(byte);
    }
    // Drop incomplete input after2s, discard to a delimiter so a truncated
    // request can never turn its suffix into a valid action.
    if(s.partial_at&&uint64_t(esp_timer_get_time())-s.partial_at>2000000){
#if CONFIG_SC_BOARD_EMULATED
        if(!s.discard)ESP_LOGW("sc_debug", "emulated partial request expired: %u bytes", unsigned(s.request.size()));
#endif
        s.request.clear();s.discard=true;
    }
}
// Presentation identity is separate from revision: an asset-ready repaint can reuse a revision.
void debug_present(){if(session)++session->presentation;}
const uint16_t *debug_completed_pixels(unsigned width,unsigned height){
    return session ? session->protocol.completed_pixels(width,height) : nullptr;
}
void debug_flush(int x1,int y1,int x2,int y2,const uint8_t* pixels,bool last,uint64_t revision){
    if(!session)return;
    auto& s=*session;
    if(!s.refresh_active){
        s.refresh_active=true;s.refresh_presentation=s.presentation;
        debug_record("frame_submit",s.refresh_presentation,revision);
    }else if(s.refresh_presentation!=s.presentation){
        debug_record("frame_failed",0,revision); // A refresh mixed pixels from different presentations.
    }
    s.flush_revision=revision;s.last=last;s.flush_at=esp_timer_get_time();
    s.protocol.flush(x1,y1,x2,y2,pixels);
}
void debug_complete(){
    if(!session)return;
    auto& s=*session;
    s.protocol.complete(s.last);
    const auto elapsed=uint64_t(esp_timer_get_time())-s.flush_at;
    debug_record("lcd_complete",elapsed,s.flush_revision);
    if(s.last){debug_record("frame_complete",elapsed,s.refresh_presentation);s.refresh_active=false;}
}
void debug_fail_frame(){if(session){debug_record("flush_failed",0,session->flush_revision);session->refresh_active=false;session->protocol.fail_frame();}}
void debug_record(const char* kind,uint64_t duration,uint64_t value){if(session)session->protocol.record(esp_timer_get_time(),kind,duration,value);}
}
#endif
