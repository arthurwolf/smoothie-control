#include <smoothie_control/probe_session.hpp>
#include "internal/protocol.hpp"
#include <cmath>
#include <tuple>

namespace smoothie_control::probe {
namespace {
using R=Routine;
Result<Review> reject(const char* reason){
 return Result<Review>::failure(machine_detail::error("invalid_probe_setup",reason));
}
bool eligible(const Observation& o){
 return o.homed&&o.input_open&&o.interlocked&&o.selected_input&&o.tool_seated&&
        o.spindle_off&&o.laser_off&&!o.contact&&o.response==Response::arrived;
}
}
bool FixtureGeometry::matches(const FixtureGeometry& other) const{
 // Host qualifications are fixed for the reviewed path. Even a change to a
 // less restrictive limit requires a fresh review with the new fixture.
 auto fields=[](const FixtureGeometry& f){
  return std::tie(f.minimum,f.maximum,f.reference,f.feed_limit,f.margin,f.shaft_radius,f.ball,
   f.vertical_correction,f.surface_z,f.scan_extent,f.floor_z,f.runout,f.bore_tolerance,
   f.pitch_error,f.angle_error,f.pad_diameter,f.qualified_clear,f.solid_stock,f.swept_clear,
   f.entry_verified,f.setter,f.indexable,f.exchange,f.lateral);
 };
 return fields(*this)==fields(other);
}
bool Session::still_qualified(const Context& host) const{
 if(!selection_||!fixture_.matches(host))return false;
 // The rack uses one reviewed search envelope. Accept a different projection
 // only at the exchange barrier and within the original placement allowance.
 const auto& reviewed=cycle_.reviewed();
 if(reviewed.routine!=R::measure_tool_rack||cycle_.command().stage!=Stage::exchange)
  return host.tool_reference==fitted_reference_;
 return host.observed.work.owner.tool==cycle_.command().tool&&host.tool_reference&&
        reviewed.tool_reference&&std::isfinite(*host.tool_reference)&&
        *host.tool_reference>reviewed.maximum_error&&
        std::abs(*host.tool_reference-*reviewed.tool_reference)<=reviewed.maximum_error;
}
Result<Review> recipe(const ProbeSelection& input,const Context& host){
 const auto* spec=find(input.routine);
 if(!spec||!eligible(host.observed)||!input.session||input.session!=host.observed.work.owner.session||
    input.values.size()>40||input.options.size()>12)return reject("Check session, probe input, guards and tool");
 const auto task=spec->routine;
 if((spec->group=="setter")!=host.setter)return reject("Select the correct measuring input");
 if((task==R::tool_diameter&&!host.lateral)||(task==R::eccentricity&&!host.indexable)||
    (task==R::measure_tool_rack&&!host.exchange))return reject("Required tool operation unavailable");
 for(const auto& item:input.values){
  if(!std::isfinite(item.second)||std::abs(item.second)>10000)return reject("Invalid parameter");
 }
 auto n=[&](const char* key,double initial){
  const auto found=input.values.find(key);
  return found==input.values.end()?nominal_value(key,initial):found->second;
 };
 auto integer=[&](const char* key,unsigned initial){
  const auto value=n(key,initial);
  return value>=0&&value<=999&&std::floor(value)==value?unsigned(value):1000u;
 };
 auto flag=[&](const char* key,bool initial=false){
  const auto found=input.options.find(key);
  return found==input.options.end()?initial:found->second;
 };
 Review s;
 s.routine=task;s.before=host.observed.work;s.start=host.observed.position;s.deadline=host.deadline;
 s.margin=host.margin;s.maximum_error=n("error",3);s.shaft_radius=host.shaft_radius;
 s.safe_z=n("safe_z",0);s.stand_off=s.maximum_error+2*s.margin;
 auto& c=s.contact;
 c.minimum=host.minimum;c.maximum=host.maximum;c.feed_limit=host.feed_limit;
 c.travel=n("travel",15);c.feed=n("feed",60);c.retract=n("retract",2);
 c.qualified_clear=host.qualified_clear;
 auto& t=c.techniques;
 t.double_touch=flag("double");t.progressive=flag("progressive",true);
 t.protected_positioning=flag("protected",true);t.measure_only=flag("measure");
 t.tolerance_check=flag("check");t.history=flag("history",true);t.uncertainty=flag("uncertainty",true);
 t.readings=integer("reads",1);t.slow_feed=n("slow",30);t.spread=n("spread",.02);
 t.target=n("target",0);t.tolerance=n("tolerance",.05);
 if(spec->output==Output::measure)t.measure_only=true;
 if(!t.measure_only&&spec->output!=Output::tool&&spec->output!=Output::calibration){
  const unsigned work=integer("system",54);
  if(work<54||work>59)return reject("Choose G54 to G59");
  s.system=work-53;
 }
 auto& d=s.dimensions;
 d.ball=host.ball;d.plate=n("plate",3);d.vertical_correction=host.vertical_correction;
 if(!host.setter&&task!=R::z_plate&&(!(d.ball>0)||n("ball",1)!=d.ball))return reject("Check calibrated ball radius");
 d.across=integer("across",0);d.grid=integer("grid",5);d.samples=integer("samples",8);
 d.clockwise=flag("clockwise");d.holes=integer("bolts",6);
 d.first_tool=task==R::measure_tool_rack?integer("rack_start",1):integer("tool",1);
 d.last_tool=integer("rack_end",6);d.datum=host.reference;
 d.reference_diameter=host.setter?host.pad_diameter:task==R::reference_sphere?n("sphere",18):n("ring_size",20);
 d.loss_limit=n("loss_limit",task==R::breakage_check?1:.05);
 s.tool_reference=host.tool_reference;
 if((task==R::length_compensation||task==R::breakage_check||task==R::tool_wear)&&
    (!s.tool_reference||!std::isfinite(*s.tool_reference)||*s.tool_reference<=0))
  return reject("Missing stored tool length");
 if(host.setter&&task!=R::measure_tool_rack&&d.first_tool!=s.before.owner.tool)return reject("Different tool fitted");
 if(task==R::probe_length||task==R::part_presence)d.datum[2]=n("datum",0);
 if(task==R::displacement){d.datum[0]=n("datum_x",0);d.datum[1]=n("datum_y",0);}
 d.window=n("window",10);
 auto& l=s.layout;
 const auto side=integer("side",0);
 if(side>3||d.across>1||!expected_contacts(task,d))return reject("Invalid approach or contact count");
 l.x_sign=(side&1)?-1:1;l.y_sign=(side&(task==R::y_edge?1:2))?-1:1;
 const bool grid=task==R::surface_map||task==R::surface_inclination;
 l.width=grid?n("grid_x",32):task==R::slot_centre?n("slot",16):n("width",28);
 l.height=grid?n("grid_y",24):task==R::angled_slot?n("slot_size",12):n("height",20);
 l.diameter=host.setter?n("tool_size",6):n("outer",22);
 l.angle=n("angle",0);l.included=n("corner_angle",75);
 l.span=task==R::rotated_rectangle?l.width/2:
        task==R::edge_angle||task==R::angled_slot?n("line_span",20):n("spacing",10);
 l.sweep=n("sweep",130);l.level=task==R::taper?n("level",4):n("depth",4);l.step=n("step_z",3);
 l.gap=n("gap",4);l.step_x=n("step_x",10);l.step_y=n("step_y",10);
 const double depth=n("depth",4);
 l.centre=s.start;l.centre[2]=host.surface_z-depth;
 if(host.setter){
  // The calibrated pad datum is for a zero-length gauge. The spindle
  // reaches the pad earlier by the fitted tool's projection.
  const bool entered=task==R::tool_length||task==R::length_compensation;
  const double projection=entered?n("tool_length",10):host.tool_reference.value_or(0);
  if(!std::isfinite(projection)||projection<=s.maximum_error)
   return reject("Missing or uncertain tool projection");
  l.centre=host.reference;
  l.centre[2]+=projection;
  if(task==R::tool_diameter){
   if(depth<=s.maximum_error||depth+s.maximum_error>=projection)
    return reject("Check cutter contact depth");
   l.centre[2]-=depth;
  }
 }
 else if(task==R::directional_calibration){
  if(!std::isfinite(host.reference[0])||!std::isfinite(host.reference[1])||
     std::hypot(s.start[0]-host.reference[0],s.start[1]-host.reference[1])>s.maximum_error)
   return reject("Position over the calibrated ring centre");
  l.centre[0]=host.reference[0];l.centre[1]=host.reference[1];
 }
 else if(task==R::reference_sphere)l.centre[2]=host.surface_z-d.reference_diameter/2;
 else if(spec->preview=="surface"||spec->preview=="plate"||spec->preview=="step"||
         spec->preview=="grid"||spec->preview=="plane"||task==R::displacement){
  l.centre[2]=host.surface_z;
  if(task==R::z_surface||task==R::repeatability||task==R::part_presence){
   l.centre[0]=n("x_spot",0);l.centre[1]=n("y_spot",0);
  }
 }
 if(task==R::z_plate){
  if(d.plate<=0||n("lift",10)<=0)return reject("Check plate thickness and lift");
  if(!(d.vertical_correction>=0&&d.vertical_correction<=50)||
     std::abs(n("tip_correction",0)-d.vertical_correction)>1e-6)return reject("Check calibrated tip correction");
  s.safe_z=std::max(s.safe_z,host.surface_z+d.vertical_correction+n("lift",10));
 }
 if(task==R::box_centre||task==R::stock_envelope||task==R::outside_width){
  auto& g=s.scan.emplace();
  g.extent=host.scan_extent;g.spacing=n("spacing",10);g.top_search=c.travel;g.wall_search=c.travel;
  g.depth=depth;g.clearance=s.stand_off;g.solid_stock=host.solid_stock;g.swept_area_clear=host.swept_clear;
 }else if(task==R::hole_centre||spec->preview=="pattern"){
  auto& g=s.bore.emplace();
  const double diameter=task==R::hole_centre?n("bore_size",20):n("hole",9);
  if(host.bore_tolerance<0)return reject("Invalid bore tolerance");
  g.bore_min=diameter-host.bore_tolerance;g.bore_max=diameter+host.bore_tolerance;
  g.centre_error=s.maximum_error;g.runout=host.runout;g.surface_z=host.surface_z;
  g.depth=depth;g.floor_z=host.floor_z;g.search=c.travel;g.entry_verified=host.entry_verified;
  if(task!=R::hole_centre){
   g.pitch=n("pitch",24);g.angle=n("first_angle",8);g.pitch_error=host.pitch_error;g.angle_error=host.angle_error;
  }
 }
 return Result<Review>::success(std::move(s));
}
bool Session::matches(const ProbeSelection& s) const{
 return selection_&&s.routine==selection_->routine&&s.session==selection_->session&&s.run==selection_->run&&
        s.values==selection_->values&&s.options==selection_->options;
}
bool Session::active() const{
 const auto stage=cycle_.command().stage;
 return (stage>=Stage::transfer&&stage<=Stage::exchange)||cycle_.proposal().state()==WriteState::awaiting_readback;
}
bool Session::review(const ProbeSelection& input,const Context& host,const Clearance& clearance){
 if(occupied()||input.run||input.values.count("checkpoint"))return false;
 auto setting=recipe(input,host);
 if(!setting.ok)return false;
 Run candidate;
 if(!candidate.review(setting.value,clearance))return false;
 fixture_=host;
 fitted_reference_=host.tool_reference;
 selection_=input;
 selection_->run=setting.value.before.owner.run;
 cycle_=std::move(candidate);
 return true;
}
bool Session::confirms(ProbeSelection input) const{
 const auto stage=cycle_.command().stage;
 if(stage!=Stage::exchange&&stage!=Stage::index)return false;
 const auto token=input.values.find("checkpoint");
 if(token==input.values.end()||token->second!=cycle_.contacts().size())return false;
 input.values.erase(token);
 return matches(input);
}
bool Session::start(const ProbeSelection& s,const Observation& o,const Clearance& clearance){
 return matches(s)&&cycle_.command().stage==Stage::review&&cycle_.start(o,clearance);
}
bool Session::advance(const Context& host,const Clearance& clearance){
 if(!active()||cycle_.proposal().state()==WriteState::awaiting_readback)return false;
 if(!still_qualified(host)){interrupt();return false;}
 const auto& o=host.observed;
 if(!cycle_.advance(o,clearance))return false;
 fitted_reference_=host.tool_reference;
 if(cycle_.result())history_.save(cycle_,o.work.observed_at);
 return true;
}
bool Session::discard(const ProbeSelection& s){
 // A preference reload may change the draft after review. Cancelling
 // needs the original run identity, but never consumes draft geometry.
 if(active()||!selection_||s.routine!=selection_->routine||
    s.session!=selection_->session||s.run!=selection_->run)return false;
 interrupt();selection_.reset();cycle_=Run{};return true;
}
void Session::interrupt(){
 cycle_.stop();
 history_.reconcile(cycle_);
}
Result<std::string> Session::apply(const ProbeSelection& s,const WorkObservation& w){
 if(!matches(s))return Result<std::string>::failure(machine_detail::error("stale_probe","Selection changed"));
 auto result=cycle_.apply(w);
 history_.reconcile(cycle_);
 return result;
}
WriteState Session::verify(const WorkObservation& w){
 const auto outcome=cycle_.readback(w);
 history_.reconcile(cycle_);
 return outcome;
}
}
