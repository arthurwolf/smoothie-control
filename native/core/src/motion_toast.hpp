#pragma once
// Queued-request toasts: a translucent, click-through notice that names a machine request (a jog, a move, a setpoint)
// from the moment it is sent until the machine has finished it. Several jogs of one axis accumulate into one toast.
// The toasts exist only in the frame the runtime emits; the stored frame that input hit-testing reads never contains
// them, and they are non-interactive, so every press goes to the screen underneath.
#include "draw.hpp"
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace smoothie_control::detail {
class MotionToasts {
public:
 static constexpr double kBoxOpacity=0.3;        // the notice is 70 % transparent, so the controls underneath show through
 static constexpr double kTextOpacity=0.7;       // its text stays legible over them
 static constexpr std::uint64_t kFadeMs=250;     // quick fade once the request is finished
 static constexpr std::uint64_t kLingerMs=700;   // setpoint-style changes stay a moment after the controller acknowledged them
 static constexpr std::uint64_t kStaleMs=60000;  // a toast whose end is never observed leaves anyway
 struct Entry {
  std::string key,label;std::uint64_t started=0;
  bool motion=false;double total=0;std::string axis,unit;
  std::size_t outstanding=0;                       // requests sent and not yet answered
  bool answered=false;double answered_machine_ts=0;std::uint64_t answered_at=0;
  std::optional<std::uint64_t> finished;
 };
 /** Which requests get a toast, and the label and grouping it shows. Returns false for requests with no queued effect. */
 bool add(const MachineIntent& intent,std::uint64_t now){
  using K=MachineIntent::Kind;
  Entry fresh;fresh.started=now;
  switch(intent.kind){
   case K::jog:fresh.key="jog:"+intent.axis;fresh.motion=true;fresh.total=intent.delta;fresh.axis=intent.axis;fresh.unit=rotary(intent.axis)?"\xC2\xB0":" mm";break;
   case K::set_babystep:fresh.key="babystep:"+intent.axis;fresh.total=intent.delta;fresh.axis=intent.axis;fresh.unit=" mm";break;
   case K::move_absolute_xy:if(!intent.absolute_target)return false;fresh.key="move_xy";fresh.motion=true;fresh.label="Move to X"+number(intent.absolute_target->x)+" Y"+number(intent.absolute_target->y);break;
   case K::home:{fresh.key="home";fresh.motion=true;std::string axes;for(const auto& a:intent.axes)axes+=" "+upper(a);fresh.label=axes.empty()?"Homing":"Homing"+axes;break;}
   case K::set_output:fresh.key="output:"+intent.output_id;fresh.label=upper(intent.output_id)+" "+number(intent.value)+(intent.unit=="celsius"?"\xC2\xB0""C":intent.unit=="percent"?"%":"");break;
   case K::set_override:fresh.key="override:"+intent.target;fresh.label=capitalised(intent.target)+" "+number(intent.percent)+"%";break;
   case K::set_z_offset:fresh.key="z_offset";fresh.label="Z offset "+number(intent.value)+" mm";break;
   case K::set_tool:fresh.key="tool";fresh.label="Tool "+number(intent.tool);break;
   case K::set_work_offset:fresh.key="work_offset";fresh.label="Work offset "+number(intent.index);break;
   default:return false;
  }
  for(auto& e:entries_){
   if(e.key!=fresh.key||e.finished)continue;
   if(!fresh.axis.empty())e.total+=fresh.total;else e.label=fresh.label;
   e.outstanding++;e.answered=false;e.started=now;
   relabel(e);return true;
  }
  fresh.outstanding=1;relabel(fresh);entries_.push_back(std::move(fresh));return true;
 }
 /** The newest request of a toast has been answered. A rejected request takes its own contribution out again. */
 void answered(const MachineIntent& intent,bool ok,double machine_ts,std::uint64_t now){
  for(auto& e:entries_){
   if(e.finished||!matches(e,intent))continue;
   if(e.outstanding>0)e.outstanding--;
   if(!ok&&!e.axis.empty())e.total-=intent.delta;
   if(!e.axis.empty())relabel(e);
   if(!ok&&e.outstanding==0&&(e.axis.empty()||std::fabs(e.total)<1e-9)){e.finished=now;return;}
   if(e.outstanding==0){e.answered=true;e.answered_machine_ts=machine_ts;e.answered_at=now;}
   return;
  }
 }
 void pointer(double x,double y){px_=x;py_=y;seen_=true;}
 /** Advances the toasts. `state` and `machine_ts` are the machine snapshot's state and observation time. True when a redraw is due. */
 bool update(const std::string& state,double machine_ts,std::uint64_t now){
  bool changed=false;
  for(auto& e:entries_){
   if(!e.finished){
    bool done=false;
    if(e.answered){done=e.motion?(state=="Idle"&&machine_ts>e.answered_machine_ts):now-e.answered_at>=kLingerMs;}
    if(now-e.started>=kStaleMs)done=true;
    if(done){e.finished=now;changed=true;}
   }
  }
  for(auto i=entries_.begin();i!=entries_.end();){if(i->finished&&now-*i->finished>=kFadeMs){i=entries_.erase(i);changed=true;}else ++i;}
  return changed||fading(now);
 }
 bool active()const{return !entries_.empty();}
 bool fading(std::uint64_t now)const{for(const auto& e:entries_)if(e.finished&&now-*e.finished<kFadeMs)return true;return false;}
 void clear(){entries_.clear();}
 /** Appends the toasts to a frame: stacked at the corner farthest from the last press. */
 void append(RenderFrame& frame,std::uint64_t now)const{
  if(entries_.empty()||!frame.theme_tokens)return;
  const auto& theme=*frame.theme_tokens;const auto& vp=frame.viewport;
  const double margin=8,gap=4,height=30;
  const bool right=!seen_||px_<vp.width/2,bottom=!seen_||py_<vp.height/2;   // farthest corner: opposite the press
  double y=bottom?vp.height-margin-height:margin;
  std::size_t index=0;
  for(const auto& e:entries_){
   const double width=std::min(vp.width-2*margin,double(e.label.size())*9+28);
   const double x=right?vp.width-margin-width:margin;
   double fade=1.0;if(e.finished)fade=1.0-double(now-*e.finished)/double(kFadeMs);
   if(fade<=0)continue;const double box_opacity=kBoxOpacity*fade,text_opacity=kTextOpacity*fade;
   const Rect box{x,y,width,height};
   RenderNode pill;pill.id="~toast."+std::to_string(index)+".box";pill.kind=PrimitiveKind::container;pill.bounds=box;pill.clip=box;pill.decoration=true;
   pill.interaction.enabled=false;pill.style.background=pick(theme,{"surface_raised","surface","background"},"#2b2b2b");pill.style.border_color=pick(theme,{"accent","primary"},"#4c9be8");pill.style.border_width=1;pill.style.radius=height/2;pill.style.opacity=box_opacity;
   RenderNode label;label.id="~toast."+std::to_string(index)+".text";label.kind=PrimitiveKind::text;label.bounds=box;label.clip=box;label.decoration=true;label.text=e.label;
   label.interaction.enabled=false;label.style.foreground=pick(theme,{"foreground","on_surface"},"#ffffff");label.style.text_role="body";label.style.opacity=text_opacity;
   frame.nodes.push_back(std::move(pill));frame.nodes.push_back(std::move(label));
   y+=bottom?-(height+gap):(height+gap);index++;
  }
  frame.dirty_regions.clear();frame.dirty_regions.push_back({0,0,vp.width,vp.height});
 }
private:
 std::vector<Entry> entries_;double px_=0,py_=0;bool seen_=false;
 static std::string pick(const ThemeTokens& theme,std::initializer_list<const char*> names,const char* fallback){for(const char* name:names)if(auto c=theme_color(theme,name))return *c;return fallback;}
 static bool rotary(const std::string& axis){return axis=="a"||axis=="b"||axis=="c"||axis=="A"||axis=="B"||axis=="C";}
 static std::string upper(std::string s){for(auto& c:s)c=char(std::toupper((unsigned char)c));return s;}
 static std::string capitalised(std::string s){if(!s.empty())s[0]=char(std::toupper((unsigned char)s[0]));return s;}
 static std::string number(double v){char buffer[40];std::snprintf(buffer,sizeof buffer,"%.3f",v);std::string s=buffer;while(!s.empty()&&s.back()=='0')s.pop_back();if(!s.empty()&&s.back()=='.')s.pop_back();return s==""||s=="-0"?"0":s;}
 static bool matches(const Entry& e,const MachineIntent& intent){
  using K=MachineIntent::Kind;
  switch(intent.kind){
   case K::jog:return e.key=="jog:"+intent.axis;
   case K::set_babystep:return e.key=="babystep:"+intent.axis;
   case K::move_absolute_xy:return e.key=="move_xy";
   case K::home:return e.key=="home";
   case K::set_output:return e.key=="output:"+intent.output_id;
   case K::set_override:return e.key=="override:"+intent.target;
   case K::set_z_offset:return e.key=="z_offset";
   case K::set_tool:return e.key=="tool";
   case K::set_work_offset:return e.key=="work_offset";
   default:return false;
  }
 }
 static void relabel(Entry& e){
  if(e.axis.empty())return;
  const std::string sign=e.total>0?"+":"";
  const bool babystep=e.key.rfind("babystep:",0)==0;
  e.label=(babystep?"Babystep ":"")+upper(e.axis)+" "+sign+number(e.total)+e.unit;
 }
};
}
