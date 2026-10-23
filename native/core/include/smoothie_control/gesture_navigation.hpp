#pragma once
#include <algorithm>
#include <deque>
#include <map>
#include <optional>
#include <set>
#include <string>
namespace smoothie_control {
/** Value-owned transactional ledger, mirrored by runtime/gesture_navigation.ts. */
class GestureNavigation {
 std::string home_;std::size_t capacity_;std::map<std::string,std::string> parents_;
 std::deque<std::string> order_;std::optional<std::string> current_,previous_;
public:
 explicit GestureNavigation(std::string home="",std::size_t capacity=256):home_(std::move(home)),capacity_(capacity){}
 const std::string& home()const{return home_;}
 const std::optional<std::string>& previous()const{return previous_;}
 void commit(const std::string& path,std::optional<std::string> parent={},bool utility=false){
  if(utility)return;
  if(parent&&*parent!=path&&path!=home_){
   if(!parents_.count(path))order_.push_back(path);
   parents_[path]=*parent;
   while(order_.size()>capacity_){parents_.erase(order_.front());order_.pop_front();}
  }
  if(current_==path)return;
  previous_=current_;current_=path;
 }
 std::optional<std::string> parent(const std::string& path,unsigned levels)const{
  if(levels<1||levels>32)return {};
  std::set<std::string> seen{path};std::string target=path;
  for(unsigned depth=0;depth<levels;++depth){auto found=parents_.find(target);if(found==parents_.end())return depth?std::optional<std::string>(target):std::nullopt;if(!seen.insert(found->second).second)return {};target=found->second;}
  return target;
 }
 std::size_t size()const{return parents_.size();}
};
}
