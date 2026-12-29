#pragma once
#include <smoothie_control/probe_measurement.hpp>

namespace smoothie_control::probe {
struct BoreSetup {
 Routine routine=Routine::hole_centre;
 Dimensions dimensions{};
 Point start{}, minimum{}, maximum{};
 double bore_min=0,bore_max=0,centre_error=0,shank_radius=0,runout=0,margin=0;
 double surface_z=0,depth=0,floor_z=0,search=0,feed=0,feed_limit=0;
 double pitch=0,pitch_error=0,angle=0,angle_error=0;
 bool entry_verified=false;
};
enum class BorePhase {idle,transfer,enter,search,return_to_entry,recentre,lift,home,complete,failed};
struct BoreLeg {
 BorePhase phase=BorePhase::idle;
 Point target{};
 unsigned hole=0,pair_index=0;
};
class Bore {
 public:
 bool start(const BoreSetup&);
 bool arrive(const Point& observed,bool released);
 bool hit(const Point& contact);
 bool abort();
 BoreLeg leg() const{return leg_;}
 unsigned hole_count() const{return count_;}
 void review_bounds(Point& low,Point& high) const;
 const std::vector<Reading>& contacts() const{return contacts_;}
 std::optional<Measurement> result() const{return result_;}
 private:
 bool issue(BorePhase,Point);
 bool next_hole();
 bool search();
 bool finish();
 BoreSetup setup_{};
 BoreLeg leg_{};
 Point position_{},entry_{},anchor_{};
 unsigned count_=0;
 double error_=0;
 std::vector<Reading> contacts_;
 std::optional<Measurement> result_;
};
}
