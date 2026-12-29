#pragma once
#include <smoothie_control/probe_path.hpp>
#include <smoothie_control/probe_bore.hpp>
#include <smoothie_control/probe_scan.hpp>
#include <smoothie_control/probe_write.hpp>

namespace smoothie_control::probe {
struct Review {
 Routine routine=Routine::count;
 Dimensions dimensions{};
 Layout layout{};
 std::optional<BoreSetup> bore;
 std::optional<ScanSetup> scan;
 TouchSetup contact{};
 WorkObservation before{};
 Point start{};
 double safe_z=0,stand_off=0,maximum_error=0,shaft_radius=0,margin=0;
 std::uint64_t deadline=0;
 unsigned system=0;
 std::optional<double> tool_reference;
};
enum class Stage {draft,review,transfer,descend,search,withdraw,return_anchor,lift,
                  index,exchange,result,absent,stopped,fault};
struct Command {
 Stage stage=Stage::draft;
 unsigned sequence=0;
 Point target{};
 double feed=0;
 bool sample=false;
 unsigned tool=0,index_degrees=0;
};
// Supplied by the qualified controller adapter, never by screen content.
struct Observation {
 WorkObservation work;
 Point position{};
 unsigned sequence=0,index_degrees=0;
 bool input_open=false,homed=false,interlocked=false,spindle_off=false,laser_off=false;
 bool selected_input=false,tool_seated=false;
 Response response=Response::interrupted;
 std::optional<Point> contact;
};
class Clearance {
 public:
 virtual ~Clearance()=default;
 virtual bool approves(const Identity&,Point from,const Command&) const=0;
};
class Run {
 public:
 bool review(const Review&,const Clearance&);
 bool start(const Observation&,const Clearance&);
 bool advance(const Observation&,const Clearance&);
 bool stop();
 // Live coordinates come only from the current status frame supplied by the adapter.
 ProbeProgress progress(const std::optional<Point>& fresh) const;
 const Review& reviewed() const{return setup_;}
 Command command() const{return command_;}
 const std::vector<Reading>& contacts() const{return readings_;}
 const std::vector<Point>& samples() const{return samples_;}
 const std::optional<Measurement>& result() const{return result_;}
 const WorkWrite& proposal() const{return work_;}
 Result<std::string> apply(const WorkObservation&);
 WriteState readback(const WorkObservation&);
 private:
 bool fail();
 bool observe(const Observation&,bool contacting);
 bool schedule(Stage,Point,const Clearance&);
 bool next(const Clearance&);
 bool touch(const Clearance&);
 bool finish();
 bool adaptive_next(const Clearance&);
 bool adaptive_report(ScanEvent,Point,const Clearance&);
 bool prepare_adaptive(const Review&);
 bool complete(Measurement);
 Review setup_{};
 std::vector<Target> plan_;
 std::vector<Reading> readings_;
 std::vector<Point> samples_;
 double max_spread_=0;
 std::optional<Measurement> result_;
 std::optional<Scan> scan_;
 std::optional<Bore> bore_;
 Touch touch_;
 WorkWrite work_;
 Command command_{};
 Point position_{},anchor_{};
 std::uint64_t last_=0;
 unsigned tool_=0,index_=0;
 bool absent_=false;
};
}
