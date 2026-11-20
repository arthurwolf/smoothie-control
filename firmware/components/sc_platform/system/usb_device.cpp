#include <sdkconfig.h>
#if CONFIG_SC_USB_COMPOSITE
#include <sc_platform/usb_device.hpp>
#include <sc_platform/debug.hpp>
#include <sc_platform/usb_storage.hpp>
#include <esp_private/usb_phy.h>
#include <esp_mac.h>
#include <freertos/semphr.h>
#include <tusb.h>
#include <cstring>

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
        for(size_t i=0;i<accepted;++i)bytes[(head+count+i)%bytes.size()]=source[i];
        count+=accepted;return accepted;
    }
    size_t pop(uint8_t* destination,size_t size) {
        const size_t copied=std::min(size,count);
        for(size_t i=0;i<copied;++i)destination[i]=bytes[(head+i)%bytes.size()];
        head=(head+copied)%bytes.size();count-=copied;return copied;
    }
};
std::mutex lifecycle_mutex,queue_mutex;
ByteQueue receive_queue,transmit_queue;
std::atomic<bool> running{false},connected{false},reset_queues{true},stack_detached{true};
std::atomic<bool> output_drained{true};
std::atomic<uint32_t> output_epoch{0},output_discard_epoch{0};
// These two fields are used only by the USB task and its TinyUSB callbacks.
bool payload_completed=true,payload_in_flight=false;
SemaphoreHandle_t stopped=nullptr;
usb_phy_handle_t phy=nullptr,download_phy=nullptr;
char serial_number[13]{};
void usb_task(void*) {
    uint8_t buffer[512];
    bool session_online=false;
    while(running.load()) {
        tud_task_ext(1,false);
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
        const auto available=tud_cdc_write_available();
        const auto count=std::min({transmit_queue.count,size_t(available),sizeof(buffer)});
        if(count) {
            for(size_t i=0;i<count;++i)buffer[i]=transmit_queue.bytes[(transmit_queue.head+i)%transmit_queue.bytes.size()];
            // Consume only bytes actually accepted by TinyUSB, including short writes.
            const auto accepted=tud_cdc_write(buffer,count);
            if(accepted){payload_completed=false;payload_in_flight=true;}
            transmit_queue.pop(buffer,accepted);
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
Status usb_device_start() {
    std::lock_guard<std::mutex> lock(lifecycle_mutex);
    if(running.load())return {};
    if(phy)return Status::failure("usb_detach_failed","USB stack did not detach; restart required");
    if(download_phy)return Status::failure("usb_download_pending","Serial/JTAG PHY reserved for ROM recovery");
    uint8_t mac[6]{};
    auto result=esp_read_mac(mac,ESP_MAC_WIFI_STA);
    if(result!=ESP_OK)return idf_status(result,"USB serial identity");
    snprintf(serial_number,sizeof(serial_number),"%02X%02X%02X%02X%02X%02X",mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);
    usb_phy_config_t config{};
    config.controller=USB_PHY_CTRL_OTG;config.target=USB_PHY_TARGET_INT;
    config.otg_mode=USB_OTG_MODE_DEVICE;config.otg_speed=USB_PHY_SPEED_FULL;
    debug_stage("usb_phy_create");
    result=usb_new_phy(&config,&phy);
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
    if(xTaskCreate(usb_task,"sc_usb",6144,nullptr,5,nullptr)!=pdPASS) {
        running.store(false);stack_detached.store(tusb_deinit(0));vSemaphoreDelete(stopped);stopped=nullptr;
        if(stack_detached.load()){usb_del_phy(phy);phy=nullptr;}
        return Status::failure("out_of_memory","USB task");
    }
    debug_stage("usb_device_ready");
    return {};
}
void usb_device_stop(){std::lock_guard<std::mutex> lock(lifecycle_mutex);stop_locked();}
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

// Composite CDC ACM + two independent mass-storage LUNs. Interface association
// gives desktop hosts an unambiguous CDC function inside the composite device.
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
}
void tud_cdc_line_state_cb(uint8_t,bool dtr,bool){
    if(dtr)return;
    smoothie_control::platform::connected.store(false);
    smoothie_control::platform::reset_queues.store(true);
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
        TUD_CONFIG_DESCRIPTOR(1,3,0,TUD_CONFIG_DESC_LEN+TUD_CDC_DESC_LEN+TUD_MSC_DESC_LEN,0,250),
        TUD_CDC_DESCRIPTOR(0,4,0x81,8,0x02,0x82,64),
        TUD_MSC_DESCRIPTOR(2,5,0x03,0x83,64)};
    return descriptor;
}
const uint16_t* tud_descriptor_string_cb(uint8_t index,uint16_t) {
    static uint16_t descriptor[64];
    const char* strings[]={"","Smoothie Control","Smoothie Control Console + Storage",
        smoothie_control::platform::serial_number,"Debug console","SD and default content"};
    if(index==0){descriptor[0]=(TUSB_DESC_STRING<<8)|4;descriptor[1]=0x0409;return descriptor;}
    if(index>=sizeof(strings)/sizeof(strings[0]))return nullptr;
    const size_t size=std::min(size_t(63),strlen(strings[index]));
    descriptor[0]=uint16_t((TUSB_DESC_STRING<<8)|(2*size+2));
    for(size_t i=0;i<size;++i)descriptor[i+1]=uint8_t(strings[index][i]);
    return descriptor;
}
uint8_t tud_msc_get_maxlun_cb(){return 2;} // TinyUSB expects a count, not highest index.
void tud_msc_inquiry_cb(uint8_t lun,uint8_t vendor[8],uint8_t product[16],uint8_t revision[4]) {
    memcpy(vendor,"SMOOTHIE",8);memcpy(product,lun==0?"SD content      ":"Default content ",16);memcpy(revision,"0001",4);
}
bool tud_msc_test_unit_ready_cb(uint8_t lun) {
    if(smoothie_control::platform::usb_storage_ready(lun))return true;
    tud_msc_set_sense(lun,SCSI_SENSE_NOT_READY,0x3a,0);return false;
}
void tud_msc_capacity_cb(uint8_t lun,uint32_t* blocks,uint16_t* size){smoothie_control::platform::usb_storage_capacity(lun,*blocks,*size);}
bool tud_msc_is_writable_cb(uint8_t lun){return smoothie_control::platform::usb_storage_writable(lun);}
bool tud_msc_start_stop_cb(uint8_t lun,uint8_t,bool start,bool eject) {
    if(!eject)return tud_msc_test_unit_ready_cb(lun);
    if(smoothie_control::platform::usb_storage_eject(lun,start))return true;
    tud_msc_set_sense(lun,SCSI_SENSE_NOT_READY,0x53,0x02);return false;
}
static bool storage_range_valid(uint8_t lun,uint32_t lba,uint32_t offset,uint32_t bytes) {
    uint32_t blocks=0;uint16_t block_size=0;
    smoothie_control::platform::usb_storage_capacity(lun,blocks,block_size);
    const uint64_t start=uint64_t(lba)*block_size+offset;
    const uint64_t capacity=uint64_t(blocks)*block_size;
    if(block_size && start<=capacity && bytes<=capacity-start)return true;
    tud_msc_set_sense(lun,SCSI_SENSE_ILLEGAL_REQUEST,0x21,0);return false;
}
int32_t tud_msc_read10_cb(uint8_t lun,uint32_t lba,uint32_t offset,void* buffer,uint32_t bytes) {
    if(!tud_msc_test_unit_ready_cb(lun))return -1;
    if(!storage_range_valid(lun,lba,offset,bytes))return -1;
    const auto result=smoothie_control::platform::usb_storage_read(lun,lba,offset,buffer,bytes);
    if(result<0)tud_msc_set_sense(lun,SCSI_SENSE_MEDIUM_ERROR,0x11,0);
    return result;
}
int32_t tud_msc_write10_cb(uint8_t lun,uint32_t lba,uint32_t offset,uint8_t* buffer,uint32_t bytes) {
    if(!tud_msc_test_unit_ready_cb(lun))return -1;
    if(!tud_msc_is_writable_cb(lun)){tud_msc_set_sense(lun,SCSI_SENSE_DATA_PROTECT,0x27,0);return -1;}
    if(!storage_range_valid(lun,lba,offset,bytes))return -1;
    const auto result=smoothie_control::platform::usb_storage_write(lun,lba,offset,buffer,bytes);
    if(result<0)tud_msc_set_sense(lun,SCSI_SENSE_MEDIUM_ERROR,0x0c,0);
    return result;
}
int32_t tud_msc_scsi_cb(uint8_t lun,const uint8_t command[16],void*,uint16_t) {
    // Block writes are synchronous; no additional write-back cache to flush.
    if(command[0]==0x35)return tud_msc_test_unit_ready_cb(lun)?0:-1;
    tud_msc_set_sense(lun,SCSI_SENSE_ILLEGAL_REQUEST,0x20,0);return -1;
}
}

#endif
