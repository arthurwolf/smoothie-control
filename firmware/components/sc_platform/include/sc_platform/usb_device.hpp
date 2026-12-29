#pragma once
#include "base.hpp"
#include <string>
namespace smoothie_control::platform {
// Product/MTP device name shown by the host; call before usb_device_start (empty keeps the default).
void usb_device_set_name(const std::string& name);
// Called (from the USB task) when the host sends DFU_DETACH; the application schedules a reboot into ROM download.
void usb_device_set_dfu_handler(void (*handler)());
Status usb_device_start();
// Stop waits for the USB task to detach before releasing stack/PHY resources.
void usb_device_stop();
// Nonblocking: returns bytes accepted/read, zero for backpressure, -1 if stopped.
// A short write leaves the unaccepted suffix owned by the caller for retry.
// Both operations check the connection epoch under the queue lock. A stale
// scheduler turn must not consume or send bytes belonging to a later host.
int usb_device_read(uint8_t* bytes,size_t capacity,uint32_t epoch);
int usb_device_write(const uint8_t* bytes,size_t count,uint32_t epoch);
bool usb_device_connected();
// True only after queued output has completed a CDC transfer, not merely after
// it has been copied into TinyUSB. Dropped output does not count as drained.
bool usb_device_output_drained();
// Sticky queue-reset identity survives disconnect/reconnect between scheduler
// polls. The discard epoch changes only when reset drops incomplete output.
uint32_t usb_device_output_epoch();
uint32_t usb_device_output_discard_epoch();
// Detaches OTG and restores the shared internal PHY to Serial/JTAG for every
// software restart. Caller must restart immediately after successful return;
// only an explicit download request sets the ROM download boot register.
Status usb_device_prepare_restart();

class MtpResponder;
// USB serial number string (Wi-Fi station MAC as 12 hex digits), also the MTP device serial.
bool usb_device_serial(std::string& out);
// Attaches the MTP responder the composite device's MTP interface serves (nullptr detaches: the interface then
// answers Device_Busy). The responder must outlive its attachment; detaching waits for any running callback.
void usb_device_set_mtp(MtpResponder* responder);
// "mtp=mounted|idle mtp_session=0|1 mtp_transactions=N mtp_errors=N"; safe from any task.
std::string usb_device_mtp_status();
}
