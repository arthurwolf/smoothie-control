#pragma once
#define CFG_TUSB_MCU OPT_MCU_ESP32S3
#define CFG_TUSB_OS OPT_OS_FREERTOS
#define CFG_TUSB_RHPORT0_MODE (OPT_MODE_DEVICE | OPT_MODE_FULL_SPEED)
// Diagnostic: TinyUSB debug output goes to a small in-RAM buffer shown by the "info" console command (usb_trace=).
#define CFG_TUSB_DEBUG 2
#define CFG_TUSB_DEBUG_PRINTF sc_usb_trace
#define CFG_TUD_ENDPOINT0_SIZE 64
#define CFG_TUD_CDC 1
#define CFG_TUD_MSC 0
#define CFG_TUD_MTP 1
// The built-in DFU runtime driver is not used: it matches subclass 1 / protocol 1 without checking the class, so it
// claims the MTP interface (6/1/1) first. usb_device.cpp registers an application DFU runtime driver instead.
// Pump the application CDC queues between USB events, including MTP transactions.
// This bounds event batching, not the duration of an individual file operation.
#define CFG_TUD_TASK_EVENTS_PER_RUN 1
#define CFG_TUD_CDC_RX_BUFSIZE 1024
#define CFG_TUD_CDC_TX_BUFSIZE 1024
#define CFG_TUD_CDC_EP_BUFSIZE 64
// The MTP driver detects full-buffer completion with a mask: the buffer size must be a power of two.
#define CFG_TUD_MTP_EP_BUFSIZE 4096
#define CFG_TUD_MTP_EP_CONTROL_BUFSIZE 16
// The driver pre-fills a DeviceInfo dataset from these macros; usb_device.cpp discards it and sends the complete
// dataset built by MtpResponder (firmware/components/sc_platform/storage/mtp_responder.cpp), the single source.
#define CFG_TUD_MTP_DEVICEINFO_EXTENSIONS "microsoft.com: 1.0; "
#define CFG_TUD_MTP_DEVICEINFO_SUPPORTED_OPERATIONS MTP_OP_GET_DEVICE_INFO
#define CFG_TUD_MTP_DEVICEINFO_SUPPORTED_EVENTS MTP_EVENT_OBJECT_ADDED
#define CFG_TUD_MTP_DEVICEINFO_SUPPORTED_DEVICE_PROPERTIES MTP_DEV_PROP_DEVICE_FRIENDLY_NAME
#define CFG_TUD_MTP_DEVICEINFO_CAPTURE_FORMATS MTP_OBJ_FORMAT_UNDEFINED
#define CFG_TUD_MTP_DEVICEINFO_PLAYBACK_FORMATS MTP_OBJ_FORMAT_UNDEFINED
#define CFG_TUSB_MEM_ALIGN __attribute__((aligned(4)))
