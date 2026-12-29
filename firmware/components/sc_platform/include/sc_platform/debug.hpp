#pragma once
#include "sdkconfig.h"
#include "sc_platform/boot_trace.hpp"
#include "smoothie_control/contracts.hpp"
#include <functional>
#include <string>
#include <vector>
#include <cstdint>
#if CONFIG_SC_DEBUG_USB || CONFIG_SC_USB_COMPOSITE
#include <esp_timer.h>
#endif
namespace smoothie_control::platform {
#if CONFIG_SC_DEBUG_USB || CONFIG_SC_USB_COMPOSITE
void debug_start(unsigned width,unsigned height,std::function<bool(InputEvent)>,std::function<bool(const std::string&,bool,bool)> buttons={},std::function<void()> repaint={});
void debug_stop();
/** Boot breadcrumb shown by the console `info` command; pointer must have static storage duration. */
void debug_stage(const char*);
void debug_poll();
// Runs on the scheduler during debug_poll; providers must not perform blocking I/O.
// True while the console runs a line submitted by debug_remote_command (the web console).
bool debug_command_from_web();
#if CONFIG_SC_USB_COMPOSITE
// Scheduler only. Wait for the serial reply to drain and detach USB before restarting.
bool debug_schedule_normal_restart();
#endif
void debug_console_extension(std::function<std::string(const std::vector<std::string>&)> provider);
bool debug_maintenance_mode();
/** Runs one console command (without the request id, e.g. "fs ls /") on the scheduler turn on behalf of another task
 *  (the HTTP console). The timeout bounds admission after acquiring the caller gate. Once accepted the
 *  caller waits for completion. Reply is the text after "SCDBG1 <id> " without the newline.
 *  An exception after acceptance reports "ERR uncertain" because the command may have acted.
 *  Returns false when the scheduler did not take the command in time. One command at a time; concurrent callers wait. */
bool debug_remote_command(const std::string& line,std::string& reply,unsigned timeout_ms);
#if CONFIG_SC_WEB_CONSOLE
namespace http_file { class Download; }
void debug_download_provider(std::function<bool(http_file::Download&)> provider);
bool debug_remote_download(http_file::Download& file, unsigned timeout_ms);
#endif
// A pending trial requires a current CDC ping. An SDK-valid ordinary boot may
// reuse that historical proof if the composite session starts this boot.
bool debug_recovery_usable(bool sdk_valid_at_boot);
// Read-only status providers for the `network` and `settings` console commands; both run on the scheduler turn.
void debug_status_providers(std::function<std::string()> network_json,std::function<std::string()> settings_dump,
                            std::function<std::string()> boot_status={});
/** Provider of the `buttons` debug command body; runs on the debug poll, so it must only read atomics and GPIO levels. */
void debug_button_status(std::function<std::string()> provider);
/** Provider of the `storage` reply (interface flash mount and MTP state, also appended to `info`); runs on the
 *  scheduler turn, so it must only read atomics or lock-protected state. */
void debug_storage_status(std::function<std::string()> provider);
void debug_flush(int,int,int,int,const uint8_t*,bool last,uint64_t revision=0);
void debug_present();
void debug_complete();
const uint16_t *debug_completed_pixels(unsigned width,unsigned height);
void debug_fail_frame();
void debug_record(const char*,uint64_t duration=0,uint64_t value=0);
/** Console request id of the input being admitted right now (0 outside the sink call); lets the sink tag the event it queues. */
uint64_t debug_input_request_id();
/** "stage=ms ..." for the first 64 boot stages, milliseconds since reset (the `stages` console command). */
std::string debug_stage_timeline();
struct DebugSpan {const char* name;int64_t at=esp_timer_get_time();explicit DebugSpan(const char* n):name(n){}~DebugSpan(){debug_record(name,esp_timer_get_time()-at);}};
#else
inline void debug_start(unsigned,unsigned,std::function<bool(InputEvent)>,std::function<bool(const std::string&,bool,bool)> = {},std::function<void()> = {}){ }
inline void debug_stop(){}
inline void debug_stage(const char* name){boot_trace_stage(name);}
inline std::string debug_stage_timeline(){return {};}
inline uint64_t debug_input_request_id(){return 0;}
inline void debug_poll(){}
inline bool debug_command_from_web(){return false;}
inline void debug_console_extension(std::function<std::string(const std::vector<std::string>&)>){}
inline bool debug_maintenance_mode(){return false;}
inline bool debug_remote_command(const std::string&,std::string&,unsigned){return false;}
inline bool debug_recovery_usable(bool){return false;}
inline void debug_status_providers(std::function<std::string()>,std::function<std::string()>,
                                   std::function<std::string()> = {}){}
inline void debug_button_status(std::function<std::string()>){}
inline void debug_storage_status(std::function<std::string()>){}
inline void debug_flush(int,int,int,int,const uint8_t*,bool,uint64_t=0){}
inline void debug_present(){}
inline void debug_complete(){}
inline const uint16_t *debug_completed_pixels(unsigned,unsigned){return nullptr;}
inline void debug_fail_frame(){}
inline void debug_record(const char*,uint64_t=0,uint64_t=0){}
struct DebugSpan {explicit DebugSpan(const char*){}};
#endif
}
