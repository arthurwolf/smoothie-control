#pragma once
#include "base.hpp"
namespace smoothie_control::platform {
Status usb_device_start();
// Stop waits for the USB task to detach before releasing stack/PHY resources.
void usb_device_stop();
// Nonblocking: returns bytes accepted/read, zero for backpressure, -1 if stopped.
// A short write leaves the unaccepted suffix owned by the caller for retry.
int usb_device_read(uint8_t* bytes,size_t capacity);
int usb_device_write(const uint8_t* bytes,size_t count);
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
}
