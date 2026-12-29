#pragma once
#include <smoothie_control/probe_measurement.hpp>

namespace smoothie_control::probe {
struct Techniques {
 bool double_touch=false,progressive=true,protected_positioning=true;
 bool measure_only=false,tolerance_check=false,history=true,uncertainty=true;
 unsigned readings=1;
 double slow_feed=30,spread=.02,target=0,tolerance=.05;
};
struct TouchSetup {
 Point start{},direction{},minimum{},maximum{};
 Techniques techniques{};
 double travel=0,feed=0,feed_limit=0,retract=0;
 bool qualified_clear=false,allow_clear=false;
};
enum class TouchStage {idle,search,withdraw,accepted,missed,fault};
struct TouchCommand {
 TouchStage stage=TouchStage::idle;
 unsigned sequence=0;
 Point target{};
 double feed=0;
 bool sample=false;
};
enum class Response {hit,clear,arrived,interrupted};
struct Report {
 unsigned sequence=0;
 Response response=Response::interrupted;
 Point position{};
 bool released=false;
};
class Touch {
 public:
 bool begin(const TouchSetup&);
 bool accept(const Report&);
 bool stop();
 TouchCommand next() const{return command_;}
 const std::vector<Point>& retained() const{return retained_;}
 const std::optional<Point>& coarse() const{return coarse_;}
 double spread() const{return spread_;}
 std::optional<Reading> reading() const;
 private:
 bool issue(TouchStage,double distance);
 TouchSetup setup_{};
 TouchCommand command_{};
 std::vector<Point> retained_;
 std::optional<Point> coarse_;
 double progress_=0,target_=0,spread_=0;
};
}
