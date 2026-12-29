#pragma once
#include <smoothie_control/probe_measurement.hpp>

namespace smoothie_control::probe {
// Coordinates refer to the centre of the ball. A caller must qualify the
// complete swept area, including overhang outside the last sample.
struct ScanSetup {
 Routine routine=Routine::box_centre;
 Dimensions dimensions{};
 Point start{}, minimum{}, maximum{};
 double spacing=10, extent=50, top_search=0, wall_search=0;
 double depth=0, clearance=0, shank_radius=0, margin=0;
 bool solid_stock=false, swept_area_clear=false, sample_supported=false;
};
enum class ScanPhase {idle,top,lift,advance,sample,overhang,descend,wall,retract,return_home,complete,failed};
struct ScanLeg {
 ScanPhase phase=ScanPhase::idle;
 Point target{};
 unsigned side=0,interval=0;
};
enum class ScanEvent {arrived,contact,clear,abort};
class Scan {
 public:
 bool start(const ScanSetup&);
 // Consume one correlated report. Transfers and retractions require
 // independently observed arrival with the input released.
 bool observe(ScanEvent,const Point&,bool released);
 ScanLeg leg() const{return leg_;}
 const std::vector<Reading>& contacts() const{return contacts_;}
 struct Sample {Point position; bool hit;};
 const std::vector<Sample>& samples() const{return samples_;}
 std::optional<Measurement> result() const{return result_;}
 private:
 bool fail();
 bool issue(ScanPhase,Point);
 bool next_sample();
 unsigned axis() const{return setup_.routine==Routine::outside_width?setup_.dimensions.across:leg_.side/2;}
 int sign() const{return leg_.side%2?1:-1;}
 ScanSetup setup_{};
 ScanLeg leg_{};
 Point position_{};
 double top_=0,guard_=0;
 ScanPhase lifted_from_=ScanPhase::idle;
 std::vector<Reading> contacts_;
 std::vector<Sample> samples_;
 std::optional<Measurement> result_;
};
}
