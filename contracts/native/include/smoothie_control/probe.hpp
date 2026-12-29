#pragma once
#include <array>
#include <cmath>
#include <optional>
#include <string_view>

namespace smoothie_control::probe {
enum class Routine {
#define SC_PROBE(key,...) key,
#include "probe_catalog.inc"
#undef SC_PROBE
 count
};
enum class Output {measure, x, y, z, xy, xyz, across, calibration, tool};
struct Descriptor {
 Routine routine;
 std::string_view key,group,title,preview;
 Output output;
 unsigned contacts;
 std::string_view fields;
 bool geometry_first;
};
inline constexpr Descriptor catalogue[]={
#define SC_PROBE(key,group,title,preview,policy,count,fields,first) \
 {Routine::key,#key,#group,title,#preview,Output::policy,count,fields,first},
#include "probe_catalog.inc"
#undef SC_PROBE
};
constexpr const Descriptor* find(std::string_view key){
 for(const auto& item:catalogue)if(item.key==key)return &item;
 return nullptr;
}
// Extra settings and Review must name the first solver metric, including
// when later results in the same report use different units.
struct Quantity {std::string_view name;bool degrees=false;};
constexpr Quantity primary_quantity(Routine task){
 using R=Routine;
 switch(task){
 case R::x_edge:case R::outside_corner:case R::inside_corner:case R::box_centre:case R::pocket_centre:case R::stock_envelope:
  return {"Origin X"};
 case R::y_edge:
  return {"Origin Y"};
 case R::z_surface:case R::z_plate:
  return {"Origin Z"};
 case R::step_height:
  return {"Step"};
 case R::angled_corner:
  return {"Included angle",true};
 case R::round_boss:case R::hole_centre:
  return {"Diameter"};
 case R::slot_centre:case R::outside_width:
  return {"Width"};
 case R::edge_angle:case R::rotated_rectangle:case R::angled_slot:case R::two_hole_alignment:
  return {"Rotation",true};
 case R::surface_inclination:
  return {"Tilt",true};
 case R::feature_distance:
  return {"Spacing"};
 case R::three_point_circle:case R::partial_arc:
  return {"Radius"};
 case R::bolt_circle:
  return {"Pitch diameter"};
 case R::circularity:
  return {"Radial range"};
 case R::taper:
  return {"Included taper",true};
 case R::surface_map:case R::repeatability:
  return {"Range"};
 case R::part_presence:
  return {"Top Z"};
 case R::displacement:
  return {"Displacement"};
 case R::probe_length:
  return {"Probe length"};
 case R::effective_radius:
  return {"Effective radius"};
 case R::eccentricity:
  return {"Offset X"};
 case R::directional_calibration:
  return {"Radius 0"};
 case R::reference_sphere:
  return {"Sphere tip radius"};
 case R::tool_length:case R::length_compensation:
  return {"Tool length"};
 case R::measure_tool_rack:
  return {"First tool length"};
 case R::tool_diameter:
  return {"Tool diameter"};
 case R::breakage_check:case R::tool_wear:
  return {"Loss"};
 case R::count:break;
 }
 return {};
}
// Nominal geometry only. Never infer measured references or travel limits.
constexpr double nominal_value(std::string_view key,double fallback){
 if(key=="gap")return 4;
 if(key=="step_z")return 3;
 if(key=="width")return 28;
 if(key=="height")return 20;
 if(key=="corner_angle")return 75;
 if(key=="outer")return 22;
 if(key=="sweep")return 130;
 if(key=="line_span")return 20;
 if(key=="slot_size")return 12;
 if(key=="slot")return 16;
 if(key=="grid_x")return 32;
 if(key=="grid_y")return 24;
 if(key=="level")return 4;
 if(key=="ring_size")return 20;
 if(key=="sphere")return 18;
 if(key=="tool_size")return 6;
 return fallback;
}
using Point=std::array<double,3>;
// The probe travels on rays from the nominal centre. A displaced circle
// intersects those rays at unequal angles about its actual centre. Fit the
// circle in local coordinates so machine origin and ray spacing do not bias it.
template<class Sample>
inline std::optional<Point> radial_centre(std::size_t count,const Sample& sample){
 constexpr double epsilon=1e-6;
 if(count<3||count>24)return {};
 Point mean{};
 for(std::size_t i=0;i<count;i++){
  const auto point=sample(i);
  for(unsigned j=0;j<3;j++)mean[j]+=point[j]*(1.0/count);
 }
 double xx=0,xy=0,yy=0,xr=0,yr=0;
 for(std::size_t i=0;i<count;i++){
  const auto p=sample(i);
  const double x=p[0]-mean[0],y=p[1]-mean[1],squared=x*x+y*y;
  xx+=x*x;xy+=x*y;yy+=y*y;
  xr+=x*squared;yr+=y*squared;
 }
 const double det=xx*yy-xy*xy,trace=xx+yy;
 if(trace<=epsilon*epsilon||!(det>epsilon*trace*trace))return {};
 mean[0]+=(yy*xr-xy*yr)/(2*det);
 mean[1]+=(xx*yr-xy*xr)/(2*det);
 for(double coordinate:mean)if(!std::isfinite(coordinate))return {};
 return mean;
}
struct SphereSection {double centre_z,radius;};
// Equate squared distances from the unknown centre to the measured
// section and top hit. Even a qualified top hit can be slightly off axis.
inline std::optional<SphereSection> sphere_section(Point section,double radius,Point top){
 const double h=top[2]-section[2],dx=top[0]-section[0],dy=top[1]-section[1];
 if(!(h>1e-6&&radius>0))return {};
 const double z=(h*h+dx*dx+dy*dy-radius*radius)/(2*h);
 const double r=std::hypot(radius,z);
 if(!(h>z)||!std::isfinite(r)||!std::isfinite(section[2]+z))return {};
 return SphereSection{section[2]+z,r};
}
// Ordered contacts along a straight edge define the tangent even when
// the programmed approach was oblique. Positive distance is to its left.
inline Point normal_offset(Point p,const Point& first,const Point& second,double distance){
 const double dx=second[0]-first[0],dy=second[1]-first[1];
 const double span=std::hypot(dx,dy);
 if(span>1e-6){
  p[0]-=dy*distance/span;
  p[1]+=dx*distance/span;
 }
 return p;
}
// The first two hits run outwards on one ray. The second pair runs
// outwards on the counterclockwise ray. Correct on opposite sides.
inline std::optional<Point> angled_vertex(Point a,Point b,Point c,Point d,double ball){
 const double ux=b[0]-a[0],uy=b[1]-a[1],vx=d[0]-c[0],vy=d[1]-c[1];
 const double det=ux*vy-uy*vx,first=std::hypot(ux,uy),second=std::hypot(vx,vy);
 if(first<=1e-6||second<=1e-6||!(det>.001*first*second))return {};
 const auto p=normal_offset(a,a,b,ball),q=normal_offset(c,c,d,-ball);
 const double along=((q[0]-p[0])*vy-(q[1]-p[1])*vx)/det;
 const Point corner{p[0]+along*ux,p[1]+along*uy,p[2]};
 if(!std::isfinite(corner[0])||!std::isfinite(corner[1]))return {};
 return corner;
}
struct Dimensions {
 unsigned across=0,holes=6,grid=5,samples=8,first_tool=1,last_tool=6;
 double ball=0,plate=0,vertical_correction=0,reference_diameter=0;
 Point datum{};
 double agreement=.02,loss_limit=.05,window=0;
 bool clockwise=false;
};
constexpr unsigned expected_contacts(Routine task,const Dimensions& d){
 switch(task){
 case Routine::bolt_circle:return d.holes>=3&&d.holes<=24?4*d.holes:0;
 case Routine::surface_map:return d.grid==3||d.grid==5||d.grid==7?d.grid*d.grid:0;
 case Routine::repeatability:case Routine::circularity:return d.samples==8||d.samples==12||d.samples==16?d.samples:0;
 case Routine::measure_tool_rack:return d.first_tool>=1&&d.last_tool>=d.first_tool&&d.last_tool-d.first_tool<96?d.last_tool-d.first_tool+1:0;
 default:return unsigned(task)<unsigned(Routine::count)?catalogue[unsigned(task)].contacts:0;
 }
}
}
