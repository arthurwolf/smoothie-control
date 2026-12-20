#include <sdkconfig.h>
#if CONFIG_SC_USB_COMPOSITE
#include <esp_attr.h>
#include <sc_platform/usb_device.hpp>
#include <sc_platform/debug.hpp>
#include <cstdarg>
#include <device/usbd_pvt.h>
#include <class/dfu/dfu.h>
#include <cstdio>
#include <sc_platform/mtp_responder.hpp>
#include <sc_platform/mtp_out_transfer.hpp>
#include <esp_private/usb_phy.h>
#include <esp_mac.h>
#include <freertos/semphr.h>
#include <tusb.h>
#include <cstring>
#include <deque>
#include <string>

namespace smoothie_control::platform {
namespace {
// Only the USB task calls TinyUSB after initialization. Public byte I/O uses
// try_lock, so neither a slow host nor block-device I/O can stall the UI.
struct ByteQueue {
    std::array<uint8_t,8192> bytes{};
    size_t head=0,count=0;
    void clear(){head=0;count=0;}
    size_t push(const uint8_t* source,size_t size) {
        const size_t accepted=std::min(size,bytes.size()-count);
        if(!accepted)return 0;
        const size_t tail=(head+count)%bytes.size();
        const size_t first=std::min(accepted,bytes.size()-tail);
        std::memcpy(bytes.data()+tail,source,first);
        if(first<accepted)std::memcpy(bytes.data(),source+first,accepted-first);
        count+=accepted;return accepted;
    }
    void peek(uint8_t* destination,size_t length) const {
        if(!length)return;
        const size_t first=std::min(length,bytes.size()-head);
        std::memcpy(destination,bytes.data()+head,first);
        if(first<length)std::memcpy(destination+first,bytes.data(),length-first);
    }
    size_t pop(uint8_t* destination,size_t size) {
        const size_t copied=std::min(size,count);
        peek(destination,copied);
        consume(copied);
        return copied;
    }
    void consume(size_t copied) {
        head=(head+copied)%bytes.size();
        count-=copied;
    }
};
std::mutex lifecycle_mutex,queue_mutex;
// Task-only software queues. TinyUSB still gets the USB task's internal
// staging buffer. Keep interrupts, DMA and cache-off code off these queues.
#if CONFIG_IDF_TARGET_ESP32S3 && CONFIG_SPIRAM_ALLOW_BSS_SEG_EXTERNAL_MEMORY
EXT_RAM_BSS_ATTR ByteQueue receive_queue;
EXT_RAM_BSS_ATTR ByteQueue transmit_queue;
#else
ByteQueue receive_queue,transmit_queue;
#endif
std::atomic<bool> running{false},connected{false},reset_queues{true},stack_detached{true};
std::atomic<bool> output_drained{true};
std::atomic<uint32_t> output_epoch{0},output_discard_epoch{0};
// These two fields are used only by the USB task and its TinyUSB callbacks.
bool payload_completed=true,payload_in_flight=false;
SemaphoreHandle_t stopped=nullptr;
usb_phy_handle_t phy=nullptr,download_phy=nullptr;
char serial_number[13]{};

// ------------------------------------------------------------------------------------------------- MTP transport
// The responder (protocol and files) is owned by the application; mtp_mutex excludes detaching it while a TinyUSB
// callback (USB task) uses it. The transfer state below is touched only by the USB task.
std::mutex mtp_mutex;
MtpResponder* responder_ptr=nullptr;
struct MtpTransfer {
    bool out=false;          // host-to-device data phase
    bool cancelled=false;    // host Cancel request: drain the phase, answer Transaction_Cancelled
    bool failed=false;       // container length differs from the announced object size
    uint64_t length=0;       // IN: payload bytes promised; OUT: payload bytes expected (0 = one dataset packet)
    uint64_t moved=0;        // payload bytes produced (IN) or consumed (OUT)
    MtpOutTransfer received; // OUT: which endpoint-buffer bytes each TinyUSB report carries
};
MtpTransfer transfer;
constexpr size_t mtp_header=sizeof(mtp_container_header_t);
std::atomic<uint32_t> mtp_transactions{0},mtp_failures{0};
std::atomic<bool> mtp_session_open{false};
// Device events wait here until the interrupt endpoint is free.
std::deque<MtpEvent> mtp_events;

void mtp_respond(mtp_container_info_t* io,const MtpResponse& response) {
    io->header->len=mtp_header;
    io->header->code=response.code;
    for(uint8_t i=0;i<response.param_count;++i)mtp_container_add_uint32(io,response.params[i]);
    if(response.code!=mtp::ok)mtp_failures.fetch_add(1);
    if(responder_ptr)mtp_session_open.store(responder_ptr->session_open());
    tud_mtp_response_send(io);
}
// Fills count payload bytes from the responder (or zeros after a cancel or read failure).
void mtp_fill(uint8_t* destination,size_t count) {
    size_t produced=0;
    if(responder_ptr && !transfer.cancelled)
        while(produced<count) {
            const size_t n=responder_ptr->data_out(destination+produced,count-produced);
            if(!n)break;
            produced+=n;
        }
    if(produced<count)memset(destination+produced,0,count-produced);
    transfer.moved+=count;
}
void mtp_consume(const uint8_t* bytes,size_t count) {
    if(responder_ptr && count && !transfer.cancelled && !transfer.failed)responder_ptr->data_in(bytes,count);
    transfer.moved+=count;
}
void mtp_pump_events() {
    if(!tud_mtp_mounted())return;
    std::unique_lock<std::mutex> lock(mtp_mutex,std::try_to_lock);
    if(!lock.owns_lock()||!responder_ptr)return;
    if(mtp_events.empty())
        for(auto& event:responder_ptr->drain_events())
            if(mtp_events.size()<64)mtp_events.push_back(event);
    if(mtp_events.empty())return;
    mtp_event_t event{};
    event.code=mtp_events.front().code;
    event.session_id=responder_ptr->session_id();
    event.transaction_id=0;
    for(uint8_t i=0;i<3;++i)event.params[i]=mtp_events.front().params[i];
    // tud_mtp_event_send fails while the previous event is still on the interrupt endpoint; retry next turn.
    if(tud_mtp_event_send(&event))mtp_events.pop_front();
}

void usb_task(void*) {
    uint8_t buffer[512];
    bool session_online=false;
    while(running.load()) {
        tud_task_ext(1,false);
        mtp_pump_events();
        const bool online=tud_cdc_connected();
        if(!online)connected.store(false);
        std::unique_lock<std::mutex> lock(queue_mutex,std::try_to_lock);
        if(!lock.owns_lock())continue;
        const bool reset=reset_queues.exchange(false);
        if(!online || reset) {
            // Count each reset event/online-to-offline transition once, rather
            // than every offline loop. Publish loss before the session change.
            if(reset || session_online) {
                if(!output_drained.load())output_discard_epoch.fetch_add(1);
                output_epoch.fetch_add(1);
            }
            receive_queue.clear();transmit_queue.clear();
            // Queue disposal is not evidence that an acknowledgement reached
            // the host. A later connection must complete fresh output.
            if(!output_drained.load())payload_completed=false;
            payload_in_flight=false;
            if(!online){tud_cdc_read_flush();tud_cdc_write_clear();}
        }
        session_online=online;
        if(!online)continue;
        connected.store(true);
        const auto room=receive_queue.bytes.size()-receive_queue.count;
        if(room && tud_cdc_available()) {
            const auto count=tud_cdc_read(buffer,std::min(room,sizeof(buffer)));
            receive_queue.push(buffer,count);
        }
        const auto available=transmit_queue.count ? tud_cdc_write_available() : 0;
        const auto count=std::min({transmit_queue.count,size_t(available),sizeof(buffer)});
        if(count) {
            transmit_queue.peek(buffer,count);
            // Consume only bytes actually accepted by TinyUSB, including short writes.
            const auto accepted=tud_cdc_write(buffer,count);
            if(accepted){payload_completed=false;payload_in_flight=true;}
            transmit_queue.consume(accepted);
            tud_cdc_write_flush();
        }
        output_drained.store(transmit_queue.count==0 && payload_completed &&
            tud_cdc_write_available()==CFG_TUD_CDC_TX_BUFSIZE);
    }
    connected.store(false);
    tud_disconnect();
    stack_detached.store(tusb_deinit(0));
    xSemaphoreGive(stopped);
    vTaskDelete(nullptr);
}
void stop_locked() {
    if(!running.exchange(false))return;
    xSemaphoreTake(stopped,portMAX_DELAY);
    vSemaphoreDelete(stopped);stopped=nullptr;
    // Retain the PHY if the stack could not detach; callbacks must never
    // outlive the resources they reference. Restart is then required.
    if(phy && stack_detached.load() && usb_del_phy(phy)==ESP_OK)phy=nullptr;
    std::lock_guard<std::mutex> lock(queue_mutex);
    receive_queue.clear();transmit_queue.clear();
}
}
namespace {
char usb_product_name[48]="Smoothie Control Console + Storage";
}
void usb_device_set_name(const std::string& name){
    if(name.empty())return;
    strncpy(usb_product_name,name.c_str(),sizeof(usb_product_name)-1);usb_product_name[sizeof(usb_product_name)-1]=0;
}
Status usb_device_start() {
    std::lock_guard<std::mutex> lock(lifecycle_mutex);
    if(running.load())return {};
    if(phy)return Status::failure("usb_detach_failed","USB stack did not detach; restart required");
    if(download_phy)return Status::failure("usb_download_pending","Serial/JTAG PHY reserved for ROM recovery");
    std::string serial;
    if(!usb_device_serial(serial))return Status::failure("usb_identity","USB serial identity unavailable");
    snprintf(serial_number,sizeof(serial_number),"%s",serial.c_str());
    usb_phy_config_t config{};
    config.controller=USB_PHY_CTRL_OTG;config.target=USB_PHY_TARGET_INT;
    config.otg_mode=USB_OTG_MODE_DEVICE;config.otg_speed=USB_PHY_SPEED_FULL;
    debug_stage("usb_phy_create");
    auto result=usb_new_phy(&config,&phy);
    if(result!=ESP_OK)return idf_status(result,"USB OTG PHY");
    stopped=xSemaphoreCreateBinary();
    if(!stopped){usb_del_phy(phy);phy=nullptr;return Status::failure("out_of_memory","USB stop semaphore");}
    debug_stage("usb_stack_initialize");
    if(!tusb_init()) {
        vSemaphoreDelete(stopped);stopped=nullptr;usb_del_phy(phy);phy=nullptr;
        return Status::failure("usb_stack_error","TinyUSB initialization failed");
    }
    stack_detached.store(false);
    running.store(true);
    debug_stage("usb_task_create");
    // MTP runs ContentFiles (FAT, wear levelling) inside TinyUSB callbacks on this task: 8 KiB internal stack.
    if(xTaskCreate(usb_task,"sc_usb",8192,nullptr,5,nullptr)!=pdPASS) {
        running.store(false);stack_detached.store(tusb_deinit(0));vSemaphoreDelete(stopped);stopped=nullptr;
        if(stack_detached.load()){usb_del_phy(phy);phy=nullptr;}
        return Status::failure("out_of_memory","USB task");
    }
    debug_stage("usb_device_ready");
    return {};
}
void usb_device_stop(){std::lock_guard<std::mutex> lock(lifecycle_mutex);stop_locked();}
bool usb_device_serial(std::string& out) {
    uint8_t mac[6]{};
    if(esp_read_mac(mac,ESP_MAC_WIFI_STA)!=ESP_OK)return false;
    char text[13];
    snprintf(text,sizeof(text),"%02X%02X%02X%02X%02X%02X",mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);
    out=text;
    return true;
}
void usb_device_set_mtp(MtpResponder* responder) {
    std::lock_guard<std::mutex> lock(mtp_mutex);
    if(responder_ptr && responder_ptr!=responder)responder_ptr->reset();
    responder_ptr=responder;
    mtp_session_open.store(false);
}
namespace {
char trace_buffer[2600];
size_t trace_size=0;
}
extern "C" int sc_usb_trace(const char* format,...) {
    va_list args;va_start(args,format);
    char line[160];const int n=vsnprintf(line,sizeof(line),format,args);
    va_end(args);
    if(strstr(line,"event limit")||strstr(line,"Queue EP")||strstr(line,"Xfer Complete"))return n;
    for(int i=0;i<n&&i<int(sizeof(line))-1&&trace_size+1<sizeof(trace_buffer);++i){
        const char c=line[i];
        if(c=='\r')continue;
        trace_buffer[trace_size++]=(c=='\n'||c==' ')?'|':c;
    }
    return n;
}
std::string usb_device_mtp_status() {
    return "mtp="+std::string(running.load()&&tud_mtp_mounted()?"mounted":"idle")+
        " mtp_session="+std::to_string(mtp_session_open.load()?1:0)+
        " mtp_transactions="+std::to_string(mtp_transactions.load())+
        " mtp_errors="+std::to_string(mtp_failures.load())+" usb_trace="+std::string(trace_buffer,trace_size);
}
int usb_device_read(uint8_t* bytes,size_t capacity) {
    std::unique_lock<std::mutex> lock(queue_mutex,std::try_to_lock);
    if(!running.load())return -1;
    if(!lock.owns_lock()||!bytes||!connected.load())return 0;
    return int(receive_queue.pop(bytes,capacity));
}
int usb_device_write(const uint8_t* bytes,size_t count) {
    std::unique_lock<std::mutex> lock(queue_mutex,std::try_to_lock);
    if(!running.load())return -1;
    if(!lock.owns_lock()||!bytes||!connected.load())return 0;
    const auto accepted=transmit_queue.push(bytes,count);
    if(accepted)output_drained.store(false);
    return int(accepted);
}
bool usb_device_connected(){return connected.load();}
bool usb_device_output_drained(){return running.load() && output_drained.load();}
uint32_t usb_device_output_epoch(){return output_epoch.load();}
uint32_t usb_device_output_discard_epoch(){return output_discard_epoch.load();}
Status usb_device_prepare_restart() {
    std::lock_guard<std::mutex> lock(lifecycle_mutex);
    if(running.load() && !output_drained.load())
        return Status::failure("usb_output_pending","Cannot restart before USB output completes");
    stop_locked();
    if(phy)return Status::failure("usb_detach_failed","Cannot restore recovery PHY before USB stack detaches");
    if(download_phy)return {};
    usb_phy_config_t config{};
    config.controller=USB_PHY_CTRL_SERIAL_JTAG;config.target=USB_PHY_TARGET_INT;
    return idf_status(usb_new_phy(&config,&download_phy),"Restore Serial/JTAG PHY for software restart");
}
}

// Composite CDC ACM + MTP (SD card and interface flash as two MTP storages). Interface association gives desktop
// hosts an unambiguous CDC function inside the composite device; the MTP interface is class 6/1/1 (still image,
// PIMA 15740), which Linux (libmtp/gvfs), Windows and macOS MTP clients recognize without drivers.
namespace smoothie_control::platform {
namespace { void (*dfu_detach_handler)()=nullptr; }
void usb_device_set_dfu_handler(void (*handler)()){dfu_detach_handler=handler;}
}
extern "C" {
void tud_cdc_tx_complete_cb(uint8_t interface) {
    using namespace smoothie_control::platform;
    // TinyUSB calls this before submitting any remaining FIFO bytes. Empty
    // FIFO plus this completion therefore excludes an outstanding payload.
    if(interface==0 && payload_in_flight && tud_cdc_connected() &&
       tud_cdc_write_available()==CFG_TUD_CDC_TX_BUFSIZE) {
        payload_completed=true;payload_in_flight=false;
    }
}
void tud_mount_cb(){smoothie_control::platform::reset_queues.store(true);}
void tud_umount_cb(){
    smoothie_control::platform::connected.store(false);
    smoothie_control::platform::reset_queues.store(true);
    using namespace smoothie_control::platform;
    std::lock_guard<std::mutex> lock(mtp_mutex);
    if(responder_ptr)responder_ptr->reset();
    transfer={};mtp_events.clear();mtp_session_open.store(false);
}
void tud_cdc_line_state_cb(uint8_t,bool dtr,bool){
    if(dtr)return;
    smoothie_control::platform::connected.store(false);
    smoothie_control::platform::reset_queues.store(true);
}
// Application DFU runtime driver (class 0xFE, subclass 1, protocol 1): "dfu-util -e" sends DFU_DETACH, which asks the
// application to reboot into the ROM download bootloader, where esptool flashes the board.
uint16_t sc_dfu_open(uint8_t,tusb_desc_interface_t const* itf,uint16_t) {
    TU_VERIFY(itf->bInterfaceClass==TUSB_CLASS_APPLICATION_SPECIFIC&&itf->bInterfaceSubClass==1&&
              itf->bInterfaceProtocol==1,0);
    uint16_t length=sizeof(tusb_desc_interface_t);
    const uint8_t* next=tu_desc_next(itf);
    if(tu_desc_type(next)==TUSB_DESC_FUNCTIONAL)length+=tu_desc_len(next);
    return length;
}
bool sc_dfu_control(uint8_t rhport,uint8_t stage,tusb_control_request_t const* request) {
    if(stage!=CONTROL_STAGE_SETUP)return true;
    TU_VERIFY(request->bmRequestType_bit.recipient==TUSB_REQ_RCPT_INTERFACE);
    if(request->bmRequestType_bit.type==TUSB_REQ_TYPE_STANDARD&&request->bRequest==TUSB_REQ_SET_INTERFACE) {
        tud_control_status(rhport,request);return true;
    }
    TU_VERIFY(request->bmRequestType_bit.type==TUSB_REQ_TYPE_CLASS);
    if(request->bRequest==DFU_REQUEST_DETACH) {
        tud_control_status(rhport,request);
        if(smoothie_control::platform::dfu_detach_handler)smoothie_control::platform::dfu_detach_handler();
        return true;
    }
    if(request->bRequest==DFU_REQUEST_GETSTATUS) {
        static dfu_status_response_t response;
        memset(&response,0,sizeof(response));
        return tud_control_xfer(rhport,request,&response,sizeof(response));
    }
    return false;
}
void sc_dfu_init(void) {}
bool sc_dfu_deinit(void) {return true;}
void sc_dfu_reset(uint8_t) {}
usbd_class_driver_t const* usbd_app_driver_get_cb(uint8_t* driver_count) {
    static usbd_class_driver_t driver;
    driver={};
#if CFG_TUSB_DEBUG >= CFG_TUD_LOG_LEVEL
    driver.name="SC-DFU-RT";
#endif
    driver.init=sc_dfu_init;driver.deinit=sc_dfu_deinit;driver.reset=sc_dfu_reset;
    driver.open=sc_dfu_open;driver.control_xfer_cb=sc_dfu_control;
    *driver_count=1;
    return &driver;
}
const uint8_t* tud_descriptor_device_cb() {
    static const tusb_desc_device_t descriptor={
        sizeof(tusb_desc_device_t),TUSB_DESC_DEVICE,0x0200,
        TUSB_CLASS_MISC,MISC_SUBCLASS_COMMON,MISC_PROTOCOL_IAD,64,
        0x303a,0x4002,0x0100,1,2,3,1};
    return reinterpret_cast<const uint8_t*>(&descriptor);
}
const uint8_t* tud_descriptor_configuration_cb(uint8_t) {
    static const uint8_t descriptor[]={
        TUD_CONFIG_DESCRIPTOR(1,4,0,TUD_CONFIG_DESC_LEN+TUD_CDC_DESC_LEN+TUD_MTP_DESC_LEN+TUD_DFU_RT_DESC_LEN,0,250),
        TUD_CDC_DESCRIPTOR(0,4,0x81,8,0x02,0x82,64),
        // Four IN endpoints besides EP0 (CDC notify/data, MTP event/data): the S3 OTG controller has five.
        TUD_MTP_DESCRIPTOR(2,5,0x83,sizeof(mtp_event_t),16,0x03,0x84,64),
        TUD_DFU_RT_DESCRIPTOR(3,6,0x0d,1000,4096)};
    return descriptor;
}
const uint16_t* tud_descriptor_string_cb(uint8_t index,uint16_t) {
    static uint16_t descriptor[64];
    const char* strings[]={"","Smoothie Control",smoothie_control::platform::usb_product_name,
        smoothie_control::platform::serial_number,"Debug console","MTP","Firmware update (DFU)"};
    if(index==0){descriptor[0]=(TUSB_DESC_STRING<<8)|4;descriptor[1]=0x0409;return descriptor;}
    if(index>=sizeof(strings)/sizeof(strings[0]))return nullptr;
    const size_t size=std::min(size_t(63),strlen(strings[index]));
    descriptor[0]=uint16_t((TUSB_DESC_STRING<<8)|(2*size+2));
    for(size_t i=0;i<size;++i)descriptor[i+1]=uint8_t(strings[index][i]);
    return descriptor;
}
// MTP bulk-only transport: commands, data phases and responses move between TinyUSB and the responder.
int32_t tud_mtp_command_received_cb(tud_mtp_cb_data_t* cb_data) {
    using namespace smoothie_control::platform;
    auto* io=&cb_data->io_container;
    const auto* container=cb_data->command_container;
    std::lock_guard<std::mutex> lock(mtp_mutex);
    transfer={};
    io->header->len=mtp_header;  // discard the driver's partial DeviceInfo: the responder writes the whole dataset
    MtpCommand command;
    command.code=container->header.code;
    command.transaction_id=container->header.transaction_id;
    const uint32_t parameter_bytes=container->header.len>mtp_header?container->header.len-mtp_header:0;
    command.param_count=uint8_t(std::min<uint32_t>(parameter_bytes/4,5));
    for(uint8_t i=0;i<command.param_count;++i)command.params[i]=container->params[i];
    mtp_transactions.fetch_add(1);
    if(!responder_ptr){mtp_respond(io,MtpResponse{mtp::device_busy,{},0});return 0;}
    const auto reply=responder_ptr->handle(command);
    mtp_session_open.store(responder_ptr->session_open());
    if(reply.phase==MtpPhase::response){mtp_respond(io,reply.response);return 0;}
    if(reply.phase==MtpPhase::data_to_host) {
        if(reply.data_length>UINT32_MAX-mtp_header){responder_ptr->cancel();mtp_respond(io,MtpResponse{mtp::general_error,{},0});return 0;}
        transfer.length=reply.data_length;
        io->header->len=uint32_t(mtp_header+reply.data_length);
        mtp_fill(io->payload,size_t(std::min<uint64_t>(reply.data_length,CFG_TUD_MTP_EP_BUFSIZE-mtp_header)));
        tud_mtp_data_send(io);
        return 0;
    }
    // Host-to-device data. TinyUSB ends the phase when the container reaches header->len or on a zero-length
    // packet, never on a short packet. SendObject announces the object size (refused at SendObjectInfo when
    // unknown); a dataset (ObjectInfo, property value) is one short transfer, so header-only length ends it.
    if(reply.data_length>UINT32_MAX-mtp_header){responder_ptr->cancel();mtp_respond(io,MtpResponse{mtp::object_too_large,{},0});return 0;}
    transfer.out=true;
    transfer.length=reply.data_length;
    transfer.received=MtpOutTransfer{transfer.length};
    io->header->len=uint32_t(mtp_header+transfer.length);
    tud_mtp_data_receive(io);
    return 0;
}
int32_t tud_mtp_data_xfer_cb(tud_mtp_cb_data_t* cb_data) {
    using namespace smoothie_control::platform;
    auto* io=&cb_data->io_container;
    std::lock_guard<std::mutex> lock(mtp_mutex);
    if(!transfer.out) {
        const size_t count=size_t(std::min<uint64_t>(transfer.length-transfer.moved,CFG_TUD_MTP_EP_BUFSIZE));
        mtp_fill(io->payload,count);
        tud_mtp_data_send(io);
        return 0;
    }
    // MtpOutTransfer mirrors mtpd_xfer_cb (see its header). TinyUSB passes the endpoint buffer as io->payload,
    // except on a first transfer it reports on its own, where the header sits in front: io->payload is buffer + 12.
    const uint32_t total=cb_data->total_xferred_bytes;
    const bool headered=!transfer.received.started() && total==io->payload_bytes+mtp_header;
    const uint8_t* buffer=headered?io->payload-mtp_header:io->payload;
    const MtpOutChunk chunk=transfer.received.next(total,buffer);
    if(transfer.received.header_mismatch)transfer.failed=true;  // the host announced another size than SendObjectInfo did
    if(chunk.bytes)mtp_consume(chunk.data,chunk.bytes);
    const bool complete=chunk.complete;
    if(!complete)tud_mtp_data_receive(io);
    return 0;
}
int32_t tud_mtp_data_complete_cb(tud_mtp_cb_data_t* cb_data) {
    using namespace smoothie_control::platform;
    auto* io=&cb_data->io_container;
    std::lock_guard<std::mutex> lock(mtp_mutex);
    MtpResponse response{mtp::device_busy,{},0};
    if(responder_ptr) {
        if(transfer.cancelled){responder_ptr->cancel();response=MtpResponse{mtp::transaction_cancelled,{},0};}
        else if(transfer.failed){responder_ptr->cancel();response=MtpResponse{mtp::incomplete_transfer,{},0};}
        else if(cb_data->xfer_result!=XFER_RESULT_SUCCESS){responder_ptr->cancel();response=MtpResponse{mtp::incomplete_transfer,{},0};}
        else response=transfer.out?responder_ptr->finish_data_in():responder_ptr->finish_data_out();
    }
    transfer={};
    mtp_respond(io,response);
    return 0;
}
int32_t tud_mtp_response_complete_cb(tud_mtp_cb_data_t*){return 0;}
// Cancel: abandon the transaction (an unfinished upload publishes nothing); the data phase drains and the
// response reports Transaction_Cancelled.
bool tud_mtp_request_cancel_cb(tud_mtp_request_cb_data_t*) {
    using namespace smoothie_control::platform;
    std::lock_guard<std::mutex> lock(mtp_mutex);
    transfer.cancelled=true;
    if(responder_ptr)responder_ptr->cancel();
    return true;
}
bool tud_mtp_request_device_reset_cb(tud_mtp_request_cb_data_t*) {
    using namespace smoothie_control::platform;
    std::lock_guard<std::mutex> lock(mtp_mutex);
    if(responder_ptr)responder_ptr->cancel();
    transfer={};
    return true;
}
int32_t tud_mtp_request_get_device_status_cb(tud_mtp_request_cb_data_t* cb_data) {
    auto* words=reinterpret_cast<uint16_t*>(cb_data->buf);
    words[0]=4;
    words[1]=smoothie_control::platform::mtp::ok;
    return 4;
}
}

#endif
