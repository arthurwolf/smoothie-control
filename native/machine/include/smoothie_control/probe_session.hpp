#pragma once
#include <smoothie_control/probe_history.hpp>

namespace smoothie_control::probe {
// Host-derived geometry is separate from the operator's editable nominal
// dimensions. All points, references and limits use machine millimetres.
struct FixtureGeometry {
 Point minimum{},maximum{},reference{};
 double feed_limit=0,margin=0,shaft_radius=0,ball=0,vertical_correction=0;
 double surface_z=0,scan_extent=0,floor_z=0,runout=0,bore_tolerance=0;
 double pitch_error=0,angle_error=0,pad_diameter=0;
 bool qualified_clear=false,solid_stock=false,swept_clear=false,entry_verified=false;
 bool setter=false,indexable=false,exchange=false,lateral=false;
 bool matches(const FixtureGeometry&) const;
};
struct Context : FixtureGeometry {
 Observation observed;
 std::optional<double> tool_reference;
 std::uint64_t deadline=0;
 std::optional<std::uint64_t> feedback_at;
};
Result<Review> recipe(const ProbeSelection&,const Context&);
// One retained review per connection. Only the matching activation may start it.
class Session {
 public:
 bool review(const ProbeSelection&,const Context&,const Clearance&);
 bool confirms(ProbeSelection) const;
 bool still_qualified(const Context&) const;
 bool start(const ProbeSelection&,const Observation&,const Clearance&);
 bool advance(const Context&,const Clearance&);
 bool discard(const ProbeSelection&);
 void interrupt();
 Result<std::string> apply(const ProbeSelection&,const WorkObservation&);
 WriteState verify(const WorkObservation&);
 const Run& cycle() const{return cycle_;}
 const History& history() const{return history_;}
 bool active() const;
 bool occupied() const{return selection_.has_value();}
 private:
 bool matches(const ProbeSelection&) const;
 std::optional<ProbeSelection> selection_;
 FixtureGeometry fixture_;
 std::optional<double> fitted_reference_;
 Run cycle_;
 History history_;
};
}
