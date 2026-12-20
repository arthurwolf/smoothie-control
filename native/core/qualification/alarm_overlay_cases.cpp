#include "../src/alarm_overlay.hpp"
#include <cassert>
#include <cmath>
using namespace smoothie_control;
using namespace smoothie_control::detail;
int main(){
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
 RenderFrame focused;focused.viewport.width=320;focused.viewport.height=170;append_alarm_overlay(focused,"Limit",false,true,1);assert(!focused.nodes[4].interaction.focused&&focused.nodes[5].interaction.focused);
 RenderFrame frame;frame.viewport.width=320;frame.viewport.height=170;
 append_alarm_overlay(frame,"",true);assert(frame.nodes[3].text=="The machine is halted. Check the machine and controller before unlocking.");assert(!frame.nodes[4].interaction.enabled&&frame.nodes[5].interaction.enabled&&frame.nodes[5].text=="Reconnect");assert(frame.nodes[4].text=="Confirm unlock");
}
