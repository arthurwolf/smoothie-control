#pragma once
#include "protocol.hpp"
#include <array>
namespace smoothie_control::machine_detail::probing {
using Point = std::array<double,3>;
struct Setup {
 // Signed approach along each selected axis. Z is always downward.
 std::array<int,3> direction{};
 Point start{}, minimum{}, maximum{};
 double travel=0, feed=0, feed_limit=0, retract=0;
 double radius=0, plate=0, tip_correction=0;
 // Corner transfer distances measured from the outside start.
 double step_x=0, step_y=0;
 unsigned system=0;
};
enum class Phase { inactive, transfer, search, retract, review, verifying, complete, failed };
struct Leg {
 Phase phase=Phase::inactive;
 unsigned axis=0;
 double delta=0;
};
struct Proposal {
 Point contact{}, origin{};
 std::array<bool,3> measured{};
};
Result<Point> contact_report(std::string_view line);
Result<Point> clear_report(std::string_view line);
// Travel and coordinates are in millimetres. Caller owns command authority,
// frame validation, current electrical observations and independent path review.
class Cycle {
 Setup setup_;
 Point position_{};
 Proposal result_;
 Leg leg_;
 unsigned stage_=0;
 bool corner_=false;
 bool next();
 bool schedule(Phase phase,unsigned axis,double delta);
public:
 bool start(const Setup& setup);
 Leg leg() const {return leg_;}
 bool fail();
 bool hit(const Point& contact);
 bool arrived(const Point& observed,bool released);
 std::optional<Proposal> proposal() const;
 Result<std::string> apply(unsigned system,bool absolute_mm);
 bool verify(unsigned system,const Point& before,const Point& after,double tolerance);
};
}
