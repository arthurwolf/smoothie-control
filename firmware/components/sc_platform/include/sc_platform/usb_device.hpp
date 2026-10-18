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
// Detaches OTG and restores the shared internal PHY to Serial/JTAG. Caller
// must enter ROM download mode and restart immediately after successful return.
Status usb_device_prepare_download();
}
