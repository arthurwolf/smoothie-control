#include "internal.hpp"
#include "probe_preview.hpp"
#include <iostream>
#include <stdexcept>
using namespace smoothie_control;
using namespace smoothie_control::detail;
namespace {
void check(bool condition,const char* message){if(!condition)throw std::runtime_error(message);}
Bytes encode(const std::string& text){return {text.begin(),text.end()};}
}
int run_limits_cases(){std::size_t passed=0,failed=0;auto test=[&](const char* name,const std::function<void()>& body){try{body();++passed;}catch(const std::exception& error){++failed;std::cerr<<"FAIL native limits "<<name<<": "<<error.what()<<"\n";}};
 test("raw byte admission",[]{Limits limits;limits.max_document_bytes=3;auto result=read_restricted_yaml(encode("a: 123"),limits);check(!result.ok&&result.error.code=="limit_exceeded","Document exceeded byte ceiling");});
 test("nested collection admission",[]{Limits limits;limits.max_depth=2;auto result=read_restricted_yaml(encode("[[[[1]]]]"),limits);check(!result.ok&&result.error.code=="limit_exceeded","Collection exceeded depth ceiling");});
 test("node total includes variants",[]{Limits limits;limits.max_nodes=3;auto result=decode_screen(encode(R"({"schema_version":"0.1","id":"budget","root":{"id":"root","kind":"container","children":[{"id":"one","kind":"text"}]},"variants":[{"root":{"id":"other","kind":"container","children":[{"id":"two","kind":"text"}]}}]})"),limits);check(!result.ok&&result.error.code=="limit_exceeded","Variants bypassed node ceiling");});
 test("state write increments only for change",[]{Object state{{"count",1}};std::uint64_t revision=0;auto before=state;check(set_state(state,revision,"count",2,Limits{}).ok&&revision==1,"State write failed");check(before.at("count")==JsonValue(1)&&state.at("count")==JsonValue(2),"State snapshot lost independence");check(set_state(state,revision,"count",2,Limits{}).ok&&revision==1,"Equal write consumed revision");});
 test("merged state admission is atomic",[]{Object state{{"first","123456"}};auto before=state;std::uint64_t revision=0;Limits limits;limits.max_document_bytes=20;auto result=set_state(state,revision,"second","123456",limits);check(!result.ok&&state==before&&revision==0,"Failed merged write changed state");});
 test("rejected bores retain observations without drawing a valid opening",[]{
  ProbeProgress state;
  state.routine="hole_centre";state.stage="Withdraw";
  state.contacts={6,0,-4,1,0,0,-6,0,-4,-1,0,0,0,6,-4,0,1,0,0,-6,-4,0,-1,0};
  const auto& spec=*probe::find(state.routine);
  auto draw=[&](){return std::get<Object>(probe_preview::observed(spec,Object{},state).data);};
  check(draw().count("holes"),"No candidate opening");
  const auto before=state;
  for(auto stage:{"Fault","Stopped"}){
   state.stage=stage;
   const auto picture=draw();
   check(!probe_preview::same_geometry(before,state)&&picture.count("rejected")&&!picture.count("holes")&&
         !picture.count("path")&&std::get<Array>(picture.at("contacts").data).size()==8,
         "Rejected hole still appeared measured");
  }
 });
 test("travel overlay matches complete projection across the catalogue",[]{
  for(const auto& spec:probe::catalogue)for(auto stage:{"Transfer","Search"}){
   ProbeProgress state;
   state.routine=spec.key;state.stage=stage;
   state.leg_start={1,2,10};state.position=state.leg_start;state.destination={1,2,-5};
   if(spec.preview=="grid"){
    for(unsigned i=0;i<48;i++)
     state.contacts.insert(state.contacts.end(),{double(i%7),double(i/7),.01*i,0,0,-1});
   }else if(spec.preview=="bore"||spec.preview=="pattern"){
    state.contacts={9,0,-3,1,0,0,-9,0,-3,-1,0,0};
   }
   probe_preview::View view;
   Object screen{{"preview",probe_preview::observed(spec,Object{},state,&view)}};
   const bool dynamic=spec.group=="setter"||
    (state.stage=="Search"&&probe_preview::changing_band(spec.preview));
   check((view.scale==0)==dynamic,"Ineligible cache or missed travel reuse");
   if(dynamic)continue;
   const auto before=state;
   for(double z:{9.25,4.,0.,-5.}){
    state.position[2]=z;
    check(probe_preview::moving_within_leg(before,state)&&probe_preview::update_travel(screen,view,state),
          "Travel failed to update overlay");
    check(screen.at("preview")==probe_preview::observed(spec,Object{},state),"Cache changed a drawing primitive");
   }
   state.position[2]=-5.01;
   check(!probe_preview::update_travel(screen,view,state),"Kept old bounds after overshoot");
   state.position.clear();
   check(!probe_preview::update_travel(screen,view,state),"Cache accepted stale observation");
  }
 });
 test("stock preview distinguishes a top hit from a clear endpoint",[]{
  ProbeProgress state;
  state.routine="box_centre";state.stage="Lift";state.contacts={100,100,1,0,0,-1};
  state.destination={80,100,10};state.position={80,100,0};
  state.scan_samples={90,100,1,1};
  const auto top=state;
  state.scan_samples.insert(state.scan_samples.end(),{80,100,-.25,0});
  check(!probe_preview::same_geometry(top,state)&&!probe_preview::moving_within_leg(top,state),
        "Clear endpoint coalesced with previous sample");
  const auto& spec=*probe::find(state.routine);
  auto picture=std::get<Object>(probe_preview::observed(spec,Object{},state).data);
  check(std::get<Array>(picture.at("contacts").data).size()==4&&
        std::get<Array>(picture.at("misses").data).size()==2,"Clear endpoint counted as a hit");
 });
 test("live search interval is bounded by the last controller report",[]{
  ProbeProgress state;
  state.routine="z_plate";state.stage="Search";state.leg_start={0,0,10};state.destination={0,0,-5};
  const auto& spec=*probe::find(state.routine);
  auto draw=[&](){return std::get<Object>(probe_preview::observed(spec,Object{},state).data);};
  const auto pending=draw();
  state.position=state.leg_start;
  const auto start=draw();
  state.position={0,0,0};
  const auto next=draw();
  check(!pending.count("tip")&&pending.at("hatch")==start.at("hatch"),"Stale pose extrapolated");
  check(std::get<Array>(next.at("hatch").data).size()<std::get<Array>(start.at("hatch").data).size(),
        "Search band did not narrow");
  check(!next.count("contacts")&&start.at("tip")!=next.at("tip"),"A position report created a contact");
 });
 test("bore clearance stays inside confirmed search chords",[]{
  ProbeProgress state;
  state.routine="hole_centre";
  auto draw=[&](bool hatch){
   const auto& spec=*probe::find(state.routine);
   return std::get<Object>(probe_preview::observed(spec,{{"p_hole_centre_uncertainty",hatch}},state).data);
  };
  state.contacts={9,0,-4,1,0,0};
  const auto initial=draw(true);
  const auto& spot=std::get<Array>(initial.at("cleared").data);
  check(spot.size()==5&&spot[0]==spot[2]&&spot[1]==spot[3],"One contact inferred an unmeasured chord");
  state.contacts.insert(state.contacts.end(),{-9,0,-4,-1,0,0});
  const auto pair=draw(true);
  const auto& chord=std::get<Array>(pair.at("cleared").data);
  check(chord.size()==5&&chord[0]!=chord[2]&&!pair.count("holes"),"Premature finished bore");
  state.contacts.insert(state.contacts.end(),{0,9,-4,0,1,0});
  const auto partial=draw(true),hidden=draw(false);
  check(std::get<Array>(partial.at("cleared").data).size()==10&&partial.count("hatch")&&
        !hidden.count("cleared")&&!hidden.count("hatch")&&partial.at("contacts")==hidden.at("contacts"),
        "Uncertainty switch changed measured contacts");
  state.contacts.insert(state.contacts.end(),{0,-9,-4,0,-1,0});
  const auto fitted=draw(true);
  check(!fitted.count("cleared")&&fitted.count("holes")&&fitted.count("hatch"),"Fitted bore lost surrounding hatch");
 });
 test("measured bolt circle fits only complete bores",[]{
  ProbeProgress state;
  state.routine="bolt_circle";
  const auto& spec=*probe::find(state.routine);
  const auto normal=probe_preview::nominal(spec,Object{});
  const auto reverse=probe_preview::nominal(spec,{{"p_bolt_circle_clockwise",true}});
  check(std::get<Object>(normal.data).at("edges")!=std::get<Object>(reverse.data).at("edges"),
        "Missing bolt circle order marker");
  auto draw=[&](){return std::get<Object>(probe_preview::observed(spec,Object{},state).data);};
  auto bore=[&](double x,double y){
   state.contacts.insert(state.contacts.end(),{x+2,y,0,1,0,0,x-2,y,0,-1,0,0,
                                               x,y+2,0,0,1,0,x,y-2,0,0,-1,0});
  };
  bore(12,0);bore(0,12);
  check(!draw().count("path"),"Underdetermined pitch circle");
  bore(-12,0);
  const auto partial=draw();
  check(std::get<Array>(partial.at("path").data).size()==48&&
        std::get<Array>(partial.at("holes").data).size()==12,"Missing three-hole estimate");
  bore(0,-12);
  state.verified=true;
  const auto final=draw();
  check(std::get<Array>(final.at("edges").data).size()==80&&
        std::get<Array>(final.at("holes").data).size()==16,"Missing verified pitch ring");
 });
 test("nominal openings and measured step",[]{
  auto sketch=[](const char* routine,const Object& draft){
   return std::get<Object>(probe_preview::nominal(*probe::find(routine),draft).data);
  };
  const auto slot=sketch("slot_centre",{}),pocket=sketch("pocket_centre",{});
  const auto wedge=sketch("angled_corner",{});
  check(std::get<Array>(wedge.at("contacts").data).size()==8&&
        wedge.at("contacts")!=sketch("angled_corner",{{"p_angled_corner_corner_angle",110}}).at("contacts"),
        "Included angle must reposition the second pair of contacts");
  for(int side=0;side<4;side++){
   const auto corner=sketch("outside_corner",{{"p_outside_corner_side",side}});
   const auto& path=std::get<Array>(corner.at("path").data);
   check(path.size()==40,"Expected two outside approaches");
   // Screen X grows along machine X and decreases along machine Y.
   const auto x=[&](unsigned i){return std::get<double>(path.at(i).data);};
   check((x(2)>x(0))==!(side&1)&&(x(22)<x(20))==!(side&2),"Reversed corner approach");
  }
  for(const auto axis:{"x_edge","y_edge"}){
   const auto plus=sketch(axis,{});
   const auto minus=sketch(axis,{{std::string("p_")+axis+"_side",1}});
   const auto tip=[](const Object& o){return std::get<double>(std::get<Array>(o.at("tip").data).at(0).data);};
   check((tip(plus)<60)==(std::string_view(axis)=="x_edge")&&
         std::abs(tip(plus)+tip(minus)-120)<1e-6,"Edge sign or mirror incorrect");
  }
  check(!slot.count("holes")&&!pocket.count("holes"),"Rectangular feature rendered as a bore");
  check(std::get<Array>(slot.at("faces").data).size()==24&&
        std::get<Array>(pocket.at("faces").data).size()==48,"Missing pocket or slot wall");
  check(slot.at("path")!=sketch("slot_centre",{{"p_slot_centre_across",1}}).at("path"),"Slot axis ignored");
  check(sketch("step_height",{}).at("contacts")!=sketch("step_height",{{"p_step_height_step_z",6}}).at("contacts"),
        "Nominal step height ignored");
  ProbeProgress state;
  state.routine="step_height";
  state.contacts={0,0,1,0,0,-1};
  const auto& spec=*probe::find(state.routine);
  const auto first=probe_preview::observed(spec,Object{},state);
  check(!std::get<Object>(first.data).count("path"),"Step drawn before second contact");
  state.contacts.insert(state.contacts.end(),{10,0,4,0,0,-1});
  const auto next=probe_preview::observed(spec,Object{},state);
  const auto& layers=std::get<Object>(next.data);
  const auto& edges=std::get<Array>(layers.at("edges").data);
  check(layers.count("path")&&std::abs(std::get<double>(edges.at(1).data)-
        std::get<double>(edges.at(3).data)-15)<1e-6,"Incorrect signed step height");
 });
 test("short arcs keep their measured span even when the centre is off screen",[]{
  for(double sweep:{10.,-10.,280.}){
   ProbeProgress state;
   state.routine="partial_arc";state.verified=true;
   for(double degrees:{0.,sweep/2,sweep}){
    const auto angle=degrees*probe_preview::radians;
    const auto x=std::cos(angle),y=std::sin(angle);
    state.contacts.insert(state.contacts.end(),{500+51*x,200+51*y,-4.,-x,-y,0.});
   }
   const auto value=probe_preview::observed(*probe::find(state.routine),Object{},state);
   const auto& edges=std::get<Array>(std::get<Object>(value.data).at("edges").data);
   check(edges.size()==80,"Missing partial arc");
   for(const auto& item:edges){
    const auto v=std::get<double>(item.data);
    check(v>=0&&v<=120,"Screen bounds");
   }
   const auto dx=std::get<double>(edges[2].data)-std::get<double>(edges[0].data);
   check((dx<0)==(sweep>0),"Wrong side of measured arc");
  }
 });
 test("reference sphere resolves only after the cap is verified",[]{
  ProbeProgress state;
  state.routine="reference_sphere";
  const auto& spec=*probe::find(state.routine);
  const double r=std::sqrt(96.),h=2+std::sqrt(100.-.015*.015);
  state.contacts={r,0,0,-1,0,0, 0,r,0,0,-1,0, -r,0,0,1,0,0, 0,-r,0,0,1,0};
  const auto section=probe_preview::observed(spec,Object{},state);
  check(!std::get<Object>(section.data).count("sphere"),"Section was shown as a complete sphere");
  state.contacts.insert(state.contacts.end(),{.015,0, h,0,0,-1});
  const auto pending=probe_preview::observed(spec,Object{},state);
  check(!std::get<Object>(pending.data).count("sphere"),"Unverified sphere was shown as final");
  state.verified=true;
  const auto result=probe_preview::observed(spec,Object{},state);
  const auto& sphere=std::get<Array>(std::get<Object>(result.data).at("sphere").data);
  const double scale=56/(.46*4*r+h);
  check(std::abs(std::get<double>(sphere.at(1).data)-(61+scale*(h/2-2)))<1e-8,
        "Sphere centre drifted with lateral cap offset");
 });
 test("circularity preview uses measured centre with unequal angular spacing",[]{
  ProbeProgress state;
  state.routine="circularity";
  state.verified=true;
  for(const probe::Point& v:std::array<probe::Point,8>{{{5,0,0},{4,3,0},{3,4,0},{0,5,0},
                                                        {-4,3,0},{-5,0,0},{-3,-4,0},{0,-5,0}}}){
   state.contacts.insert(state.contacts.end(),{v[0]+1000,v[1]+500,-3.,-v[0]/5,-v[1]/5,0.});
  }
  const auto picture=probe_preview::observed(*probe::find(state.routine),Object{},state);
  const auto& lines=std::get<Array>(std::get<Object>(picture.data).at("edges").data);
  // The arithmetic mean is 0.75 mm high. The fitted centre projects to
  // (60,61), and the material radius is 5 mm minus a 1 mm ball.
  check(std::abs(std::get<double>(lines.at(0).data)-(60+20*std::sqrt(2.)))<1e-6&&
        std::abs(std::get<double>(lines.at(1).data)-61)<1e-6,"Biased circularity preview");
 });
 test("measured rectangle walls follow oblique ball centres",[]{
  ProbeProgress state;
  state.routine="rotated_rectangle";
  state.contacts={0,0,0,0,1,0, 4,3,0,0,1,0};
  const auto& spec=*probe::find(state.routine);
  const auto first=probe_preview::observed(spec,Object{},state);
  const auto& initial=std::get<Object>(first.data);
  check(initial.count("hatch")&&std::get<Array>(initial.at("contacts").data).size()==4,
        "Two contacts must leave the opposite face unresolved");
  state.contacts.insert(state.contacts.end(),{-3,4,0,0,-1,0});
  const auto next=probe_preview::observed(spec,Object{},state);
  const auto& picture=std::get<Object>(next.data);
  const auto& lines=std::get<Array>(picture.at("edges").data);
  // Tangent (4,3) gives a unit normal (-0.6,0.8). At five pixels/mm
  // the measured walls start at (60.5,55.71) and (37,49.04).
  auto near=[&](unsigned i,double expected){return std::abs(std::get<double>(lines.at(i).data)-expected)<1e-6;};
  check(near(0,60.5)&&near(1,55.71)&&near(4,37)&&near(5,49.04),"Incorrect radius or wall projection");
  check(picture.count("hatch")&&std::get<Array>(picture.at("contacts").data).size()==6,
        "End faces must stay uncertain after three contacts");
 });
 test("canvas tuple addressing respects both budgets",[]{
  auto parsed=parse_binding("at(screen.points, i * 2 + 1)",Limits{},BindingScope::draw);
  check(parsed.ok,"Canvas tuple expression rejected");
  BindingSnapshot state;
  state.screen["points"]=Array{10,11,20,21};
  std::map<std::string,double> locals{{"i",1}};
  EvalContext context;context.locals=&locals;
  Limits limits;limits.max_binding_operations=7;limits.max_binding_depth=3;
  auto read=[&]{return evaluate_binding(parsed.value,state,limits,context);};
  check(read().value==JsonValue(21),"Wrong coordinate");
  limits.max_binding_operations=6;
  check(read().reason.code=="limit_exceeded","Canvas index skipped operation budget");
  limits.max_binding_operations=7;limits.max_binding_depth=2;
  check(read().reason.code=="limit_exceeded","Canvas index skipped depth budget");
  limits.max_binding_depth=3;
  locals["i"]=.5;
  check(read().value==JsonValue(20),"Fractional expression changed");
  locals["i"]=2;
  check(!read().known,"Out-of-bounds tuple returned a coordinate");
 });
 test("binding work ceiling",[]{auto expression=parse_binding("1 + 2 + 3",Limits{});check(expression.ok,"Valid expression rejected");Limits limits;limits.max_binding_operations=2;auto value=evaluate_binding(expression.value,BindingSnapshot{},limits);check(!value.known&&value.reason.code=="limit_exceeded","Evaluation exceeded work ceiling");});
 test("Unicode backspace",[]{TextDraft draft{"A😀","A😀","",false,{}};auto result=edit_text(draft,"backspace","",2,8);check(result.ok&&result.value.draft=="A"&&draft.draft=="A😀","Backspace split scalar or mutated input");});
 test("composition blocks commit",[]{TextDraft draft{"A","A","文",true,{}};auto result=edit_text(draft,"commit","",4,8);check(!result.ok&&draft.is_composing&&draft.composition=="文","Composition committed or mutated");});
 test("composition shares byte budget",[]{TextDraft draft{"é","é","",true,{}};auto result=edit_text(draft,"composition_update","😀",4,5);check(!result.ok&&result.error.code=="limit_exceeded","Composition exceeded combined byte ceiling");});
 std::cout<<"Native resource/state cases: "<<passed<<" passed, "<<failed<<" failed\n";return int(failed);
}
