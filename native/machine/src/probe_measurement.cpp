#include <smoothie_control/probe_measurement.hpp>
#include "internal/protocol.hpp"
#include <cmath>

namespace smoothie_control::probe {
namespace {
constexpr double pi=3.14159265358979323846;
constexpr double epsilon=1e-6;
using Answer=Result<Measurement>;
using R=Routine;
Answer reject(const char* reason){return Answer::failure(machine_detail::error("invalid_probe_measurement",reason));}
bool finite(const Point& p){return std::all_of(p.begin(),p.end(),[](double v){return std::isfinite(v);});}
Point sub(Point a,Point b){for(unsigned i=0;i<3;i++)a[i]-=b[i];return a;}
Point offset(Point a,Point n,double v){for(unsigned i=0;i<3;i++)a[i]+=v*n[i];return a;}
Point mid(Point a,Point b){return offset(a,sub(b,a),.5);}
double norm(Point a){return std::hypot(a[0],a[1]);}
double distance(Point a,Point b){return norm(sub(a,b));}
double cross(Point a,Point b){return a[0]*b[1]-a[1]*b[0];}
double yaw(Point a,Point b){return std::atan2(b[1]-a[1],b[0]-a[0])*180/pi;}
bool independent(Point a,Point b){
 return norm(a)>epsilon&&norm(b)>epsilon&&std::abs(cross(a,b))>.001*norm(a)*norm(b);
}
std::optional<Circle> circle(Point a,Point b,Point c){
 const auto u=sub(b,a),v=sub(c,a);
 if(!independent(u,v))return {};
 const double det=2*cross(u,v),p=norm(u)*norm(u),q=norm(v)*norm(v);
 const Point centre={a[0]+(p*v[1]-q*u[1])/det,a[1]+(q*u[0]-p*v[0])/det,a[2]};
 if(!finite(centre))return {};
 return Circle{centre,distance(a,centre)};
}
// Perpendicular chords can be displaced from the true centre. Opposite
// ball-centre midpoints determine one coordinate each, not the diameter.
std::optional<Circle> chords(const Reading* q,double tolerance){
 const auto a=q[0].position,b=q[1].position,c=q[2].position,d=q[3].position;
 if(a[0]<=b[0]||c[1]<=d[1]||std::abs(a[1]-b[1])>tolerance||std::abs(c[0]-d[0])>tolerance)return {};
 const Point centre={mid(a,b)[0],mid(c,d)[1],a[2]};
 double low=distance(a,centre),high=low,total=0;
 for(unsigned i=0;i<4;i++){
  const auto point=q[i].position;
  if(std::abs(a[2]-point[2])>tolerance)return {};
  const double r=distance(point,centre);
  low=std::min(low,r);high=std::max(high,r);total+=r;
 }
 if(low<=epsilon||high-low>tolerance)return {};
 return Circle{centre,total/4};
}
void add(Measurement& m,std::string name,double v,bool degrees=false){m.metrics.push_back({std::move(name),v,degrees});}
void centre(Measurement& m,Point p){
 m.origin[0]=p[0];m.origin[1]=p[1];add(m,"Centre X",p[0]);add(m,"Centre Y",p[1]);
}
Answer pattern(R task,const Dimensions& d,const std::vector<Reading>& hits){
 Measurement m;
 const auto n=hits.size()/4;
 std::vector<Circle> holes;holes.reserve(n);
 Point average{};
 for(unsigned i=0;i<n;i++){
  auto bore=bore_section(hits,4*i,d.agreement);
  if(!bore)return reject("Inconsistent hole contacts");
  holes.push_back(*bore);
  average=offset(average,bore->centre,1.0/n);
 }
 const auto a=holes[0].centre,b=holes[1].centre;
 if(distance(a,b)<=epsilon)return reject("Coincident hole centres");
 if(task!=R::bolt_circle){
  if(task==R::two_hole_alignment){add(m,"Rotation",yaw(b,a),true);centre(m,average);}
  add(m,"Spacing",distance(a,b));add(m,"Delta X",a[0]-b[0]);add(m,"Delta Y",a[1]-b[1]);
 }else{
  double pitch=0;
  for(const auto& hole:holes)pitch+=distance(hole.centre,average)/n;
  const double first=yaw(average,a);
  add(m,"Pitch diameter",2*pitch);add(m,"First hole",first,true);centre(m,average);
  for(unsigned i=0;i<n;i++){
   const auto& hole=holes[i];
   const double angle=first*pi/180+(d.clockwise?-1:1)*2*pi*i/n;
   const Point expected=offset(average,{std::cos(angle),std::sin(angle),0},pitch);
   if(distance(expected,hole.centre)>d.agreement||pitch*std::sin(pi/n)<=hole.radius+d.ball)
    return reject("Invalid pitch, hole order or spacing");
   add(m,"H"+std::to_string(i+1)+" angle",yaw(average,hole.centre),true);
  }
 }
 for(unsigned i=0;i<n;i++){
  const auto prefix="H"+std::to_string(i+1);
  add(m,prefix+" diameter",2*(holes[i].radius+d.ball));
  add(m,prefix+" X",holes[i].centre[0]);add(m,prefix+" Y",holes[i].centre[1]);
 }
 for(const auto& item:m.metrics)if(!std::isfinite(item.value))return reject("Invalid pattern");
 return Answer::success(std::move(m));
}
}
std::optional<Circle> bore_section(const std::vector<Reading>& hits,std::size_t first,double agreement){
 if(first>hits.size()||hits.size()-first<4||!(agreement>=0)||!std::isfinite(agreement))return {};
 for(unsigned j=0;j<4;j++)if(!finite(hits[first+j].position))return {};
 return chords(hits.data()+first,agreement);
}
Answer solve(R task,const Dimensions& d,const std::vector<Reading>& hits){
 if(hits.empty()||hits.size()!=expected_contacts(task,d))return reject("Incomplete contact set");
 if(!finite(d.datum)||d.across>1)return reject("Invalid reference");
 for(double v:{d.ball,d.plate,d.vertical_correction,d.reference_diameter,d.agreement,d.loss_limit,d.window})
  if(!std::isfinite(v)||v<0)return reject("Invalid setup");
 for(const auto& hit:hits){
  if(!finite(hit.position)||!finite(hit.direction))return reject("Invalid contact");
  if(std::abs(std::hypot(norm(hit.direction),hit.direction[2])-1)>epsilon)return reject("Invalid contact direction");
 }
 if(task==R::bolt_circle||task==R::two_hole_alignment||task==R::feature_distance)return pattern(task,d,hits);
 Measurement m;
 auto value=[&](const std::string& name,double v){add(m,name,v);};
 auto angle=[&](const std::string& name,double v){add(m,name,v,true);};
 auto axis=[&](unsigned i,double v){m.origin[i]=v;value(std::string("Origin ")+"XYZ"[i],v);};
 auto raw=[&](unsigned i){return hits[i].position;};
 auto face=[&](unsigned i){return offset(raw(i),hits[i].direction,d.ball);};
 auto pair=[&](unsigned i,unsigned j){return mid(face(i),face(i+1))[j];};
 const auto a=face(0);
 switch(task){
 case R::x_edge:axis(0,a[0]);break;
 case R::y_edge:axis(1,a[1]);break;
 case R::z_surface:axis(2,a[2]);break;
 case R::z_plate:axis(2,raw(0)[2]-d.plate-d.vertical_correction);break;
 case R::step_height:value("Step",face(1)[2]-a[2]);value("First Z",a[2]);value("Second Z",face(1)[2]);break;
 case R::outside_corner:case R::inside_corner:axis(0,a[0]);axis(1,face(1)[1]);break;
 case R::angled_corner:{
  const Point u=sub(raw(1),raw(0)),v=sub(raw(3),raw(2));
  const auto corner=angled_vertex(raw(0),raw(1),raw(2),raw(3),d.ball);
  if(!corner)return reject("Parallel or reversed faces");
  angle("Included angle",std::atan2(std::abs(cross(u,v)),u[0]*v[0]+u[1]*v[1])*180/pi);
  centre(m,*corner);break;
 }
 case R::slot_centre:case R::outside_width:{
  const unsigned i=task==R::slot_centre?0:1,j=d.across;
  const double width=std::abs(face(i)[j]-face(i+1)[j]);
  if(width<=epsilon)return reject("Zero width");
  value("Width",width);axis(j,pair(i,j));break;
 }
 case R::stock_envelope:case R::box_centre:case R::pocket_centre:{
  for(unsigned j=0;j<2;j++){
   const unsigned i=2*j+(task==R::pocket_centre?0:1);
   const double l=face(i)[j],r=face(i+1)[j];
   if(std::abs(l-r)<=epsilon)return reject("Coincident walls");
   axis(j,pair(i,j));value(j?"Depth":"Width",std::abs(l-r));
   value(j?"Min Y":"Min X",std::min(l,r));value(j?"Max Y":"Max X",std::max(l,r));
  }
  if(task==R::stock_envelope)axis(2,a[2]);
  break;
 }
 case R::hole_centre:{
  // Final pairs are Y then X. Reorder into the X then Y convention.
  const Reading ordered[]={hits[4],hits[5],hits[2],hits[3]};
  const auto bore=chords(ordered,d.agreement);
  if(!bore||std::abs(mid(raw(0),raw(1))[0]-bore->centre[0])>d.agreement)return reject("Bore mismatch");
  for(const auto& hit:hits)if(std::abs(distance(hit.position,bore->centre)-bore->radius)>d.agreement||
    std::abs(hit.position[2]-bore->centre[2])>d.agreement)return reject("Bore radius mismatch");
  value("Diameter",2*(bore->radius+d.ball));centre(m,bore->centre);break;
 }
 case R::edge_angle:case R::rotated_rectangle:case R::angled_slot:{
  // Fit the measured tangent from ball centres. The programmed travel
  // may be oblique to the actual edge, so it is not a radius vector.
  const auto u=sub(raw(1),raw(0));
  const double span=norm(u);
  if(span<=epsilon)return reject("Coincident edge points");
  angle("Rotation",yaw(raw(0),raw(1)));
  if(task==R::edge_angle){value("Rise",u[1]);break;}
  const Point n={-u[1]/span,u[0]/span,0};
  const double separation=cross(u,sub(raw(2),raw(0)))/span;
  const double width=separation+(task==R::angled_slot?2:-2)*d.ball;
  if(separation<=epsilon||width<=epsilon)return reject("Invalid wall separation");
  auto origin=offset(mid(raw(0),raw(1)),n,separation/2);
  value("Across",width);
  if(task==R::rotated_rectangle){
   const auto ends=sub(raw(4),raw(3));
   const double along=cross(ends,n)-2*d.ball;
   if(along<=epsilon)return reject("Coincident ends");
   value("Along",along);
   origin=offset(origin,u,cross(sub(mid(raw(3),raw(4)),origin),n)/span);
  }
  centre(m,origin);break;
 }
 case R::surface_inclination:{
  const auto u=sub(face(1),a),v=sub(face(2),a);
  if(!independent(u,v))return reject("Collinear plane samples");
  const double x=(u[2]*v[1]-v[2]*u[1])/cross(u,v),y=(v[2]*u[0]-u[2]*v[0])/cross(u,v);
  angle("Tilt",std::atan(std::hypot(x,y))*180/pi);angle("X slope",std::atan(x)*180/pi);angle("Y slope",std::atan(y)*180/pi);break;
 }
 case R::three_point_circle:case R::partial_arc:{
  auto fit=circle(raw(0),raw(1),raw(2));
  if(!fit||fit->radius<=d.ball)return reject("Invalid circular fit");
  value("Radius",fit->radius-d.ball);centre(m,fit->centre);break;
 }
 case R::round_boss:case R::effective_radius:case R::reference_sphere:case R::taper:{
  auto section=[&](unsigned i)->std::optional<Circle>{
   auto fit=circle(raw(i),raw(i+1),raw(i+2));
   if(!fit)return {};
   for(unsigned j=i;j<i+4;j++)if(std::abs(raw(j)[2]-fit->centre[2])>d.agreement||
      std::abs(distance(raw(j),fit->centre)-fit->radius)>d.agreement)return {};
   return fit;
  };
  auto fit=section(0);
  if(!fit)return reject("Section mismatch");
  if(task==R::effective_radius){
   const double r=d.reference_diameter/2-fit->radius;
   if(r<=0)return reject("Check ring diameter");
   value("Effective radius",r);break;
  }
  if(task==R::reference_sphere){
   const auto sphere=sphere_section(fit->centre,fit->radius,raw(4));
   if(!sphere||distance(raw(4),fit->centre)>d.agreement||d.reference_diameter<=0)return reject("Invalid sphere cap");
   const double r=sphere->radius;
   if(r<=d.reference_diameter/2)return reject("Check sphere diameter");
   value("Sphere tip radius",r-d.reference_diameter/2);
   value("Sphere X",fit->centre[0]);value("Sphere Y",fit->centre[1]);value("Sphere Z",sphere->centre_z);break;
  }
  if(fit->radius<=d.ball)return reject("Check tip radius");
  if(task==R::round_boss){value("Diameter",2*(fit->radius-d.ball));centre(m,fit->centre);break;}
  auto lower=section(4);
  const double dz=raw(0)[2]-raw(4)[2];
  if(!lower||lower->radius<=d.ball||dz<=epsilon||distance(lower->centre,fit->centre)>d.agreement)return reject("Invalid taper levels");
  angle("Included taper",2*std::atan((lower->radius-fit->radius)/dz)*180/pi);
  value("Upper diameter",2*(fit->radius-d.ball));value("Lower diameter",2*(lower->radius-d.ball));break;
 }
 case R::circularity:{
  for(const auto& hit:hits)if(std::abs(hit.position[2]-raw(0)[2])>d.agreement)
   return reject("Mixed section heights");
  const auto fitted=radial_centre(hits.size(),raw);
  if(!fitted)return reject("Invalid radial section");
  const Point c=*fitted;
  double low=distance(raw(0),c),high=low,sum=0;
  for(const auto& hit:hits){
   const double r=distance(c,hit.position);low=std::min(low,r);high=std::max(high,r);sum+=r;
  }
  if(low<=d.ball)return reject("Invalid radial readings");
  value("Radial range",high-low);value("Mean diameter",2*(sum/hits.size()-d.ball));break;
 }
 case R::surface_map:case R::repeatability:{
  double low=a[2],high=low,avg=0,m2=0;
  for(unsigned i=0;i<hits.size();i++){
   const double z=face(i)[2],diff=z-avg;avg+=diff/(i+1);m2+=diff*(z-avg);
   low=std::min(low,z);high=std::max(high,z);
  }
  value("Range",high-low);
  if(task==R::surface_map){value("Min Z",low);value("Max Z",high);}
  else{value("Mean Z",avg);value("Sample deviation",std::sqrt(m2/(hits.size()-1)));}
  break;
 }
 case R::part_presence:value("Top Z",a[2]);m.outside_limit=std::abs(a[2]-d.datum[2])>d.window;break;
 case R::displacement:{
  const double x=face(1)[0]-d.datum[0],y=face(2)[1]-d.datum[1];
  value("Displacement",std::hypot(x,y));value("Delta X",x);value("Delta Y",y);break;
 }
 case R::probe_length:value("Probe length",raw(0)[2]-d.datum[2]);break;
 case R::eccentricity:{
  const auto initial=chords(hits.data(),d.agreement);
  const auto reversed=chords(hits.data()+4,d.agreement);
  if(!initial||!reversed||std::abs(initial->centre[2]-reversed->centre[2])>d.agreement||
     std::abs(initial->radius-reversed->radius)>d.agreement||
     std::max(initial->radius,reversed->radius)>=d.reference_diameter/2)
   return reject("Check both indexed ring sections");
  for(unsigned i=0;i<2;i++)value(i?"Offset Y":"Offset X",(initial->centre[i]-reversed->centre[i])/2);
  break;
 }
 case R::directional_calibration:
  for(unsigned i=0;i<8;i++){
   // A nominal direction is meaningful only on a ray through the
   // certified centre. An off-axis chord would bias the inferred radius.
   const auto delta=sub(raw(i),d.datum);
   const double theta=i*pi/4;
   const Point ray{std::cos(theta),std::sin(theta),0};
   const double r=d.reference_diameter/2-norm(delta);
   if(r<=0||delta[0]*ray[0]+delta[1]*ray[1]<=epsilon||
      std::abs(cross(delta,ray))>d.agreement||std::abs(raw(i)[2]-raw(0)[2])>d.agreement)
    return reject("Invalid directional radius");
   value("Radius "+std::to_string(i*45),r);
  }
  break;
 case R::tool_diameter:{
  const auto left=raw(0),right=raw(1);
  if(!d.first_tool||hits[0].tool!=d.first_tool||hits[1].tool!=d.first_tool||
     std::abs(left[2]-right[2])>d.agreement||std::abs(left[1]-d.datum[1])>d.agreement||
     std::abs(right[1]-d.datum[1])>d.agreement||std::abs(mid(left,right)[0]-d.datum[0])>d.agreement||
     hits[0].direction[0]<1-epsilon||hits[1].direction[0]>-1+epsilon)
   return reject("Check cutter identity and opposing pad contacts");
  const double diameter=right[0]-left[0]-d.reference_diameter;
  if(d.reference_diameter<=0||diameter<=0)return reject("Invalid setter span");
  value("Tool diameter",diameter);break;
 }
 case R::tool_length:case R::length_compensation:case R::breakage_check:case R::tool_wear:case R::measure_tool_rack:
  for(unsigned i=0;i<hits.size();i++){
   const auto& hit=hits[i];
   if(!hit.tool||hit.tool!=d.first_tool+i)return reject("Unexpected tool");
   const double length=hit.position[2]-d.datum[2];
   if(length<=0)return reject("Check gauge reference");
   const auto name="T"+std::to_string(hit.tool)+" length";
   if(task==R::breakage_check||task==R::tool_wear||task==R::length_compensation){
    if(!hit.reference_length||!std::isfinite(*hit.reference_length)||*hit.reference_length<=0)return reject("Missing tool reference");
    const double loss=*hit.reference_length-length;
    if(task==R::length_compensation){
     value(name,length);
     value("Stored length",*hit.reference_length);
     value("Change",-loss);
    }else{
     m.length_loss=loss;
     value("Loss",loss);value("Limit",d.loss_limit);m.outside_limit=loss>d.loss_limit;
     value(name,length);
     value("Reference length",*hit.reference_length);
    }
   }else value(name,length);
  }
  break;
 default:return reject("Unknown operation");
 }
 for(const auto& item:m.metrics)if(!std::isfinite(item.value))return reject("Non-finite measurement");
 return Answer::success(std::move(m));
}
}
