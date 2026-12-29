#include "../src/alarm_overlay.hpp"
#include "../src/overlay_interaction.hpp"
#include "../src/utility_routes.hpp"
#include <cassert>
#include <cmath>
using namespace smoothie_control;
using namespace smoothie_control::detail;
int main(){
 OverlayInput input;
 InputEvent e{};
 e.kind=InputEvent::Kind::pointer_down;e.id=7;
 input.handle(e,1,2);
 e.kind=InputEvent::Kind::pointer_up;e.id=8;
 assert(input.handle(e,1,2).action==-1);
 e.id=7;
 assert(input.handle(e,0,2).action==-1);
 e.kind=InputEvent::Kind::pointer_down;input.handle(e,1,2);
 e.kind=InputEvent::Kind::back;assert(input.handle(e,-1,2).back);
 e.kind=InputEvent::Kind::pointer_up;assert(input.handle(e,1,2).action==-1);
 e.kind=InputEvent::Kind::focus_previous;assert(input.handle(e,-1,3).moved&&input.focus==2);
 e.kind=InputEvent::Kind::activate;e.repeat=true;assert(input.handle(e,-1,3).action==-1);
 e.repeat=false;assert(input.handle(e,-1,3).action==2);
 std::set<std::string> paths;
 for(const auto* route:utilities::routes)assert(paths.insert(route->path).second);
 assert(utilities::reorder.owns(utilities::reorder.path,utilities::reorder.list));
 assert(!utilities::reorder.owns(utilities::help.path,utilities::reorder.list));
 for(auto shape:{Viewport::Shape::rect,Viewport::Shape::round}){
  RenderFrame frame;frame.viewport.width=390;frame.viewport.height=390;frame.viewport.shape=shape;
  const auto geometry=append_alarm_overlay(frame,"Limit switch",false,true);
  assert(frame.nodes.size()==6);assert(frame.nodes[0].style.background=="#e51b23");assert(!frame.nodes[0].draw.empty()&&frame.nodes[0].draw[0].color=="#e83620");assert(frame.nodes[2].style.background=="#a90013");assert(frame.nodes[2].text=="ALARM"&&frame.nodes[2].font_size>0&&frame.nodes[2].font_size<=frame.nodes[2].bounds.height*0.75);assert(frame.nodes[4].interaction.enabled&&frame.nodes[5].interaction.enabled);assert(frame.nodes[4].interaction.focused&&!frame.nodes[5].interaction.focused);assert(frame.nodes[0].draw.size()<=112);assert(frame.nodes[0].draw.size()>=7&&frame.nodes[0].draw[6].color=="#ffe600"&&frame.nodes[0].draw[0].width>4*frame.nodes[0].draw[6].width);assert(frame.nodes[3].text->find("Limit switch")!=std::string::npos);
  assert(frame.nodes[4].text=="Unlock");assert(frame.nodes[5].text=="Home");
  assert(std::abs(geometry.panel.x+geometry.panel.width/2-195)<0.001);
  assert(std::abs(geometry.panel.y+geometry.panel.height/2-195)<0.001);
  assert(geometry.unlock.x>=geometry.panel.x&&geometry.home.x+geometry.home.width<=geometry.panel.x+geometry.panel.width);
  assert(frame.dirty_regions.size()==1&&frame.dirty_regions[0].width==390);
  if(shape==Viewport::Shape::round)assert(geometry.panel.width<=390/std::sqrt(2.0));
 }
 for(auto size:{std::pair<int,int>{256,144},{172,640},{640,172},{1280,720},{3840,2160}}){
  RenderFrame sample;sample.viewport.width=size.first;sample.viewport.height=size.second;
  const auto g=append_alarm_overlay(sample,"Limit",false,true,1,true);
  assert(g.panel.width<=640&&g.panel.height<=400);
  assert(g.unlock.height>=40&&g.unlock.width>=44);
  assert(g.unlock.x+g.unlock.width<g.home.x||g.unlock.y+g.unlock.height<g.home.y);
  const auto& cause=sample.nodes[3].bounds;
  assert(cause.height>=40&&cause.y+cause.height<g.unlock.y);
  assert(g.home.y+g.home.height<g.panel.y+g.panel.height);
 }
 RenderFrame focused;focused.viewport.width=320;focused.viewport.height=170;append_alarm_overlay(focused,"Limit",false,true,1);assert(!focused.nodes[4].interaction.focused&&focused.nodes[5].interaction.focused);
 RenderFrame frame;frame.viewport.width=320;frame.viewport.height=170;
 append_alarm_overlay(frame,"",true);assert(frame.nodes[3].text=="Connection lost · motion unknown\nLast report: Alarm · cause unknown");assert(!frame.nodes[4].interaction.enabled&&frame.nodes[5].interaction.enabled&&frame.nodes[5].text=="Reconnect");assert(frame.nodes[4].text=="Confirm unlock");
 RenderFrame pi;pi.viewport.width=320;pi.viewport.height=170;
 append_alarm_overlay(pi,"Limit",false,false,0,false,false,true);
 assert(pi.nodes[4].id=="~alarm.setup"&&pi.nodes[4].text=="Device setup"&&pi.nodes[4].interaction.enabled&&pi.nodes[4].interaction.focused);
 assert(pi.nodes[5].text=="Reconnect"&&!pi.nodes[5].interaction.focused);
}
