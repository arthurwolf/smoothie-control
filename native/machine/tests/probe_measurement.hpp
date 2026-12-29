#pragma once
#include <smoothie_control/probe_measurement.hpp>
#include <cmath>

namespace {
template<typename Check> void measurement_tests(Check check){
 using namespace smoothie_control::probe;
 using R=Routine;
 using Rows=std::vector<Reading>;
 const Point down={0,0,-1};
 const auto hit=[&](double x,double y,double z=0){return Reading{{x,y,z},down,0,{}};};
 const auto ring=[&](double r,double z){return Rows{hit(r,0,z),hit(0,r,z),hit(-r,0,z),hit(0,-r,z)};};
 const auto bore=[&](double x,double y){return Rows{hit(x+3,y),hit(x-3,y),hit(x,y+3),hit(x,y-3)};};
 std::array<unsigned,unsigned(R::count)> seen{};
 Dimensions d;
 d.ball=1;d.plate=3;d.reference_diameter=18;d.datum={0,0,-40};
 auto test=[&](R routine,Rows rows,double first){
  const auto answer=solve(routine,d,rows);
  const auto& spec=catalogue[unsigned(routine)];
  check(find(spec.key)==&spec,"Probe catalogue key collision");
  check(answer.ok&&!answer.value.metrics.empty(),spec.title.data());
  check(std::abs(answer.value.metrics[0].value-first)<1e-6,spec.title.data());
  if(spec.output==Output::measure||spec.output==Output::tool||spec.output==Output::calibration)
   for(auto coordinate:answer.value.origin)check(!coordinate,"Unexpected origin");
  ++seen[unsigned(routine)];
  rows.pop_back();
  check(!solve(routine,d,rows).ok,"Accepted incomplete measurements");
 };
 const Reading x{{159,105,-44},{1,0,0},0,{}},y{{165,99,-44},{0,1,0},0,{}};
 test(R::x_edge,{x},160);test(R::y_edge,{y},100);
 test(R::outside_corner,{x,y},160);test(R::inside_corner,{x,y},160);
 auto corrected=d;
 corrected.vertical_correction=1.5;
 const auto plate=solve(R::z_plate,corrected,{hit(0,0,-35.5)});
 check(plate.ok&&plate.value.origin[2]==-40,"Plate ignored or doubled vertical correction");
 test(R::z_plate,{hit(0,0,-37)},-40);test(R::z_surface,{hit(0,0,-39)},-40);
 test(R::step_height,{hit(1,1,-42),hit(8,1,-39)},3);
 test(R::angled_corner,{hit(0,0),hit(4,0),hit(0,1),hit(0,5)},90);
 // Both search axes miss the measured normals by the same rotation.
 const Rows skew_corner={{{7,4,0},{0,1,0},0,{}},{{11,7,0},{0,1,0},0,{}},
                         {{-3,4,0},{1,0,0},0,{}},{{-6,8,0},{1,0,0},0,{}}};
 const auto vertex=solve(R::angled_corner,d,skew_corner);
 check(vertex.ok&&std::abs(vertex.value.origin[0].value_or(0)-.8)<1e-6&&
       std::abs(vertex.value.origin[1].value_or(0)-.6)<1e-6,"Oblique corner intersection");
 auto reversed=skew_corner;
 std::swap(reversed[2],reversed[3]);
 check(!solve(R::angled_corner,d,reversed).ok,"Accepted reversed second corner face");
 const Rows walls={hit(-4,0),hit(4,0),hit(0,5),hit(0,-5)};
 test(R::pocket_centre,walls,0);
 auto box=walls;box.insert(box.begin(),hit(0,0,2));
 test(R::box_centre,box,0);test(R::stock_envelope,box,0);
 test(R::slot_centre,{walls[0],walls[1]},8);
 test(R::outside_width,{box[0],box[1],box[2]},8);
 test(R::hole_centre,{hit(3,0),hit(-3,0),hit(0,3),hit(0,-3),hit(3,0),hit(-3,0)},8);
 test(R::edge_angle,{hit(0,0),hit(3,3)},45);
 Rows slot={hit(-3,-4),hit(3,-4),hit(0,4)};
 test(R::angled_slot,slot,0);slot.push_back(hit(-8,0));slot.push_back(hit(8,0));
 test(R::rotated_rectangle,slot,0);
 // A 3:4:5 triangle sets the tilt independently of the search axes.
 // Ball centres span 10 mm across and 20 mm along, centred on (12,9).
 Rows tilted={{{11,2,0},{0,1,0},0,{}},{{19,8,0},{0,1,0},0,{}},{{9,13,0},{0,-1,0},0,{}},
              {{4,3,0},{1,0,0},0,{}},{{20,15,0},{-1,0,0},0,{}}};
 const auto rectangle=solve(R::rotated_rectangle,d,tilted);
 check(rectangle.ok&&std::abs(rectangle.value.metrics[1].value-8)<1e-6&&
       std::abs(rectangle.value.metrics[2].value-18)<1e-6&&
       std::abs(rectangle.value.origin[0].value_or(0)-12)<1e-6&&
       std::abs(rectangle.value.origin[1].value_or(0)-9)<1e-6,"Oblique rectangle radius correction");
 std::swap(tilted[3],tilted[4]);
 check(!solve(R::rotated_rectangle,d,tilted).ok,"Accepted reversed end faces");
 tilted.resize(3);
 for(auto& row:tilted)row.direction[1]*=-1;
 const auto groove=solve(R::angled_slot,d,tilted);
 check(groove.ok&&std::abs(groove.value.metrics[1].value-12)<1e-6,"Oblique slot radius correction");
 test(R::surface_inclination,{hit(0,0),hit(3,0),hit(0,4,4)},45);
 const auto append=[](Rows& a,const Rows& b){a.insert(a.end(),b.begin(),b.end());};
 auto pair=bore(12,0);append(pair,bore(-12,0));
 test(R::two_hole_alignment,pair,0);test(R::feature_distance,pair,24);
 for(unsigned count:{3,4,5,6,8,12,24})for(bool clockwise:{false,true}){
  d.holes=count;d.clockwise=clockwise;
  Rows pattern;
  for(unsigned i=0;i<count;i++){
   const double angle=.7+(clockwise?-1.0:1.0)*i*2*std::acos(-1.0)/count;
   append(pattern,bore(50*std::cos(angle)+4,50*std::sin(angle)-2));
  }
  test(R::bolt_circle,pattern,100);
  pattern[1].position[0]+=.3;
  check(!solve(R::bolt_circle,d,pattern).ok,"Inconsistent bolt accepted");
 }
 auto section=ring(10,0);
 test(R::round_boss,section,18);
 test(R::three_point_circle,{section[0],section[1],section[2]},9);
 test(R::partial_arc,{section[0],section[1],section[2]},9);
 check(!solve(R::partial_arc,d,{hit(1,0),hit(2,0),hit(4,0)}).ok,"Collinear arc accepted");
 section.push_back(hit(0,0,10));test(R::reference_sphere,section,1);
 auto cap=ring(std::sqrt(96.),0);
 cap.push_back(hit(.015,0,2+std::sqrt(100.-.015*.015)));
 const auto sphere=solve(R::reference_sphere,d,cap);
 check(sphere.ok&&std::abs(sphere.value.metrics[0].value-1)<1e-9&&
       std::abs(sphere.value.metrics[3].value-2)<1e-9,"Off-axis sphere contact changed gauge centre");
 cap.back().position[0]=.03;
 check(!solve(R::reference_sphere,d,cap).ok,"Out-of-tolerance sphere cap accepted");
 auto taper=ring(10,0);append(taper,ring(11,-4));test(R::taper,taper,28.07248693585);
 for(unsigned grid:{3,5,7}){
  d.grid=grid;Rows map;
  for(unsigned i=0;i<grid*grid;i++)map.push_back(hit(i%grid,i/grid,i));
  test(R::surface_map,map,grid*grid-1);
 }
 test(R::part_presence,{hit(0,0,-39)},-40);
 test(R::displacement,{hit(0,0),hit(3,0),hit(0,4)},5);
 test(R::probe_length,{hit(0,0,10)},50);
 test(R::effective_radius,ring(8,0),1);
 auto eccentric=bore(0,0);append(eccentric,bore(0,0));test(R::eccentricity,eccentric,0);
 auto shifted_ring=bore(.1,-.2);append(shifted_ring,bore(-.1,.2));
 const auto indexed=solve(R::eccentricity,d,shifted_ring);
 check(indexed.ok&&std::abs(indexed.value.metrics[0].value-.1)<1e-8&&
       std::abs(indexed.value.metrics[1].value+.2)<1e-8,"Signed indexed offset");
 shifted_ring[5].position[0]+=.5;
 check(!solve(R::eccentricity,d,shifted_ring).ok,"Inconsistent reversed section");
 for(unsigned i=4;i<8;i++)eccentric[i].position[2]+=.1;
 check(!solve(R::eccentricity,d,eccentric).ok,"Indexed height changed");
 for(unsigned samples:{8,12,16}){
  d.samples=samples;
  Rows radial;
  for(unsigned i=0;i<samples;i++){
   double a=i*2*std::acos(-1.0)/samples;
   radial.push_back(hit(8*std::cos(a),8*std::sin(a)));
  }
  if(samples==8){
   test(R::directional_calibration,radial,1);
   auto swapped=radial;
   std::swap(swapped[0],swapped[4]);
   check(!solve(R::directional_calibration,d,swapped).ok,"Reversed calibration rays");
   auto biased=radial;
   biased[0].position[1]+=.1;
   check(!solve(R::directional_calibration,d,biased).ok,"Off-axis calibration ray");
  }
  test(R::circularity,radial,0);
  // Nominal rays start 1 mm left of the centre of an 8 mm contact circle.
  Rows shifted;
  for(unsigned i=0;i<samples;i++){
   const double angle=i*2*std::acos(-1.0)/samples;
   const double x=std::cos(angle),y=std::sin(angle),travel=x+std::sqrt(64-y*y);
   shifted.push_back({{1000+x*travel,500+y*travel,-3},{-x,-y,0},0,{}});
  }
  const auto fit=solve(R::circularity,d,shifted);
  check(fit.ok&&fit.value.metrics[0].value<1e-8&&std::abs(fit.value.metrics[1].value-14)<1e-8,
        "Nominal centre error reported as out-of-round");
  shifted[0].position[0]+=.2;
  const auto oval=solve(R::circularity,d,shifted);
  check(oval.ok&&oval.value.metrics[0].value>.1,"Radial deviation lost during centre fit");
  shifted[0].position[2]+=.2;
  check(!solve(R::circularity,d,shifted).ok,"Mixed-height radial samples accepted");
  for(auto& row:shifted){row.position[1]=0;row.position[2]=0;}
  check(!solve(R::circularity,d,shifted).ok,"Collinear radial samples accepted");
  test(R::repeatability,Rows(samples,hit(1,2,3)),0);
 }
 const Reading tool{{0,0,2},down,1,42.5};
 test(R::tool_length,{tool},42);test(R::length_compensation,{tool},42);
 const auto proposal=solve(R::length_compensation,d,{tool});
 check(proposal.ok&&proposal.value.metrics.size()==3&&proposal.value.metrics[1].value==42.5&&
       proposal.value.metrics[2].value==-.5,"Tool length delta must be measured minus stored");
 auto missing=tool;
 missing.reference_length.reset();
 check(!solve(R::length_compensation,d,{missing}).ok,"Missing tool baseline accepted");
 d.loss_limit=.5;
 const auto exact=solve(R::breakage_check,d,{tool});
 check(exact.ok&&!exact.value.outside_limit&&exact.value.metrics.size()==4&&
       exact.value.metrics[2].value==42&&exact.value.metrics[3].value==42.5,"Tool loss at limit");
 d.loss_limit=.49;
 const auto worn=solve(R::tool_wear,d,{tool});
 check(worn.ok&&worn.value.outside_limit,"Tool loss beyond limit");
 Rows diameter{{{-12,0,0},{1,0,0},1,{}},{{12,0,0},{-1,0,0},1,{}}};
 test(R::tool_diameter,diameter,6);
 for(unsigned i=0;i<3;i++){
  auto mismatch=diameter;
  mismatch[1].position[i]+=.1;
  check(!solve(R::tool_diameter,d,mismatch).ok,"Misaligned setter contacts");
 }
 diameter[1].tool=2;
 check(!solve(R::tool_diameter,d,diameter).ok,"Diameter across two tools");
 test(R::breakage_check,{tool},.5);test(R::tool_wear,{tool},.5);
 Rows rack;
 for(unsigned i=1;i<=6;i++)rack.push_back({{0,0,2},down,i,{}});
 test(R::measure_tool_rack,rack,42);
 for(auto count:seen)check(count>0,"Untested probe routine");
}
}
