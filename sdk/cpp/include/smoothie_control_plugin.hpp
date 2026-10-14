#pragma once
#include <smoothie_control_plugin.h>
namespace smoothie_control::guest {
/** Move-only ownership of SDK-delivered result bytes; no exceptions or RTTI. */
class Result final {
 sc_result value_{};
 public:
 explicit Result(sc_result value)noexcept:value_(value){}
 Result(const Result&)=delete;Result& operator=(const Result&)=delete;
 Result(Result&& other)noexcept:value_(other.value_){other.value_.envelope={nullptr,0};}
 Result& operator=(Result&& other)noexcept{if(this!=&other){sc_release_result(&value_);value_=other.value_;other.value_.envelope={nullptr,0};}return *this;}
 ~Result(){sc_release_result(&value_);}
 int32_t status()const noexcept{return value_.status;}
 bool is_success()const noexcept{return sc_result_is_success(&value_)!=0;}
 int32_t value(sc_json& output)const noexcept{return sc_result_value(&value_,&output);}
 int32_t error(sc_error_view& output)const noexcept{return sc_result_error(&value_,&output);}
 uint32_t request_id()const noexcept{return value_.request_id;}
 sc_json envelope()const noexcept{return {value_.envelope.data,value_.envelope.len};}
};
class Event final {
 sc_owned_bytes bytes_{};
 public:
 explicit Event(sc_owned_bytes bytes)noexcept:bytes_(bytes){}
 Event(const Event&)=delete;Event& operator=(const Event&)=delete;
 Event(Event&& other)noexcept:bytes_(other.bytes_){other.bytes_={nullptr,0};}
 ~Event(){sc_release_bytes(bytes_);}
 sc_json envelope()const noexcept{return {bytes_.data,bytes_.len};}
};
/** Consumer-owned receiver must outlive pending requests; shutdown retires every pending callback. */
class Receiver {
 // Receivers are consumer-owned. A protected nonvirtual destructor forbids deletion
 // through this interface and avoids hidden operator-delete/atexit runtime imports.
 protected:~Receiver()=default;
 public:virtual void completed(Result result)noexcept=0;
 sc_callback callback()noexcept{return {[](void* context,sc_result value){static_cast<Receiver*>(context)->completed(Result(value));},this};}
};
class Operations final {
 public:
 static bool has_capability(sc_text name)noexcept{return sc_has_capability(name)!=0;}
 static double now_ms()noexcept{return sc_host_now_ms();}
 static int32_t log(uint32_t level,sc_text text)noexcept{return sc_log(level,text);}
 static int32_t scene_present(sc_json screen,Receiver& r)noexcept{return sc_scene_present(screen,r.callback());}
 static int32_t navigate(sc_text target,sc_navigation_mode mode,Receiver& r)noexcept{return sc_navigation_request(target,mode,r.callback());}
 static int32_t back(Receiver& r)noexcept{return sc_navigation_back(r.callback());}
 static int32_t dialog_open(sc_json dialog,Receiver& r)noexcept{return sc_dialog_open(dialog,r.callback());}
 static int32_t dialog_close(sc_text id,const sc_json* value,Receiver& r)noexcept{return sc_dialog_close(id,value,r.callback());}
 static int32_t state_get(sc_text key,Receiver& r)noexcept{return sc_state_get(key,r.callback());}
 static int32_t state_set(sc_text key,sc_json value,Receiver& r)noexcept{return sc_state_set(key,value,r.callback());}
 static int32_t machine_request(sc_json intent,Receiver& r)noexcept{return sc_machine_request(intent,r.callback());}
 static int32_t sound_asset(sc_text path,Receiver& r)noexcept{return sc_sound_asset(path,r.callback());}
 static int32_t sound_tone(double hz,uint32_t ms,Receiver& r)noexcept{return sc_sound_tone(hz,ms,r.callback());}
 static int32_t asset_read(sc_text path,uint32_t offset,uint32_t length,sc_asset_encoding encoding,Receiver& r)noexcept{return sc_asset_read(path,offset,length,encoding,r.callback());}
 static int32_t finish(const sc_json* result,Receiver& r)noexcept{return sc_lifecycle_finish(result,r.callback());}
};
}
