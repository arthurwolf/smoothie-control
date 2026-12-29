#include <smoothie_control/probe_path.hpp>
#include "internal/protocol.hpp"
#include <cmath>

namespace smoothie_control::probe {
namespace {
using Path=Result<std::vector<Target>>;
using R=Routine;
constexpr double radians=3.14159265358979323846/180;
Point along(Point p,Point delta,double distance){
 for(unsigned i=0;i<3;i++)p[i]+=delta[i]*distance;
 return p;
}
Point radial(double degrees){return {std::cos(degrees*radians),std::sin(degrees*radians),0};}
Point opposite(Point p){return {-p[0],-p[1],-p[2]};}
Path reject(const char* message){return Path::failure(machine_detail::error("invalid_probe_geometry",message));}
}
Path targets(R task,const Dimensions& d,const Layout& l){
 const unsigned count=expected_contacts(task,d);
 if(!count||count>96||d.across>1||(l.x_sign!=1&&l.x_sign!=-1)||(l.y_sign!=1&&l.y_sign!=-1))return reject("Invalid approach");
 for(double v:{l.width,l.height,l.diameter,l.angle,l.included,l.span,l.sweep,l.level,l.step,l.gap,l.step_x,l.step_y,
               l.centre[0],l.centre[1],l.centre[2],d.ball,d.reference_diameter})
  if(!std::isfinite(v))return reject("Invalid dimensions");
 if(d.ball<0||std::abs(l.angle)>360)return reject("Invalid tool or rotation");
 std::vector<Target> out;
 out.reserve(count);
 const auto c=l.centre,u=radial(l.angle),v=radial(l.angle+90);
 const Point down={0,0,-1},x={double(l.x_sign),0,0},y={0,double(l.y_sign),0};
 auto add=[&](Point p,Point direction,unsigned tool=0,unsigned index=0){out.push_back({p,direction,tool,index});};
 auto walls=[&](Point direction,double size,bool inside){
  for(int sign:{-1,1}){
   auto approach=sign==1?direction:opposite(direction);
   add(along(c,approach,size/2),inside?approach:opposite(approach));
  }
 };
 auto ring=[&](unsigned n,double diameter,bool inside,double depth,unsigned index=0){
  for(unsigned i=0;i<n;i++){
   // Calibration values are labelled in machine directions. A part
   // rotation must not rotate the ring rays under those fixed labels.
   const auto dir=radial((task==R::directional_calibration?0.:l.angle)+360.*i/n);
   add(along(along(c,down,depth),dir,diameter/2),inside?dir:opposite(dir),0,index);
  }
 };
 switch(task){
 case R::x_edge:case R::y_edge:{
  if(l.gap<=d.ball)return reject("Insufficient starting gap");
  const auto dir=task==R::x_edge?x:y;
  add(along(c,dir,l.gap),dir);break;
 }
 case R::z_surface:case R::z_plate:case R::part_presence:case R::probe_length:add(c,down);break;
 case R::repeatability:for(unsigned i=0;i<count;i++)add(c,down);break;
 case R::step_height:
  if(l.span<=2*d.ball)return reject("Step points too close");
  add(c,down);add(along(along(c,u,l.span),down,-l.step),down);break;
 case R::outside_corner:
  if(l.gap<=d.ball||l.step_x<=l.gap+d.ball||l.step_y<=l.gap+d.ball)return reject("Insufficient sidestep");
  add(along(along(c,x,l.gap),y,l.step_y),x);
  add(along(along(c,y,l.gap),x,l.step_x),y);break;
 case R::inside_corner:
  if(l.width<=2*d.ball||l.height<=2*d.ball)return reject("Corner too narrow");
  add(along(c,x,l.width/2),x);add(along(c,y,l.height/2),y);break;
 case R::angled_corner:{
  if(l.included<5||l.included>175||l.span<=2*d.ball)return reject("Unstable corner");
  const auto second=radial(l.angle+l.included);
  for(double fraction:{.5,1.5})add(along(c,u,l.span*fraction),v);
  for(double fraction:{.5,1.5})add(along(c,second,l.span*fraction),radial(l.angle+l.included-90));
  break;
 }
 case R::pocket_centre:
  if(l.width<=2*d.ball||l.height<=2*d.ball)return reject("Pocket too narrow");
  walls({1,0,0},l.width,true);walls({0,1,0},l.height,true);break;
 case R::slot_centre:
  if(l.width<=2*d.ball)return reject("Slot too narrow");
  walls(d.across?Point{0,1,0}:Point{1,0,0},l.width,true);break;
 case R::rotated_rectangle:case R::angled_slot:case R::edge_angle:{
  if(l.span<=2*d.ball)return reject("Insufficient line span");
  const bool slot=task==R::angled_slot;
  const double half=task==R::edge_angle?0:l.height/2;
  if(task!=R::edge_angle&&half<=d.ball)return reject("Insufficient width");
  for(int sign:{-1,1})add(along(along(c,u,sign*l.span/2),v,-half),slot?opposite(v):v);
  if(task!=R::edge_angle)add(along(c,v,half),slot?v:opposite(v));
  if(task==R::rotated_rectangle){
   if(l.width<=l.span+2*d.ball)return reject("Edge points outside face");
   walls(u,l.width,false);
  }
  break;
 }
 case R::surface_inclination:case R::surface_map:{
  if(l.width<=0||l.height<=0)return reject("Empty footprint");
  const unsigned n=task==R::surface_map?d.grid:2;
  for(unsigned i=0;i<count;i++){
   const unsigned row=i/n,col=task==R::surface_map&&(row%2)?n-1-i%n:i%n;
   add(along(along(c,u,l.width*(double(col)/(n-1)-.5)),v,l.height*(double(row)/(n-1)-.5)),down);
  }
  break;
 }
 case R::round_boss:case R::three_point_circle:case R::circularity:case R::taper:
  if(l.diameter<=0)return reject("Missing outside diameter");
  if(task==R::taper){
   if(l.level<=0)return reject("Missing lower section");
   ring(4,l.diameter,false,0);ring(4,l.diameter,false,l.level);
  }else ring(count,l.diameter,false,0);
  break;
 case R::partial_arc:
  if(l.diameter<=0||l.sweep<5||l.sweep>355)return reject("Invalid sweep");
  for(unsigned i=0;i<3;i++){
   const auto dir=radial(l.angle+l.sweep*i/2);
   add(along(c,dir,l.diameter/2),opposite(dir));
  }
  break;
 case R::displacement:
  if(l.width<=0||l.height<=0||l.level<=d.ball)return reject("Missing reference bounds");
  add(c,down);add(along(along(c,down,l.level),x,-l.width/2),x);
  add(along(along(c,down,l.level),y,-l.height/2),y);break;
 case R::reference_sphere:
  if(d.reference_diameter<=0)return reject("Missing sphere reference");
  ring(4,d.reference_diameter,false,0);add(along(c,down,-d.reference_diameter/2),down);break;
 case R::effective_radius:case R::eccentricity:case R::directional_calibration:
  if(d.reference_diameter<=2*d.ball)return reject("Ring too small");
  if(task==R::eccentricity){
   for(unsigned index:{0,180})for(Point dir:{Point{1,0,0},Point{-1,0,0},Point{0,1,0},Point{0,-1,0}})
    add(along(c,dir,d.reference_diameter/2),dir,0,index);
  }else ring(count,d.reference_diameter,true,0);
  break;
 case R::tool_diameter:
  if(!d.first_tool||d.reference_diameter<=0)return reject("Unknown tool or pad");
  add(along(c,x,-d.reference_diameter/2),x,d.first_tool);
  add(along(c,x,d.reference_diameter/2),opposite(x),d.first_tool);break;
 case R::tool_length:case R::length_compensation:case R::breakage_check:case R::tool_wear:case R::measure_tool_rack:
  if(!d.first_tool||d.first_tool>999||count>1000-d.first_tool)return reject("Invalid tool range");
  for(unsigned i=0;i<count;i++)add(c,down,d.first_tool+i);
  break;
 default:return reject("Adaptive search required");
 }
 if(out.size()!=count)return reject("Incomplete path");
 for(const auto& item:out)for(double coordinate:item.surface)
  if(!std::isfinite(coordinate))return reject("Unrepresentable surface");
 return Path::success(std::move(out));
}
}
