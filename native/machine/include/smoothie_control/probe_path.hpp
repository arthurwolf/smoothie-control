#pragma once
#include <smoothie_control/probe_measurement.hpp>

namespace smoothie_control::probe {
// Fixed surface targets are expressed in the machine frame. Access and
// withdrawal are separately qualified before any target becomes a wire leg.
struct Layout {
 Point centre{};
 double width=0,height=0,diameter=0,angle=0,included=90,span=0,sweep=0;
 double level=0,step=0,gap=0,step_x=0,step_y=0;
 int x_sign=1,y_sign=1;
};
struct Target {
 Point surface{},direction{};
 unsigned tool=0,index_degrees=0;
};
Result<std::vector<Target>> targets(Routine,const Dimensions&,const Layout&);
}
