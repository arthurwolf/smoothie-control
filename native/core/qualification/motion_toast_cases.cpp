// Queued-request toast behaviour: accumulation, placement away from the last press, 70 % transparency, click-through, fade-out.
#include "motion_toast.hpp"
#include <cstdio>
using namespace smoothie_control;using namespace smoothie_control::detail;
static int failures=0;
#define CHECK(cond) do{if(!(cond)){std::printf("FAIL %s:%d %s\n",__FILE__,__LINE__,#cond);++failures;}}while(0)
static MachineIntent jog(const char* axis,double delta){MachineIntent i;i.kind=MachineIntent::Kind::jog;i.axis=axis;i.delta=delta;i.feed_rate=300;return i;}
static RenderFrame frame(){RenderFrame f;f.viewport.width=800;f.viewport.height=480;auto theme=std::make_shared<ThemeTokens>();theme->colors={{"surface","#202020"},{"accent","#3399ff"},{"foreground","#ffffff"}};f.theme_tokens=theme;return f;}
int main(){
 {MotionToasts t;CHECK(!t.active());
  CHECK(t.add(jog("x",10),1000));CHECK(t.add(jog("x",10),1100));CHECK(t.add(jog("y",-5),1200));
  RenderFrame f=frame();t.append(f,1300);
  CHECK(f.nodes.size()==4);                                   // two toasts (X accumulated, Y), a pill and a label each
  bool x20=false,y5=false;for(const auto& n:f.nodes){if(n.text&&*n.text=="X +20 mm")x20=true;if(n.text&&*n.text=="Y -5 mm")y5=true;}
  CHECK(x20);CHECK(y5);
  for(const auto& n:f.nodes){CHECK(!n.interaction.enabled);CHECK(n.style.opacity&&std::fabs(*n.style.opacity-(n.kind==PrimitiveKind::container?0.3:0.7))<1e-9);CHECK(n.kind==PrimitiveKind::container||n.kind==PrimitiveKind::text);}}
 {MotionToasts t;t.add(jog("x",10),0);t.pointer(100,100);   // press near top-left: toast goes to the bottom-right
  RenderFrame f=frame();t.append(f,10);CHECK(f.nodes[0].bounds.x>400&&f.nodes[0].bounds.y>240);
  MotionToasts u;u.add(jog("x",10),0);u.pointer(700,420);   // press near bottom-right: toast goes to the top-left
  RenderFrame g=frame();u.append(g,10);CHECK(g.nodes[0].bounds.x<400&&g.nodes[0].bounds.y<240);}
 {MotionToasts t;t.add(jog("x",10),0);t.add(jog("x",10),50);
  t.answered(jog("x",10),true,5,100);t.answered(jog("x",10),true,5,150);
  t.update("Jog",6,200);CHECK(t.active());      // still moving: stays
  t.update("Idle",5,300);RenderFrame same=frame();t.append(same,300);CHECK(same.nodes.size()==2);   // Idle seen before the answer time: stays
  t.update("Idle",9,400);                                                                           // Idle after the answer: fade starts
  RenderFrame fade=frame();t.append(fade,500);CHECK(fade.nodes.size()==2&&*fade.nodes[0].style.opacity<0.3&&*fade.nodes[0].style.opacity>0);
  t.update("Idle",9,700);CHECK(!t.active());}
 {MotionToasts t;t.add(jog("x",10),0);t.answered(jog("x",10),false,0,50);t.update("Idle",1,60);t.update("Idle",1,400);
  RenderFrame f=frame();t.append(f,400);CHECK(!t.active());CHECK(f.nodes.empty());}             // a rejected jog leaves no toast
 {MotionToasts t;MachineIntent o;o.kind=MachineIntent::Kind::set_output;o.output_id="T";o.value=200;o.unit="celsius";CHECK(t.add(o,0));
  t.answered(o,true,0,10);t.update("Idle",1,500);RenderFrame f=frame();t.append(f,500);CHECK(f.nodes.size()==2);CHECK(*f.nodes[1].text=="T 200\xC2\xB0""C");
  t.update("Idle",1,800);t.update("Idle",1,1100);CHECK(!t.active());}                                 // setpoints linger then fade
 MachineIntent none;none.kind=MachineIntent::Kind::stop;MotionToasts t;CHECK(!t.add(none,0));
 if(failures){std::printf("%d motion toast checks failed\n",failures);return 1;}
 std::printf("Motion toast checks passed\n");return 0;}
