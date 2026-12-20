#pragma once
#include <smoothie_control/contracts.hpp>
#include <algorithm>
#include <cmath>
#include <utility>

namespace smoothie_control::detail {
// Visual layer only. The caller owns alarm lifetime, input routing and commands.
struct AlarmOverlayGeometry { Rect panel, unlock, home; };
inline AlarmOverlayGeometry append_alarm_overlay(RenderFrame& frame, const std::string& reason, bool confirming = false, bool connected = false, int focus = 0, bool home_confirming = false) {
 const double w=std::max(0.0,frame.viewport.width), h=std::max(0.0,frame.viewport.height);
 const double safe=frame.viewport.shape==Viewport::Shape::round ? 0.7071067811865476 : 1.0;
 const double round_side=std::min(w,h)*safe;
 const double pw=(safe<1.0?round_side:w)*0.9, ph=(safe<1.0?round_side:h)*0.9;
 AlarmOverlayGeometry g;g.panel={(w-pw)/2,(h-ph)/2,pw,ph};
 const double pad=std::min({12.0,pw/12,ph/12}), bh=std::min(44.0,ph*0.24), gap=pad;
 g.unlock={g.panel.x+pad,g.panel.y+ph-pad-bh,std::max(0.0,(pw-2*pad-gap)/2),bh};
 g.home={g.unlock.x+g.unlock.width+gap,g.unlock.y,g.unlock.width,bh};
 const Rect viewport{0,0,w,h};
 for(auto& existing:frame.nodes){existing.interaction.enabled=false;existing.interaction.focused=false;existing.decoration=true;}
 frame.focus_id=std::optional<std::string>(connected&&focus==0?"~alarm.unlock":"~alarm.home");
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
 const double title_h=std::min(36.0,ph*0.22);
 auto title=node("~alarm.title",PrimitiveKind::text,{g.panel.x+pad,g.panel.y+pad,std::max(0.0,pw-2*pad),title_h},"#a90013","ALARM");title.style.text_role="title";title.font_size=std::min({28.0,title_h*0.75,title.bounds.width/4});frame.nodes.push_back(std::move(title));
 auto message=node("~alarm.reason",PrimitiveKind::text,{g.panel.x+pad,g.panel.y+pad+title_h,std::max(0.0,pw-2*pad),std::max(0.0,ph-3*pad-title_h-bh)},"#00000000",reason.empty()?"The machine is halted. Check the machine and controller before unlocking.":"The machine is halted. Check the cause before unlocking.\n"+reason);message.text_wrap="word";message.text_overflow="ellipsis";frame.nodes.push_back(std::move(message));
 auto unlock=node("~alarm.unlock",PrimitiveKind::button,g.unlock,"#f6df00",confirming?"Confirm unlock":"Unlock");unlock.style.foreground="#161616";unlock.interaction.enabled=connected;unlock.interaction.focused=connected&&focus==0;frame.nodes.push_back(std::move(unlock));
 auto home=node("~alarm.home",PrimitiveKind::button,g.home,"#ffffff",connected?(home_confirming?"Confirm unlock to select axes":"Home"):"Reconnect");home.style.foreground="#161616";home.interaction.enabled=true;home.interaction.focused=!connected||focus==1;frame.nodes.push_back(std::move(home));
 frame.dirty_regions.clear();frame.dirty_regions.push_back(viewport);
 return g;
}
}
