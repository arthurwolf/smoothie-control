#include <smoothie_control/press_recognizer.hpp>
#include <iostream>
#include <fstream>
#include <smoothie_control/core.hpp>
#include "internal.hpp"
#include <stdexcept>
using namespace smoothie_control;
namespace {
void check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
}
int run_gesture_cases(){
 std::size_t passed=0,failed=0;
 auto test=[&](const char* name,const auto& body){try{body();++passed;}catch(const std::exception& error){++failed;std::cerr<<"FAIL native gesture "<<name<<": "<<error.what()<<"\n";}};
 test("gesture descriptors preserve every payload through encoding",[]{
  for(unsigned index=0;index<20;++index){
   GestureAction action;action.kind=static_cast<GestureAction::Kind>(index);action.levels=3;action.path="screens/home.yaml";action.macro_id="resume_job";action.value=2.5;action.values={0,25,100};
   const auto encoded=encode_gesture_action(action);const auto decoded=decode_gesture_action(encoded);
   check(decoded.ok,"Encoded gesture rejected");check(decoded.value.kind==action.kind,"Gesture kind changed");check(encode_gesture_action(decoded.value)==encoded,"Gesture payload lost");
   ScreenDefinition screen;screen.id="gesture_roundtrip";screen.root.id="root";screen.root.kind=PrimitiveKind::container;Action outer;outer.kind=Action::Kind::gesture;outer.gesture=action;screen.on_enter.push_back(outer);
   const auto restored=decode_screen_value(detail::screen_json(screen),Limits{});check(restored.ok,"Encoded gesture screen rejected");check(restored.value.on_enter.size()==1&&restored.value.on_enter[0].kind==Action::Kind::gesture,"Outer gesture kind lost");check(encode_gesture_action(restored.value.on_enter[0].gesture)==encoded,"Nested gesture payload lost");
  }
 });
 test("single waits for the click window",[]{PressRecognizer input;check(input.feed({PressButton::enter,true,0}).empty(),"Early down");check(input.feed({PressButton::enter,false,40}).empty(),"Early up");check(input.tick(339).empty(),"Early single");auto events=input.tick(340);check(events.size()==1&&events[0].gesture==PressGesture::single&&events[0].timestamp==340,"Missing single");check(input.tick(1000).empty(),"Repeated single");});
 test("double and triple suppress earlier clicks",[]{for(int count:{2,3}){PressRecognizer input;std::vector<RecognizedPress> all;for(int i=0;i<count;++i){auto down=input.feed({PressButton::enter,true,double(i*100)});all.insert(all.end(),down.begin(),down.end());auto up=input.feed({PressButton::enter,false,double(i*100+40)});all.insert(all.end(),up.begin(),up.end());}auto tail=input.tick(1000);all.insert(all.end(),tail.begin(),tail.end());check(all.size()==1,"Extra activation");check(all[0].gesture==(count==2?PressGesture::double_click:PressGesture::triple),"Wrong gesture");check(all[0].timestamp==(count==2?440:240),"Wrong deadline");}});
 test("long has no release click",[]{PressRecognizer input;input.feed({PressButton::next,true,0});check(input.tick(649).empty(),"Early long");auto events=input.tick(650);check(events.size()==1&&events[0].gesture==PressGesture::long_press,"Missing long");check(input.tick(2000).empty(),"Repeated long");check(input.feed({PressButton::next,false,2100}).empty(),"Long release click");check(input.tick(3000).empty(),"Delayed release click");});
 test("release can advance a held deadline",[]{PressRecognizer input;input.feed({PressButton::back,true,10});auto events=input.feed({PressButton::back,false,800});check(events.size()==1&&events[0].timestamp==660&&events[0].gesture==PressGesture::long_press,"Lost held deadline");});
 test("cancel prevents stale actions",[]{PressRecognizer input;input.feed({PressButton::enter,true,0});input.feed({PressButton::enter,false,40});input.feed({PressButton::back,true,50});input.cancel();check(input.tick(1000).empty(),"Stale action");check(input.feed({PressButton::back,false,1100}).empty(),"Stale release");});
 test("extra clicks after triple stay silent",[]{PressRecognizer input;std::vector<RecognizedPress> all;for(int i=0;i<4;++i){input.feed({PressButton::enter,true,double(i*100)});auto up=input.feed({PressButton::enter,false,double(i*100+40)});all.insert(all.end(),up.begin(),up.end());}auto tail=input.tick(1000);all.insert(all.end(),tail.begin(),tail.end());check(all.size()==1&&all[0].gesture==PressGesture::triple,"Fourth click escaped");});
 test("custom timing and pending wakeup",[]{PressRecognizer input;check(input.configure({900,400}),"Valid timing refused");input.feed({PressButton::enter,true,0});check(input.deadline()==std::optional<double>(900),"Wrong long deadline");input.feed({PressButton::enter,false,40});check(input.deadline()==std::optional<double>(440),"Wrong click deadline");check(!input.configure({0,0}),"Invalid timing accepted");check(input.tick(440).size()==1,"Configuration failure lost pending state");});
 std::cout<<"Native gesture cases: "<<passed<<" passed, "<<failed<<" failed\n";return int(failed);
}

/** Both engines consume this literal contract corpus and compare every event, including its deadline. */
int run_gesture_corpus(const std::string& root){
 std::ifstream input(root+"/contracts/fixtures/button-gestures-v1.jsonl");
 if(!input){std::cerr<<"Missing shared gesture corpus\n";return 1;}
 const std::array<std::string,8> buttons={"back","down","enter","left","next","previous","right","up"};
 const std::array<std::string,4> gestures={"single","long","double","triple"};
 unsigned passed=0,failed=0;std::string line;
 while(std::getline(input,line)){
  try{
   auto parsed=read_restricted_yaml(Bytes(line.begin(),line.end()),Limits{});
   check(parsed.ok,"Invalid shared gesture fixture");const auto& fixture=std::get<JsonValue::Object>(parsed.value.data);
   PressRecognizer recognizer;JsonValue::Array actual;
   for(const auto& step_value:std::get<JsonValue::Array>(fixture.at("steps").data)){
    const auto& step=std::get<JsonValue::Object>(step_value.data);std::vector<RecognizedPress> events;
    if(step.count("cancel"))recognizer.cancel();
    else if(step.count("tick"))events=recognizer.tick(std::get<double>(step.at("tick").data));
    else {
     const auto& name=std::get<std::string>(step.at("button").data);auto button=std::find(buttons.begin(),buttons.end(),name);
     check(button!=buttons.end(),"Unknown fixture button");
     events=recognizer.feed({static_cast<PressButton>(button-buttons.begin()),std::get<bool>(step.at("pressed").data),std::get<double>(step.at("timestamp").data),step.count("repeat")&&std::get<bool>(step.at("repeat").data)});
    }
    for(const auto& event:events)actual.emplace_back(JsonValue::Object{{"button",buttons[static_cast<std::size_t>(event.button)]},{"gesture",gestures[static_cast<std::size_t>(event.gesture)]},{"timestamp",event.timestamp}});
   }
   check(JsonValue(actual)==fixture.at("expected"),std::get<std::string>(fixture.at("id").data).c_str());++passed;
  }catch(const std::exception& error){++failed;std::cerr<<"FAIL shared gesture fixture: "<<error.what()<<"\n";}
 }
 std::cout<<"Native shared gesture corpus: "<<passed<<" passed, "<<failed<<" failed\n";return int(failed);
}

int run_gesture_settings_corpus(const std::string& root){
 std::ifstream input(root+"/contracts/fixtures/gesture-settings-v1.jsonl");if(!input){std::cerr<<"Missing gesture settings corpus\n";return 1;}
 unsigned passed=0,failed=0;std::string line;
 while(std::getline(input,line)){try{
  const auto parsed=read_restricted_yaml(Bytes(line.begin(),line.end()),Limits{});check(parsed.ok,"Invalid settings fixture");const auto& fixture=std::get<JsonValue::Object>(parsed.value.data);
  const auto decoded=decode_gesture_configuration(fixture.at("value"));check(decoded.ok==std::get<bool>(fixture.at("valid").data),std::get<std::string>(fixture.at("id").data).c_str());++passed;
 }catch(const std::exception& error){++failed;std::cerr<<"FAIL shared gesture settings: "<<error.what()<<"\n";}}
 const auto two=default_gesture_bindings(false),back=default_gesture_bindings(true);
 if(two.at(PressButton::enter).at(PressGesture::double_click).kind!=GestureAction::Kind::history_back||back.at(PressButton::enter).at(PressGesture::double_click).kind!=GestureAction::Kind::previous_screen)++failed;
 std::cout<<"Native shared gesture settings: "<<passed<<" passed, "<<failed<<" failed\n";return int(failed);
}
