#pragma once
#include <smoothie_control/gestures.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <vector>
namespace smoothie_control {
/** Pure bounded state machine, mirrored by packages/core/src/input/press_recognizer.ts. */
class PressRecognizer {
 struct State {std::optional<double> down,released;unsigned clicks=0;bool consumed=false;double quiet_until=0;};
 std::array<State,static_cast<std::size_t>(PressButton::count)> states_{};
 PressTiming timing_{};double now_=0;
public:
 /** Reconfiguration cancels pending gestures; invalid settings leave prior state intact. */
 bool configure(PressTiming timing){
  if(!std::isfinite(timing.long_ms)||!std::isfinite(timing.gap_ms)||std::floor(timing.long_ms)!=timing.long_ms||std::floor(timing.gap_ms)!=timing.gap_ms||timing.long_ms<350||timing.long_ms>3000||timing.gap_ms<150||timing.gap_ms>1000)return false;
  timing_=timing;cancel();return true;
 }
 /** Invoke on context/owner change, disconnect and shutdown. */
 void cancel(){states_={};}
 void cancel(PressButton button){
  const auto index=std::size_t(button);
  if(index<states_.size())states_[index]={};
 }
 /** Advance a monotonic timestamp; stale/invalid times cannot create actions. */
 std::vector<RecognizedPress> tick(double timestamp){
  if(!std::isfinite(timestamp)||timestamp<now_)return {};
  now_=timestamp;std::vector<RecognizedPress> result;
  for(std::size_t index=0;index<states_.size();++index){auto& state=states_[index];
   if(state.down&&!state.consumed&&timestamp>=*state.down+timing_.long_ms){result.push_back({static_cast<PressButton>(index),PressGesture::long_press,*state.down+timing_.long_ms});state.consumed=true;state.clicks=0;state.released.reset();}
   else if(!state.down&&state.clicks>0&&state.released&&timestamp>=*state.released+timing_.gap_ms){result.push_back({static_cast<PressButton>(index),state.clicks==1?PressGesture::single:PressGesture::double_click,*state.released+timing_.gap_ms});state.clicks=0;state.released.reset();}
  }
  std::sort(result.begin(),result.end(),[](const auto& a,const auto& b){return a.timestamp<b.timestamp||(a.timestamp==b.timestamp&&a.button<b.button);});
  return result;
 }
 /** Hosts supply debounced edges; OS repeat and duplicate edges are not clicks. */
 std::vector<RecognizedPress> feed(ButtonTransition edge){
  if(static_cast<std::size_t>(edge.button)>=states_.size()||!std::isfinite(edge.timestamp)||edge.timestamp<now_)return {};
  auto result=tick(edge.timestamp);if(edge.repeat)return result;
  auto& state=states_[static_cast<std::size_t>(edge.button)];
  if(edge.pressed){
   if(state.down)return result;
   state.down=edge.timestamp;state.consumed=edge.timestamp<state.quiet_until;
   if(!state.consumed)state.quiet_until=0;
  }else if(state.down){
   state.down.reset();
   if(state.consumed){state.consumed=false;if(state.quiet_until>0)state.quiet_until=edge.timestamp+timing_.gap_ms;return result;}
   ++state.clicks;state.released=edge.timestamp;
   if(state.clicks==3){result.push_back({edge.button,PressGesture::triple,edge.timestamp});state.clicks=0;state.released.reset();state.quiet_until=edge.timestamp+timing_.gap_ms;}
  }
  return result;
 }
 /** Host wakeup time; no timer or hardware work is owned by the recognizer. */
 std::optional<double> deadline()const{
  std::optional<double> result;
  for(const auto& state:states_){std::optional<double> next;
   if(state.down&&!state.consumed)next=*state.down+timing_.long_ms;
   else if(!state.down&&state.clicks>0&&state.released)next=*state.released+timing_.gap_ms;
   if(next&&(!result||*next<*result))result=next;
  }
  return result;
 }
};
}
