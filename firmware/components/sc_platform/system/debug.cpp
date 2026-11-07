#include "sc_platform/bulk_memory.hpp"
#include "sc_platform/debug.hpp"
#include "sc_platform/recovery_boot.hpp"
#if CONFIG_SC_DEBUG_USB || CONFIG_SC_USB_COMPOSITE
#include "sc_platform/debug_protocol.hpp"
#if CONFIG_SC_USB_COMPOSITE
#include "sc_platform/usb_device.hpp"
#include "sc_platform/debug_maintenance.hpp"
#include "sc_platform/usb_storage.hpp"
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
#include <esp_heap_caps.h>
#include <esp_log.h>
#include <memory>
namespace smoothie_control::platform {
namespace {
struct Session {
    DebugProtocol protocol;
    std::function<bool(InputEvent)> sink;
    void* buffers=nullptr;
    bool last=false,discard=false,carriage_return=false,quarantine=false;
    std::string request,response;size_t sent=0;
    uint64_t partial_at=0,flush_at=0,flush_revision=0,reboot_at=0;
    unsigned reboot=0;
    bool maintenance=false,maintenance_valid=false,refresh_active=false;
    uint64_t presentation=0,refresh_presentation=0;
    ~Session(){heap_caps_free(buffers);}
};
std::unique_ptr<Session> session;
struct StatusProviders {std::function<std::string()> network,settings,boot;};
StatusProviders status_providers;
std::function<std::string()> button_status_provider;
#if CONFIG_SC_USB_COMPOSITE
int serial_read(uint8_t* bytes,size_t count){return usb_device_read(bytes,count);}
int serial_write(const void* bytes,size_t count){return usb_device_write(static_cast<const uint8_t*>(bytes),count);}
#elif CONFIG_SC_DEBUG_UART
constexpr uart_port_t debug_uart=UART_NUM_1;
#if CONFIG_SC_BOARD_EMULATED
// UART1 is shared with the emulated SD card link, which demultiplexes it.
int serial_read(uint8_t* bytes,size_t count){return emulated_link_read(bytes,count);}
int serial_write(const void* bytes,size_t count){return emulated_link_write(bytes,count);}
#else
int serial_read(uint8_t* bytes,size_t count){return uart_read_bytes(debug_uart,bytes,count,0);}
int serial_write(const void* bytes,size_t count){return uart_write_bytes(debug_uart,bytes,count);}
#endif
#else
int serial_read(uint8_t* bytes,size_t count){return usb_serial_jtag_read_bytes(bytes,count,0);}
int serial_write(const void* bytes,size_t count){return usb_serial_jtag_write_bytes(bytes,count,0);}
#endif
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
    e.x=d.x;e.y=d.y;e.dx=d.x;e.dy=d.y;e.delta=d.delta;e.key=d.text;e.text=d.text;e.pressed=e.kind==K::pointer_down||e.kind==K::key;
    return e;
}
}
static const char* volatile boot_stage="none";
void debug_stage(const char* name){boot_stage=name;boot_trace_stage(name);}
void debug_start(unsigned width,unsigned height,std::function<bool(InputEvent)> sink,std::function<bool(const std::string&,bool,bool)> buttons){
    if(session)return;
    auto candidate=std::make_unique<Session>();candidate->sink=std::move(sink);
    candidate->protocol.attach(width,height,nullptr,nullptr,nullptr);
    if(width&&height&&width<=1024&&height<=1024){
        const size_t count=size_t(width)*height;
        const unsigned caps=MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT;
        if(smoothie_control::platform::kHasBulkMemory&&heap_caps_get_largest_free_block(caps)>=count*5) // no screenshot shadow without PSRAM
            candidate->buffers=heap_caps_calloc(count,5,caps);
        if(candidate->buffers){auto* live=static_cast<uint16_t*>(candidate->buffers);candidate->protocol.attach(width,height,live,live+count,reinterpret_cast<uint8_t*>(live+2*count));}
    }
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
    candidate->protocol.buttons=[] {return button_status_provider?button_status_provider():std::string();};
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
        if(op=="help"&&args.size()==2)return "OK hello info enable input snapshot bmp pixels trace log storage network settings maintenance reboot";
        if(op=="info"&&args.size()==2){
            std::string result="OK firmware="+std::string(esp_app_get_description()->version)+
                " uptime_us="+std::to_string(esp_timer_get_time())+" stage="+
                std::string(boot_stage)+" maintenance="+std::to_string(owner->maintenance)+
                " "+usb_storage_info();
            if(status_providers.boot)result+=" "+status_providers.boot();
            return result;
        }
        if(op=="storage"&&args.size()==2)return "OK "+usb_storage_info();
        if(op=="network"&&args.size()==2&&status_providers.network)return "OK "+status_providers.network();
        if(op=="settings"&&args.size()==2&&status_providers.settings)return "OK "+status_providers.settings();
        if(op=="storage"&&args.size()==4&&(args[2]=="sd"||args[2]=="flash")&&(args[3]=="host"||args[3]=="app")){
            if(!owner->maintenance)return "ERR maintenance_required";
            const auto result=usb_storage_claim(args[2]=="sd"?0:1,args[3]=="host");
            return result.ok()?"OK "+usb_storage_info():"ERR "+result.code;
        }
        if(op=="maintenance"&&args.size()==3&&(args[2]=="0"||args[2]=="1")){
            if(usb_storage_ready(0)||usb_storage_ready(1))return "ERR eject_host_drives_first";
            nvs_handle_t handle=0;auto status=nvs_open("sc_debug",NVS_READWRITE,&handle);
            if(status!=ESP_OK)return "ERR settings_unavailable";
            status=nvs_set_u8(handle,"maintenance",args[2]=="1");
            if(status==ESP_OK)status=nvs_commit(handle);
            nvs_close(handle);
            if(status!=ESP_OK)return "ERR settings_write_failed";
            owner->reboot=1;owner->reboot_at=esp_timer_get_time()+300000;
            return "OK rebooting";
        }
        if(op=="reboot"&&args.size()==3&&args[2]=="download"){
            if(!owner->maintenance)return "ERR maintenance_required";
            if(usb_storage_ready(0)||usb_storage_ready(1))return "ERR eject_host_drives_first";
            owner->reboot=2;owner->reboot_at=esp_timer_get_time()+300000;return "OK entering_rom_download";
        }
        if(op=="reboot"&&args.size()==3&&args[2]=="rescue"){
            if(usb_storage_ready(0)||usb_storage_ready(1))return "ERR eject_host_drives_first";
            owner->reboot=1;owner->reboot_at=esp_timer_get_time()+300000;return "OK entering_rescue";
        }
        return "";
    };
    const auto started=usb_device_start();
    if(!started.ok()){boot_trace_error(started.code.c_str());ESP_LOGE("sc_debug","Composite USB unavailable: %s",started.code.c_str());return;}
#elif CONFIG_SC_DEBUG_UART
#if CONFIG_SC_BOARD_EMULATED
    if(!emulated_link_open()){ESP_LOGE("sc_debug","UART1 debug driver unavailable");return;}
#else
    uart_config_t uart{};uart.baud_rate=115200;uart.data_bits=UART_DATA_8_BITS;uart.parity=UART_PARITY_DISABLE;uart.stop_bits=UART_STOP_BITS_1;uart.source_clk=UART_SCLK_DEFAULT;
    if(uart_driver_install(debug_uart,2048,4096,0,nullptr,0)!=ESP_OK||uart_param_config(debug_uart,&uart)!=ESP_OK||
       uart_set_pin(debug_uart,17,18,UART_PIN_NO_CHANGE,UART_PIN_NO_CHANGE)!=ESP_OK){ESP_LOGE("sc_debug","UART1 debug driver unavailable");return;}
#endif
#else
    usb_serial_jtag_driver_config_t config{};config.rx_buffer_size=512;config.tx_buffer_size=2048;
    // Install fails if another owner has the peripheral. Never uninstall it.
    if(usb_serial_jtag_driver_install(&config)!=ESP_OK){ESP_LOGE("sc_debug","USB debug driver unavailable");return;}
#endif
    session=std::move(candidate);
}
void debug_stop(){if(session){
#if CONFIG_SC_USB_COMPOSITE
    usb_device_stop();
#elif CONFIG_SC_DEBUG_UART
    uart_driver_delete(debug_uart);
#else
    usb_serial_jtag_driver_uninstall();
#endif
    session.reset();}}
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
void debug_status_providers(std::function<std::string()> network_json,
                            std::function<std::string()> settings_dump,
                            std::function<std::string()> boot_status){
    status_providers={std::move(network_json),std::move(settings_dump),std::move(boot_status)};
}
void debug_button_status(std::function<std::string()> provider){button_status_provider=std::move(provider);}
void debug_poll(){
    if(!session)return;
    auto& s=*session;
#if CONFIG_SC_USB_COMPOSITE
    if(!usb_device_connected()){
        s.protocol.disable_input();s.request.clear();s.response.clear();s.sent=0;
        s.partial_at=0;s.discard=false;s.carriage_return=false;
    }
    if(s.reboot&&uint64_t(esp_timer_get_time())>=s.reboot_at&&s.sent>=s.response.size()){
        if(s.reboot==2){const auto prepared=usb_device_prepare_download();if(!prepared.ok()){s.reboot=0;return;}REG_WRITE(RTC_CNTL_OPTION1_REG,RTC_CNTL_FORCE_DOWNLOAD_BOOT);}
        esp_restart();
    }
#endif
    s.protocol.settle_input();
#if !CONFIG_SC_USB_COMPOSITE
#if CONFIG_SC_DEBUG_UART
    size_t pending_bytes=0;uart_get_buffered_data_len(debug_uart,&pending_bytes);
    if(pending_bytes>=384){
#else
    if(usb_serial_jtag_get_read_bytes_available()>=384){
#endif
        s.protocol.disable_input();s.request.clear();s.discard=true;s.quarantine=true;s.carriage_return=false;
    }
    if(s.quarantine){
        uint8_t dropped=0;unsigned drain_budget=64;
        while(drain_budget--&&serial_read(&dropped,1)==1){
            if(dropped=='\n'){s.quarantine=false;s.discard=false;s.partial_at=0;break;}
        }
        return;
    }
#endif
    if(s.partial_at&&uint64_t(esp_timer_get_time())-s.partial_at>2000000){s.request.clear();s.discard=true;}
    // A slow/disconnected computer can stall only this response, never the UI.
    if(s.sent<s.response.size()){
        const int n=serial_write(s.response.data()+s.sent,s.response.size()-s.sent);
        if(n>0)s.sent+=std::min<size_t>(size_t(n),s.response.size()-s.sent);
        return;
    }
    s.response.clear();s.sent=0;
    uint8_t byte=0;unsigned budget=64;
    while(budget--&&serial_read(&byte,1)==1){
        if(byte==2){s.request.clear();s.discard=false;s.partial_at=0;s.carriage_return=false;continue;}
        if(byte=='\r'){if(s.carriage_return)s.discard=true;s.carriage_return=true;continue;}
        if(byte=='\n'){
            if(s.partial_at&&uint64_t(esp_timer_get_time())-s.partial_at>2000000)s.discard=true;
            const auto line=!s.request.empty()&&(s.request[0]<'0'||s.request[0]>'9')?"1 "+s.request:s.request;
            s.response=s.discard?"SCDBG1 0 ERR line_too_long\n":s.protocol.command(line);
            s.request.clear();s.discard=false;s.partial_at=0;s.carriage_return=false;return;
        }
        if(s.carriage_return){s.discard=true;s.request.clear();s.carriage_return=false;}
        if(!s.partial_at)s.partial_at=esp_timer_get_time();
        if(byte<32||byte>126||s.request.size()==256){s.discard=true;s.request.clear();}
        if(!s.discard)s.request+=char(byte);
    }
    // Drop incomplete input after2s, discard to a delimiter so a truncated
    // request can never turn its suffix into a valid action.
    if(s.partial_at&&uint64_t(esp_timer_get_time())-s.partial_at>2000000){s.request.clear();s.discard=true;}
}
// Presentation identity is separate from revision: an asset-ready repaint can reuse a revision.
void debug_present(){if(session)++session->presentation;}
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
