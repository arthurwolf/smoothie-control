#pragma once
#include <smoothie_control/contracts.hpp>
#include <algorithm>
#include <cmath>
#include <utility>

namespace smoothie_control::detail {
// Visual layer only. The caller owns alarm lifetime, input routing and commands.
struct AlarmOverlayGeometry { Rect panel, unlock, home; };
inline AlarmOverlayGeometry alarm_geometry(const Viewport& viewport) {
 const double w=std::max(0.0,viewport.width), h=std::max(0.0,viewport.height);
 const bool round=viewport.shape==Viewport::Shape::round;
 const double side=std::min(w,h)/std::sqrt(2.0);
 const double pw=std::min(640.0,(round?side:w)*0.9);
 const bool stacked=pw<220 && h>=320;
 const double ph=std::min(stacked?400.0:300.0,(round?side:h)*0.9);
 const double pad=std::min({12.0,pw/18,ph/20});
 const double bh=std::min(60.0,std::max(40.0,ph*0.2));
 const double bw=std::max(0.0,stacked?pw-2*pad:(pw-3*pad)/2);
 AlarmOverlayGeometry g;
 g.panel={(w-pw)/2,(h-ph)/2,pw,ph};
 g.unlock={g.panel.x+pad,g.panel.y+ph-pad-bh-(stacked?bh+pad:0),bw,bh};
 g.home={stacked?g.unlock.x:g.unlock.x+bw+pad,g.panel.y+ph-pad-bh,bw,bh};
 return g;
}
inline AlarmOverlayGeometry append_alarm_overlay(RenderFrame& frame, const std::string& reason, bool confirming = false, bool connected = false, int focus = 0, bool home_confirming = false, bool unlocking = false, bool local_setup = false, const std::string& setup_error = {}) {
 const double w=frame.viewport.width,h=frame.viewport.height;
 const auto g=alarm_geometry(frame.viewport);
 const double pw=g.panel.width,ph=g.panel.height,pad=g.unlock.x-g.panel.x;
 const Rect viewport{0,0,w,h};
 for(auto& existing:frame.nodes){existing.interaction.enabled=false;existing.interaction.focused=false;existing.decoration=true;}
 frame.focus_id=std::optional<std::string>(focus==0&&(connected||local_setup)?(connected?"~alarm.unlock":"~alarm.setup"):"~alarm.home");
 RenderNode backdrop;backdrop.id="~alarm.backdrop";backdrop.kind=PrimitiveKind::canvas;backdrop.bounds=viewport;backdrop.clip=viewport;backdrop.style.background="#e51b23";backdrop.interaction.enabled=false;
 // Diagonal stripes are clipped to the viewport by each host.
 const double stripe=std::max({12.0,std::min(w,h)/12,(w+h)/32});
 for(double x=-h;x<w;x+=stripe*2){
  // Broad opaque color bands approximate a blurred transition on both renderers.
  for(const auto& band: {std::pair<double,const char*>{1.38,"#e83620"}, {1.20,"#eb551b"}, {1.02,"#ef7416"}, {0.84,"#f39311"}, {0.66,"#f7b20c"}, {0.48,"#fbd007"}, {0.30,"#ffe600"}}){
   DrawPrimitive p;p.kind=DrawPrimitive::Kind::line;p.points={{x,0},{x+h,h}};p.width=stripe*band.first;p.color=band.second;backdrop.draw.push_back(std::move(p));
  }
 }
 frame.nodes.push_back(std::move(backdrop));
 auto node=[&](const char* id,PrimitiveKind kind,const Rect& bounds,const char* background,const std::string& text){RenderNode n;n.id=id;n.kind=kind;n.bounds=bounds;n.clip=viewport;n.style.background=background;n.style.foreground="#ffffff";n.text=text;n.interaction.enabled=false;return n;};
 frame.nodes.push_back(node("~alarm.panel",PrimitiveKind::container,g.panel,"#241d17",""));
 const double title_h=std::min(50.0,ph*0.18);
 auto title=node("~alarm.title",PrimitiveKind::text,{g.panel.x+pad,g.panel.y+pad,std::max(0.0,pw-2*pad),title_h},"#a90013","ALARM");title.style.text_role="title";title.font_size=std::min({28.0,title_h*0.75,title.bounds.width/4});frame.nodes.push_back(std::move(title));
 const std::string cause=reason.empty()?"Alarm · cause unknown":reason;
 auto detail=connected&&unlocking?cause+"\nUnlock requested · waiting for controller":connected?cause+"\nController halted. Check before unlocking.":
                             "Connection lost · motion unknown\nLast report: "+cause;
 if(!connected&&local_setup&&!setup_error.empty())detail+="\n"+setup_error;
 auto message=node("~alarm.reason",PrimitiveKind::text,{g.panel.x+pad,g.panel.y+pad+title_h,std::max(0.0,pw-2*pad),std::max(0.0,g.unlock.y-g.panel.y-2*pad-title_h)},"#00000000",detail);
 message.a11y.label=detail;
 message.font_size=ph<150?12:pw>=520&&ph>=260?21:15;
 message.text_align="center";
 const auto fit_action=[](RenderNode& action){
  action.text_wrap="word";action.text_align="center";
  action.font_size=action.bounds.width>=210?18:action.bounds.width>=128?14:12;
  action.a11y.label=*action.text;
 };
 message.text_wrap="word";message.text_overflow="ellipsis";frame.nodes.push_back(std::move(message));
 auto unlock=node(!connected&&local_setup?"~alarm.setup":"~alarm.unlock",PrimitiveKind::button,g.unlock,"#f6df00",!connected&&local_setup?"Device setup":confirming?"Confirm unlock":"Unlock");unlock.style.foreground="#161616";fit_action(unlock);unlock.interaction.enabled=connected?!unlocking:local_setup;unlock.interaction.focused=focus==0&&(connected||local_setup);frame.nodes.push_back(std::move(unlock));
 auto home=node("~alarm.home",PrimitiveKind::button,g.home,"#ffffff",connected?(home_confirming?"Confirm unlock to select axes":"Home"):"Reconnect");home.style.foreground="#161616";fit_action(home);home.interaction.enabled=!connected||!unlocking;home.interaction.focused=focus==1||(!connected&&!local_setup);frame.nodes.push_back(std::move(home));
 frame.dirty_regions.clear();frame.dirty_regions.push_back(viewport);
 return g;
}
}
