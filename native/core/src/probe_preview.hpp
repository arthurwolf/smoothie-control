#pragma once
#include "internal.hpp"
#include <smoothie_control/probe.hpp>

namespace smoothie_control::detail::probe_preview {
// Coordinates are in the canvas's fixed logical space. Theme and viewport
// changes affect painting only. Text-only progress still updates bindings.
inline bool rejected(const ProbeProgress& state){
 return state.stage=="Fault"||state.stage=="Stopped";
}
inline bool same_geometry(const ProbeProgress& a,const ProbeProgress& b){
 return a.session==b.session&&a.run==b.run&&a.routine==b.routine&&a.verified==b.verified&&
        rejected(a)==rejected(b)&&(a.stage=="Search")== (b.stage=="Search")&&
        a.position==b.position&&a.destination==b.destination&&a.leg_start==b.leg_start&&a.scan_samples==b.scan_samples&&a.contacts==b.contacts;
}
// Position-only observations within a leg may share a paint. Always
// publish stale/fresh transitions, contacts and a new leg immediately.
inline bool moving_within_leg(const ProbeProgress& a,const ProbeProgress& b){
 return !a.verified&&!b.verified&&a.session==b.session&&a.run==b.run&&a.routine==b.routine&&
        a.stage==b.stage&&a.destination.size()==3&&a.destination==b.destination&&
        a.leg_start==b.leg_start&&a.scan_samples==b.scan_samples&&a.contacts==b.contacts&&a.position.size()==3&&b.position.size()==3&&
        (a.position!=b.position||a.review==b.review);
}
struct Pixel {double x,y;};
// A logical-space projection has no host pixels, font or theme tokens.
// The runtime may retain it through position-only reports within a leg.
struct View {
 probe::Point centre{};
 double scale=0;
 std::uint64_t revision=0;
 Pixel operator()(probe::Point v) const{
  for(unsigned j=0;j<3;j++)v[j]-=centre[j];
  return {60+scale*(v[0]-v[1]),61+scale*(.46*(v[0]+v[1])-v[2])};
 }
};
inline bool inside_leg(const ProbeProgress& state){
 if(state.leg_start.size()!=3||state.position.size()!=3||state.destination.size()!=3)return false;
 for(unsigned i=0;i<3;i++){
  const auto ends=std::minmax(state.leg_start[i],state.destination[i]);
  if(!(state.position[i]>=ends.first&&state.position[i]<=ends.second))return false;
 }
 return true;
}
inline bool changing_band(std::string_view shape){
 return shape=="edge"||shape=="corner"||shape=="plate"||shape=="surface"||shape=="step"||
        shape=="box"||shape=="pocket"||shape=="slot";
}
template<class Emit> inline void travel_dashes(Pixel a,Pixel b,Emit emit){
 const double dx=(b.x-a.x)/10,dy=(b.y-a.y)/10;
 for(int i=0;i<10;i+=2)emit(a.x+i*dx,a.y+i*dy,a.x+(i+1)*dx,a.y+(i+1)*dy);
}
// Update only the 22 existing numeric slots in the transaction's private
// copy. No property, type, cardinality or JSON budget can change. Dashes
// following these five belong to the measured geometry and stay untouched.
inline bool update_travel(Object& state,const View& view,const ProbeProgress& incoming){
 if(!(view.scale>0)||!inside_leg(incoming))return false;
 auto found=state.find("preview");
 if(found==state.end())return false;
 auto* layers=std::get_if<Object>(&found->second.data);
 if(!layers)return false;
 auto numbers=[&](const char* name,std::size_t count)->Array*{
  auto it=layers->find(name);
  if(it==layers->end())return nullptr;
  auto* a=std::get_if<Array>(&it->second.data);
  if(!a||a->size()<count)return nullptr;
  for(std::size_t i=0;i<count;i++)if(!std::holds_alternative<double>((*a)[i].data))return nullptr;
  return a;
 };
 auto* tip=numbers("tip",2);
 auto* path=numbers("path",20);
 if(!tip||!path)return false;
 auto pixel=[&](const auto& v){return view({v[0],v[1],v[2]});};
 const auto a=pixel(incoming.position),b=pixel(incoming.destination);
 if(!std::isfinite(a.x)||!std::isfinite(a.y)||!std::isfinite(b.x)||!std::isfinite(b.y))return false;
 (*tip)[0]=a.x;(*tip)[1]=a.y;
 std::size_t i=0;
 travel_dashes(a,b,[&](double x,double y,double u,double v){
  for(double value:{x,y,u,v})(*path)[i++]=value;
 });
 return true;
}
struct Picture {
 Array edges,holes,hatch,faces,path,tip,contacts,sphere,heights,labels,cleared,misses;
 void line(Pixel p,Pixel q){
  if(edges.size()<(heights.empty()?256u:336u))edges.insert(edges.end(),{p.x,p.y,q.x,q.y});
 }
 void dash(Pixel a,Pixel b){
  if(path.empty())path.reserve(20);
  travel_dashes(a,b,[&](double x,double y,double u,double v){
   if(path.size()<48)path.insert(path.end(),{x,y,u,v});
  });
 }
 void quad(Pixel a,Pixel b,Pixel c,Pixel d){
  if(faces.size()>=432)return;
  faces.insert(faces.end(),{a.x,a.y,b.x,b.y,c.x,c.y,a.x,a.y,c.x,c.y,d.x,d.y});
 }
 void stripes(double left,double top,double right,double bottom){
  const double width=right-left,height=bottom-top;
  if(width<=0||height<=0)return;
  if(hatch.empty())hatch.reserve(4*std::min(32u,unsigned(std::ceil((width+height)/7))));
  for(double i=2;i<width+height&&hatch.size()<128;i+=7)
   hatch.insert(hatch.end(),{left+std::max(0.,i-height),top+std::min(i,height),
                             left+std::min(i,width),top+std::max(0.,i-width)});
 }
 JsonValue take(){
  Object result;
  auto layer=[&](const char* name,Array& items){if(!items.empty())result.emplace(name,std::move(items));};
  layer("edges",edges);layer("holes",holes);layer("faces",faces);layer("tip",tip);
  layer("contacts",contacts);layer("path",path);layer("sphere",sphere);layer("hatch",hatch);
  layer("heights",heights);
  layer("labels",labels);
  layer("cleared",cleared);layer("misses",misses);
  return result;
 }
};
constexpr double radians=3.14159265358979323846/180;
inline void arc(Picture& p,Pixel centre,double rx,double ry,double sweep=360){
 Pixel last{centre.x+rx,centre.y};
 for(unsigned i=1;i<=20;i++){
  const double a=i*sweep*radians/20;
  const Pixel point{centre.x+rx*std::cos(a),centre.y-ry*std::sin(a)};
  p.line(last,point);last=point;
 }
}
// Rack tools touch the same pad. Lay out completed slots separately so
// their markers never obscure each other. The common datum is the shortest
// measured projection. The height above it shows measured differences.
inline void rack(Picture& p,double first,double last,const ProbeProgress* state){
 if(!safe_integer(first)||!safe_integer(last)||first<1||last>999||last<first||last-first>=96)return;
 const auto slots=unsigned(last-first+1);
 const auto done=state?std::min<unsigned>(slots,state->contacts.size()/6):0u;
 const double pitch=108./slots,half=pitch*.36;
 double low=done?state->contacts[2]:0,high=low;
 for(unsigned i=1;i<done;i++){
  low=std::min(low,state->contacts[6*i+2]);high=std::max(high,state->contacts[6*i+2]);
 }
 p.line({6,91},{114,91});
 for(unsigned i=0;i<slots;i++){
  const double x=6+pitch*(i+.5);
  if(i>=done){
   p.line({x-half,89},{x+half,89});
   if(!state)p.line({x,60},{x,87});
   continue;
  }
  const double y=78-44*(state->contacts[6*i+2]-low)/std::max(1.,high-low);
  p.quad({x-half,y},{x+half,y},{x+half,90},{x-half,90});
  p.contacts.insert(p.contacts.end(),{x,y});
 }
}
// The reported point is the flat cutting end. Leave it hollow while
// travelling so the last observation cannot be mistaken for a live pose.
inline void end_mill(Picture& p,Pixel end,bool fresh){
 const double x=end.x,y=end.y;
 if(fresh){
  p.quad({x-6,y-30},{x+6,y-30},{x+6,y-20},{x-6,y-20});
  p.quad({x-3,y-20},{x+3,y-20},{x+3,y},{x-3,y});
  for(int j=0;j<3;j++)p.line({x-3,y-5*j},{x+3,y-5*j-5});
 }
 for(double sign:{-1.,1.}){
  p.line({x+sign*6,y-30},{x+sign*6,y-20});
  p.line({x+sign*3,y-20},{x+sign*3,y});
 }
 for(double h:{20.,30.})p.line({x-6,y-h},{x+6,y-h});
 p.line({x-3,y},{x+3,y});
}
inline JsonValue nominal(const probe::Descriptor& spec,const Object& draft){
 const auto prefix="p_"+std::string(spec.key)+"_";
 auto value=[&](const char* name,double fallback){
  const double v=number(field(draft,prefix+name),fallback);
  return std::isfinite(v)&&std::abs(v)<=10000?v:fallback;
 };
 Picture p;
 const auto shape=spec.preview;
 if(shape=="rack"){
  rack(p,value("rack_start",1),value("rack_end",6),nullptr);
  return p.take();
 }
 if(shape=="pattern"){
  const double n=spec.routine==probe::Routine::bolt_circle?value("bolts",6):2;
  const double pitch=value("pitch",24),hole=value("hole",9),first=value("first_angle",8);
  if(!safe_integer(n)||n<(spec.routine==probe::Routine::bolt_circle?3:2)||n>24||
     pitch<=0||hole<=0||hole>=pitch*std::sin(180*radians/n))return Object{};
  const double scale=(n>2?66.:84.)/(pitch+hole),radius=scale*pitch/2;
  const int sign=boolean(field(draft,prefix+"clockwise"))?-1:1;
  if(n>2)p.quad({25,15},{95,15},{95,85},{25,85});
  else p.quad({15,5},{105,5},{105,95},{15,95});
  for(int i=0;i<n;++i){
   const double a=(first+sign*i*360/n)*radians;
   Pixel pos{60+radius*std::cos(a),50-radius*std::sin(a)};
   if(n>2)p.labels.insert(p.labels.end(),{60+42*std::cos(a),50-42*std::sin(a)});
   p.holes.insert(p.holes.end(),{pos.x,pos.y,scale*hole/2,scale*hole/2});
   if(!i){p.dash({60,50},pos);arc(p,pos,scale*hole/2,scale*hole/2);}
  }
  if(n>2){
   // Reversing order leaves every hole in the same place. Mark direction
   // between the first two holes, inside the pitch circle.
   const double angle=(first+sign*180/n)*radians;
   const double x=std::cos(angle),y=-std::sin(angle),u=sign*y,v=-sign*x;
   const Pixel mid{60+.68*radius*x,50+.68*radius*y};
   p.line({mid.x-6*u,mid.y-6*v},{mid.x+5*u,mid.y+5*v});
   for(double side:{-3.,3.})p.line({mid.x+5*u,mid.y+5*v},{mid.x+side*x,mid.y+side*y});
  }
  arc(p,{60,50},std::min(40.,scale*value("ball",1)),std::min(40.,scale*value("ball",1)));
  return p.take();
 }
 const bool slot_x=spec.routine==probe::Routine::slot_centre&&value("across",0)==0;
 const double rotation=(slot_x?90:value("angle",0))*radians;
 const bool grid=shape=="grid"||shape=="plane";
 const double w=std::max(.01,grid?value("grid_x",32):
     shape=="slot"?value("line_span",20)+12:value("width",28));
 const double h=std::max(.01,grid?value("grid_y",24):shape=="slot"?
     (spec.routine==probe::Routine::slot_centre?value("slot",16):value("slot_size",12)):value("height",20));
 const bool outside=spec.routine==probe::Routine::outside_corner;
 const bool edge=spec.routine==probe::Routine::x_edge||spec.routine==probe::Routine::y_edge;
 const double scale=(outside||edge?26.:38.)/std::hypot(w,h);
 auto project=[&](double x,double y,double z=0){
  const double u=x*std::cos(rotation)-y*std::sin(rotation);
  const double v=x*std::sin(rotation)+y*std::cos(rotation);
  return Pixel{60+u-v,53+.46*(u+v)-z};
 };
 auto rect=[&](double z){
  const Pixel a=project(-w*scale,-h*scale,z),b=project(w*scale,-h*scale,z);
  const Pixel c=project(w*scale,h*scale,z),d=project(-w*scale,h*scale,z);
  p.quad(a,b,c,d);
  p.line(a,b);p.line(b,c);p.line(c,d);p.line(d,a);
 };
 const double correction=std::min(15.,value("plate",3)*2);
 if(spec.routine==probe::Routine::angled_corner){
  const double included=value("corner_angle",75)*radians;
  const auto vertex=project(0,0);
  const auto first=project(34,0),second=project(34*std::cos(included),34*std::sin(included));
  p.faces={vertex.x,vertex.y,first.x,first.y,second.x,second.y};
  for(const auto end:{first,second}){
   p.line(vertex,end);
   p.line(end,{end.x,end.y+10});
   p.line({vertex.x,vertex.y+10},{end.x,end.y+10});
   for(double fraction:{.25,.75}){
    p.contacts.insert(p.contacts.end(),{vertex.x+(end.x-vertex.x)*fraction,vertex.y+(end.y-vertex.y)*fraction});
   }
  }
  p.line(vertex,{vertex.x,vertex.y+10});
  const auto tip=project(8.5,-12);
  p.tip={tip.x,tip.y};p.dash(tip,project(8.5,0));
  return p.take();
 }else if(shape=="sphere"){
  p.sphere={60.,60.,27.};
 }else if(shape=="boss"||shape=="arc"||shape=="taper"||shape=="setter"||shape=="cutter"){
  const double sweep=shape=="arc"?value("sweep",130):360;
  arc(p,{60,48},33,15,sweep);
  if(shape!="arc"){
   const double r=shape=="taper"?42:33;
   arc(p,{60,72},r,r*.45);p.line({27,48},{60-r,72});p.line({93,48},{60+r,72});
  }
 }else if(shape=="step"){
  const double half=std::clamp(value("spacing",10)*1.6,8.,25.);
  const double rise=std::clamp(value("step_z",3)*3,-24.,24.);
  auto patch=[&](double x0,double x1,double z){
   auto a=project(x0,-10,z),b=project(x1,-10,z),c=project(x1,10,z),d=project(x0,10,z);
   p.quad(a,b,c,d);
   p.line(a,b);p.line(b,c);p.line(c,d);p.line(d,a);
  };
  patch(-half-8,0,0);
  patch(0,half+8,rise);
  p.quad(project(0,-10),project(0,10),project(0,10,rise),project(0,-10,rise));
  for(double y:{-10.,10.})p.line(project(0,y),project(0,y,rise));
  const auto left=project(-half,0),right=project(half,0,rise);
  p.contacts={left.x,left.y,right.x,right.y};
  p.tip={left.x,left.y-12};
  p.dash({left.x,left.y-12},left);
  return p.take();
 }else if(shape=="pocket"||shape=="slot"){
  // Leave the opening transparent. Only a pocket has end walls.
  const double a=w*scale*.78,b=h*scale*.78;
  auto lip=[&](Pixel start,Pixel end,Pixel outside,Pixel other){
   p.quad(start,end,outside,other);
   p.line(start,end);p.line(end,outside);p.line(outside,other);p.line(other,start);
   Pixel low{start.x,start.y+6},far{end.x,end.y+6};
   p.line(start,low);p.line(low,far);p.line(far,end);
  };
  for(double sign:{-1.,1.}){
   const double y=sign*b,outer_y=sign*(b+7);
   lip(project(-a,y),project(a,y),project(a,outer_y),project(-a,outer_y));
   if(shape=="pocket"){
    const double x=sign*a,outer_x=sign*(a+7);
    lip(project(x,-b),project(x,b),project(outer_x,b+7),project(outer_x,-b-7));
   }
  }
  p.tip={60.,53.};
  if(spec.routine==probe::Routine::inside_corner){
   const int side=int(value("side",0));
   p.dash({60,53},project(side&1?-a:a,0));
   p.dash({60,53},project(0,side&2?-b:b));
  }else if(shape=="slot")p.dash({60,53},project(0,slot_x?b:-b));
  else p.dash({60,53},project(-a,0));
  return p.take();
 }else{
  rect(0);
  if(shape=="bore"){
   const double radius=std::clamp(value("bore_size",20)*1.5,4.,34.);
   p.holes={60.,53.,radius,radius*.46};
   arc(p,{60,53},radius,radius*.46);
  }
  if(shape=="plate"){
   rect(correction);
   const double contact=53-correction-std::clamp(value("tip_correction",0)*2.,0.,5.);
   p.tip={60.,32.};
   p.dash({60,32},{60,contact});
   return p.take();
  }
  if(shape=="grid"||shape=="plane"){
   const int count=std::clamp(int(value("grid",5)),3,7);
   for(int i=0;i<count;i++)for(int j=0;j<count;j++){
    const auto q=project(w*scale*(2.*i/(count-1)-1),h*scale*(2.*j/(count-1)-1));
    p.contacts.insert(p.contacts.end(),{q.x,q.y});
   }
  }
 }
 const int side=int(value("side",0));
 const bool along_y=spec.routine==probe::Routine::y_edge;
 if(edge||outside){
  // X+ starts to the left of the low X face. Each outside-corner
  // pass approaches its own face, never diagonally through the stock.
  const double sx=side&1?-1.:1.,sy=side&(along_y?1:2)?-1.:1.;
  const double x=-sx*w*scale,y=-sy*h*scale;
  const double gap=std::clamp(value("gap",4)*2.5,6.,16.);
  const double px=outside?x+sx*std::clamp(value("step_x",10),0.,2*w)*scale:0;
  const double py=outside?y+sy*std::clamp(value("step_y",10),0.,2*h)*scale:0;
  const auto start=along_y?project(0,y-sy*gap):project(x-sx*gap,py);
  p.tip={start.x,start.y};
  p.dash(start,along_y?project(0,y):project(x,py));
  if(outside)p.dash(project(px,y-sy*gap),project(px,y));
 }else if(spec.routine==probe::Routine::edge_angle){
  const double half=std::min(w*scale*.9,value("line_span",20)*scale/2);
  const auto q=project(-half,-h*scale-8);
  p.tip={q.x,q.y};
  for(double x:{-half,half})p.dash(project(x,-h*scale-8),project(x,-h*scale));
 }else{
  if(spec.group=="setter")end_mill(p,{60,33},true);
  else p.tip={60.,33.};
  p.dash({60,33},{60,53});
 }
 return p.take();
}
}

namespace smoothie_control::detail::probe_preview {
// Draw a hollow outline at the last confirmed start while moving. The destination
// determines the dashed line, never the displayed position of the probe.
inline JsonValue observed(const probe::Descriptor& spec,const Object& draft,const ProbeProgress& state,View* cache=nullptr){
 using P=probe::Point;
 using R=probe::Routine;
 Picture p;
 const auto shape=spec.preview;
 const auto key="p_"+std::string(spec.key)+"_";
 const bool uncertainty=boolean(field(draft,key+"uncertainty"),true);
 const auto count=state.contacts.size()/6;
 const auto at=[&](std::size_t i){
  return P{state.contacts[i*6],state.contacts[i*6+1],state.contacts[i*6+2]};
 };
 const auto point=[](const std::vector<double>& data){return P{data[0],data[1],data[2]};};
 const bool fresh=state.position.size()==3;
 const bool target=state.destination.size()==3;
 const bool pending=!fresh&&target&&state.leg_start.size()==3;
 P lo{},hi{};
 if(count)lo=hi=at(0);
 else if(fresh)lo=hi=point(state.position);
 else if(target)lo=hi=point(state.destination);
 auto include=[&](P v){
  for(unsigned j=0;j<3;j++){lo[j]=std::min(lo[j],v[j]);hi[j]=std::max(hi[j],v[j]);}
 };
 for(unsigned i=0;i<count;i++)include(at(i));
 const double ball=std::clamp(number(field(draft,key+"ball"),1),0.,100.);
 // A short observed arc can fit comfortably while its inferred centre
 // lies many screens away. Frame only the measured interval and contacts.
 std::optional<P> arc_centre;
 double arc_start=0,arc_sweep=0,arc_radius=0;
 if(shape=="arc"&&count==3&&!rejected(state)){
  arc_centre=probe::radial_centre(count,at);
  if(arc_centre){
   const auto& c=*arc_centre;
   const auto theta=[&](P v){return std::atan2(v[1]-c[1],v[0]-c[0]);};
   const auto positive=[](double t){return t<0?t+360*radians:t;};
   arc_start=theta(at(0));
   arc_sweep=positive(theta(at(2))-arc_start);
   if(positive(theta(at(1))-arc_start)>arc_sweep)arc_sweep-=360*radians;
   arc_radius=std::hypot(at(0)[0]-c[0],at(0)[1]-c[1])-ball;
   if(!(arc_radius>0&&std::isfinite(arc_radius)))arc_centre.reset();
  }
 }
 auto arc_point=[&](unsigned i){
  const double t=arc_start+arc_sweep*i/20;
  const auto& c=*arc_centre;
  return P{c[0]+arc_radius*std::cos(t),c[1]+arc_radius*std::sin(t),c[2]};
 };
 if(arc_centre)for(unsigned i=0;i<=20;i++)include(arc_point(i));
 const double vertical=shape=="plate"?std::clamp(number(field(draft,key+"tip_correction")),0.,50.):0.;
 if(shape=="plate"&&count){
  auto base=at(0);
  base[2]-=vertical+std::clamp(number(field(draft,key+"plate"),3),0.,9999.);
  include(base);
 }
 const auto sample=[&](std::size_t i){
  return P{state.scan_samples[i],state.scan_samples[i+1],state.scan_samples[i+2]};
 };
 for(std::size_t i=0;i+3<state.scan_samples.size();i+=4)include(sample(i));
 std::optional<P> vertex;
 if(spec.routine==R::angled_corner&&count==4){
  vertex=probe::angled_vertex(at(0),at(1),at(2),at(3),std::clamp(number(field(draft,key+"ball"),1),0.,100.));
  if(vertex)include(*vertex);
 }
 if(fresh)include(point(state.position));
 if(target&&state.leg_start.size()==3)include(point(state.leg_start));
 if(target)include(point(state.destination));
 const auto scale=std::min(5.,std::min(104./std::max(1.,hi[0]-lo[0]+hi[1]-lo[1]),
     56./std::max(1.,.46*(hi[0]-lo[0]+hi[1]-lo[1])+hi[2]-lo[2])));
 View project;
 project.scale=scale;
 for(unsigned j=0;j<3;j++)project.centre[j]=(lo[j]+hi[j])/2;
 if(cache){
  cache->scale=0;
  if(spec.group!="setter"&&!state.verified&&inside_leg(state)&&
     !(uncertainty&&state.stage=="Search"&&changing_band(shape))){
   cache->centre=project.centre;
   cache->scale=scale;
  }
 }
 if(fresh){
  const auto q=project(point(state.position));
  if(spec.group=="setter")end_mill(p,q,true);
  else p.tip={q.x,q.y};
  if(target)p.dash(q,project(point(state.destination)));
 }else if(pending){
  const auto q=project(point(state.leg_start));
  p.dash(q,project(point(state.destination)));
  if(spec.group=="setter")end_mill(p,q,false);
  else{
  // No filled ruby until a fresh position arrives.
  const double x=q.x,y=q.y;
  for(double sign:{-1.,1.}){
   p.line({x+sign*4,y-30},{x+sign*4,y-18});
   p.line({x+sign*4,y-18},{x,y-16});
   p.line({x+sign*3,y},{x,y-3});
   p.line({x+sign*3,y},{x,y+3});
  }
  p.line({x-4,y-30},{x+4,y-30});
  p.line({x,y-16},{x,y-3});
  }
 }
 const bool bore=shape=="bore"||shape=="pattern";
 const bool radial=bore||shape=="sphere"||shape=="boss"||shape=="taper"||shape=="arc";
 if(uncertainty){
  if(!bore&&target&&(fresh||pending)&&state.stage=="Search"&&
     changing_band(shape)){
   // The current search interval is bounded by the most recent report
   // and the travel limit. Do not extrapolate a probable surface.
   const auto a=project(point(fresh?state.position:state.leg_start));
   const auto b=project(point(state.destination));
   const double dx=std::abs(a.x-b.x)<.01?26.:8.;
   p.stripes(std::max(0.,std::min(a.x,b.x)-dx),std::max(0.,std::min(a.y,b.y)-6),
             std::min(120.,std::max(a.x,b.x)+dx),std::min(100.,std::max(a.y,b.y)+6));
  }else if(bore||!count)p.stripes(0,0,120,100);
  else if(!state.verified){
   double x0=120,x1=0,y0=100,y1=0;
   for(unsigned i=0;i<count;i++){
    auto q=project(at(i));
    x0=std::min(x0,q.x);x1=std::max(x1,q.x);y0=std::min(y0,q.y);y1=std::max(y1,q.y);
   }
   const double pad=std::max(4.,40./count);
   p.stripes(std::max(0.,x0-pad),std::max(0.,y0-pad),std::min(120.,x1+pad),std::min(100.,y1+pad));
  }
 }
 if(rejected(state)){
  // Do not complete a shape from contacts the coordinator rejected. A
  // cancelled cycle may still have enough samples to fit a plausible bore.
  if(cache)cache->scale=0;
  p.path.clear();
  p.line({8,8},{18,18});p.line({8,18},{18,8});
  for(unsigned i=0;i<count;i++){
   const auto q=project(at(i));
   p.contacts.insert(p.contacts.end(),{q.x,q.y});
  }
  auto picture=p.take();
  std::get<Object>(picture.data)["rejected"]=true;
  return picture;
 }
 if(shape=="rack"){
  rack(p,number(field(draft,key+"rack_start"),1),number(field(draft,key+"rack_end"),6),&state);
  return p.take();
 }
 if(!count)return p.take();
 // Contact observations are immutable for this frame. Reserve only the
 // needed layer space before emitting points on the panel's small heap.
 p.contacts.reserve(2*count+state.scan_samples.size()/2);
 // Keep the search bracket visible during lift, overhang and descent.
 // Draw a clear endpoint at its measured depth, never on a fitted wall.
 for(std::size_t i=0;i+3<state.scan_samples.size();i+=4){
  const auto q=project(sample(i));
  auto& layer=state.scan_samples[i+3]==1?p.contacts:p.misses;
  layer.insert(layer.end(),{q.x,q.y});
 }
 if(shape=="pattern")p.holes.reserve(4*(count/4));
 if(shape=="grid"){
  // A 7 by 7 map has 42 horizontal and 42 vertical links. Scale the
  // dots against measured heights only. Retraction must not recolour them.
  p.edges.reserve(std::min<size_t>(336,8*count));
  double lower=at(0)[2],upper=lower;
  for(unsigned i=1;i<count;i++){
   lower=std::min(lower,at(i)[2]);upper=std::max(upper,at(i)[2]);
  }
  p.heights.reserve(count);
  for(unsigned i=0;i<count;i++)
   p.heights.emplace_back(upper==lower?.5:(at(i)[2]-lower)/(upper-lower));
 }
 if(!radial&&shape!="grid"&&shape!="plane"&&state.contacts[3]==0&&state.contacts[4]==0){
  p.faces.reserve(std::min<size_t>(432,12*count*(shape=="plate"?3:1)));
  p.edges.reserve(std::min<size_t>(256,16*count));
 }
 const auto routine=spec.routine;
 auto face=[&](unsigned i){
  P v=at(i);
  if(count>=2){
   if(routine==R::angled_corner&&count>=4&&i>=2)
    return probe::normal_offset(v,at(2),at(3),-ball);
   if(routine==R::rotated_rectangle&&i>=3){
    const auto a=at(0),b=at(1);
    // The end faces are perpendicular to the fitted long edge.
    const P perpendicular{b[1]-a[1],a[0]-b[0],0};
    return probe::normal_offset(v,P{},perpendicular,i==3?ball:-ball);
   }
   if(routine==R::rotated_rectangle||routine==R::angled_slot||
      (i<2&&(routine==R::angled_corner||routine==R::edge_angle))){
    const double sign=routine==R::angled_slot?-1:1;
    return probe::normal_offset(v,at(0),at(1),i==2?-sign*ball:sign*ball);
   }
  }
  for(unsigned j=0;j<3;j++)v[j]+=ball*state.contacts[6*i+3+j];
  return v;
 };
 auto outline=[&](P a,P b,P c,P d,bool solid){
  const auto u=project(a),v=project(b),w=project(c),t=project(d);
  if(solid)p.quad(u,v,w,t);
  p.line(u,v);p.line(v,w);p.line(w,t);p.line(t,u);
 };
 if(shape=="step"&&count==2){
  // The two heights are measured. The transition between them is not.
  // Mark the vertical difference at the second point, without inventing
  // a solid riser at an unknown coordinate.
  const auto a=face(0),b=face(1);
  const auto level=project({b[0],b[1],a[2]}),end=project(b);
  p.dash(project(a),level);
  if(std::abs(end.y-level.y)>.001){
   p.line(level,end);
   for(const auto q:{level,end})p.line({q.x-3,q.y},{q.x+3,q.y});
  }
 }
 // The first sample on a block locates its top. A pocket has only walls.
 const bool stock=routine==R::box_centre||routine==R::stock_envelope;
 const bool pocket=routine==R::pocket_centre;
 const bool closed=(stock&&count==5)||(pocket&&count==4);
 if(closed){
  const unsigned i=stock?1:0;
  const auto x=face(i)[0],xx=face(i+1)[0],y=face(i+2)[1],yy=face(i+3)[1];
  const auto z=face(0)[2];
  outline({x,y,z},{xx,y,z},{xx,yy,z},{x,yy,z},stock);
  if(stock){
   const auto depth=face(1)[2];
   for(double a:{x,xx})for(double b:{y,yy})p.line(project({a,b,z}),project({a,b,depth}));
  }
 }
 if((routine==R::outside_corner||routine==R::inside_corner)&&count==2){
  const auto a=face(0),b=face(1);
  const auto corner=project({a[0],b[1],a[2]});
  p.line(project(a),corner);p.line(corner,project(b));p.line(corner,{corner.x,corner.y+9});
 }
 if(count>=2&&(routine==R::edge_angle||routine==R::rotated_rectangle||
               routine==R::angled_slot||routine==R::angled_corner)){
  const auto a=face(0),b=face(1);
  p.line(project(a),project(b));
  if((routine==R::angled_slot||routine==R::rotated_rectangle)&&count>=3){
   const auto c=face(2);
   const P half{(b[0]-a[0])/2,(b[1]-a[1])/2,0};
   p.line(project({c[0]-half[0],c[1]-half[1],c[2]}),
          project({c[0]+half[0],c[1]+half[1],c[2]}));
  }
  if(routine==R::angled_corner&&count==4){
   p.line(project(face(2)),project(face(3)));
   if(vertex){
    const auto q=project(*vertex);
    p.line(project(a),q);p.line(q,project(face(2)));p.line(q,{q.x,q.y+9});
   }
  }
  if(routine==R::rotated_rectangle&&count==5){
   const auto dx=b[0]-a[0],dy=b[1]-a[1],length=std::hypot(dx,dy);
   if(length>.001){
    const auto u=dx/length,v=dy/length;
    auto corner=[&](unsigned end,unsigned side){
     const auto e=face(end),f=face(side);
     const double along=u*(e[0]-f[0])+v*(e[1]-f[1]);
     return P{f[0]+u*along,f[1]+v*along,f[2]};
    };
    outline(corner(3,0),corner(4,0),corner(4,2),corner(3,2),true);
   }
  }
 }
 if(shape=="plane"&&count==3){
  const auto a=at(0),b=at(1),c=at(2);
  outline(a,b,{b[0]+c[0]-a[0],b[1]+c[1]-a[1],b[2]+c[2]-a[2]},c,true);
 }
 for(unsigned i=0;i<count;i++){
  const auto q=project(at(i));
  p.contacts.insert(p.contacts.end(),{q.x,q.y});
  if(radial||closed||(shape=="plane"&&count==3))continue;
  if(shape=="setter"){
   arc(p,q,21,9);arc(p,{q.x,q.y+9},21,9);
   for(double x:{q.x-21,q.x+21})p.line({x,q.y},{x,q.y+9});
   continue;
  }
  const auto dx=state.contacts[6*i+3],dy=state.contacts[6*i+4];
  if(dx||dy){
   const double x=-(dx+dy)*9,y=(dx-dy)*4;
   const auto wall=shape=="cutter"?q:project(face(i));
   const Pixel a{wall.x-x,wall.y-y},b{wall.x+x,wall.y+y};
   p.quad(a,b,{b.x,b.y+8},{a.x,a.y+8});
   p.line(a,b);p.line(a,{a.x,a.y+8});
  }else if(shape=="step"){
   const auto c=project(face(i));
   const double r=count==2?std::clamp(std::abs(at(1)[0]-at(0)[0])*scale*.35,3.,14.):10.;
   const Pixel a{c.x-r,c.y},b{c.x,c.y-.46*r},d{c.x+r,c.y},e{c.x,c.y+.46*r};
   p.quad(a,b,d,e);p.line(a,b);p.line(b,d);p.line(d,e);p.line(e,a);
  }else if(shape=="grid"||shape=="plane"){
   const unsigned n=shape=="grid"?unsigned(std::clamp(number(field(draft,key+"grid"),5),3.,7.)):2;
   const auto col=i%n;
   if(col)p.line(q,project(at(i-1)));
   if(i>=n)p.line(q,project(at(shape=="grid"?i-2*col-1:i-n)));
  }else{
   const double top=q.y+vertical*scale;
   Pixel a{q.x-18,top},b{q.x,top-8},c{q.x+18,top},d{q.x,top+8};
   p.quad(a,b,c,d);p.line(a,b);p.line(b,c);p.line(c,d);p.line(d,a);
   if(shape=="plate"){
    const double h=std::clamp(number(field(draft,key+"plate"),3)*scale,1.,20.);
    p.quad(a,d,{d.x,d.y+h},{a.x,a.y+h});p.quad(d,c,{c.x,c.y+h},{d.x,d.y+h});
   }
  }
 }
 if(!radial)return p.take();
 if(shape=="arc"&&count>=3){
  if(arc_centre){
   auto last=project(arc_point(0));
   for(unsigned i=1;i<=20;i++){
    const auto next=project(arc_point(i));
    p.line(last,next);
    last=next;
   }
  }
  return p.take();
 }
 // A single hit supplies a tangent. Opposed chords constrain one axis.
 // Draw an entire section only after non-collinear readings establish it.
 // Each complete opening needs two filled ellipses independent of
 // display scale. A stroked ellipse would flatten into dozens of lines.
 Pixel first_section{};
 double first_radius=0;
 P pitch_centre{};
 const unsigned stride=routine==R::eccentricity||shape=="pattern"||shape=="taper"||shape=="sphere"?4:unsigned(count);
 for(unsigned base=0;base<count;base+=stride){
  if(shape=="sphere"&&base)break;
  const unsigned size=std::min(stride,unsigned(count)-base);
  const bool single=spec.routine==R::hole_centre;
  const bool paired=single||shape=="pattern"||routine==R::eccentricity;
  if(size<3||(paired&&size<4)){
   if(uncertainty&&(single||shape=="pattern")&&ball>0){
    // Clip only the current incomplete opening. Opposing X searches
    // traverse the first chord. The Y pass starts on that same chord.
    // Use the inscribed width of the projected ball, never a nominal bore.
    const double radius=ball*scale*std::sqrt(2.)*.46;
    auto sweep=[&](P start,P end){
     const auto u=project(start),v=project(end);
     p.cleared.insert(p.cleared.end(),{u.x,u.y,v.x,v.y,radius});
    };
    const auto a=at(base);
    sweep(a,size>=2?at(base+1):a);
    if(size==3){
     const auto c=at(base+2);
     if(c[0]<=a[0]&&c[0]>=at(base+1)[0])sweep({c[0],a[1],c[2]},c);
    }
   }
   if(size>=2){
    // A perpendicular bisector constrains the centre without assuming
    // either contact lies on the final diameter.
    const auto a=at(base),b=at(base+1);
    const double dx=b[0]-a[0],dy=b[1]-a[1],length=std::hypot(dx,dy);
    if(length>.001){
     const P mid{(a[0]+b[0])/2,(a[1]+b[1])/2,a[2]};
     const double half=14/(length*scale);
     p.dash(project({mid[0]-dy*half,mid[1]+dx*half,mid[2]}),
            project({mid[0]+dy*half,mid[1]-dx*half,mid[2]}));
    }
   }
   for(unsigned j=0;j<size;j++){
    const auto q=project(at(base+j));
    const auto offset=6*(base+j);
    const double x=(state.contacts[offset+3]+state.contacts[offset+4])*8;
    const double y=(state.contacts[offset+4]-state.contacts[offset+3])*3.68;
    p.line({q.x-x,q.y-y},{q.x+x,q.y+y});
   }
   continue;
  }
  P centre=at(base);
  const auto a=at(base),b=at(base+1),c=at(base+2);
  if(routine==R::circularity){
   const auto fitted=probe::radial_centre(size,at);
   if(!fitted)continue;
   centre=*fitted;
  }else if(single||shape=="pattern"||routine==R::eccentricity){
   centre[0]=single&&size>=6?(at(4)[0]+at(5)[0])/2:(a[0]+b[0])/2;
   centre[1]=(c[1]+at(base+3)[1])/2;
  }else{
   const double x=b[0]-a[0],y=b[1]-a[1],u=c[0]-a[0],v=c[1]-a[1];
   const double det=2*(x*v-y*u);
   if(std::abs(det)<1e-8)continue;
   centre[0]+=((x*x+y*y)*v-(u*u+v*v)*y)/det;
   centre[1]+=((u*u+v*v)*x-(x*x+y*y)*u)/det;
  }
  double r=0;
  for(unsigned j=0;j<size;j++){
   const auto hit=at(base+j);
   r+=std::hypot(hit[0]-centre[0],hit[1]-centre[1])/size;
  }
  const double radius=scale*std::sqrt(2.)*(r+(bore?ball:-ball));
  const auto q=project(centre);
  if(!(radius>0&&radius<=100))continue;
  if(shape=="sphere"&&size==4&&count==5&&state.verified){
   const auto sphere=probe::sphere_section(centre,std::hypot(a[0]-centre[0],a[1]-centre[1]),at(4));
   if(!sphere)continue;
   centre[2]=sphere->centre_z;
   const auto centre_pixel=project(centre);
   const double gauge=number(field(draft,key+"sphere"),18)/2;
   if(!(gauge>0&&sphere->radius>gauge))continue;
   const double drawn=std::clamp(scale*std::sqrt(2.)*gauge,1.,40.);
   p.sphere={centre_pixel.x,centre_pixel.y,drawn};
   arc(p,centre_pixel,drawn,drawn*.46,180);
  }else if(bore){
   p.holes.insert(p.holes.end(),{q.x,q.y,radius,radius*.46});
   if(shape=="pattern"){
    for(unsigned j=0;j<3;j++)pitch_centre[j]+=centre[j]/(count/4);
    if(!base)first_section=q;
    else if(routine!=R::bolt_circle)p.dash(first_section,q);
   }
  }else{
   arc(p,q,radius,radius*.46);
   if(shape=="taper"){
    if(!base){first_section=q;first_radius=radius;}
    else if(size==4&&state.verified)for(double sign:{-1.,1.})
     p.line({first_section.x+sign*first_radius,first_section.y},{q.x+sign*radius,q.y});
   }
   if(shape=="sphere"&&size==4){
    p.dash({q.x,q.y-radius},{q.x,q.y+radius});
    p.dash({q.x-radius,q.y},{q.x+radius,q.y});
   }
  }
 }
 if(routine==R::bolt_circle&&!state.verified&&count>=12){
  // Use only complete measured bores. No nominal pitch or future hole
  // positions enter this dashed estimate. Reserve space for live travel.
  const auto hole_centre=[&](std::size_t hole){
   const auto i=4*hole;
   return P{(at(i)[0]+at(i+1)[0])/2,(at(i+2)[1]+at(i+3)[1])/2,at(i)[2]};
  };
  const auto estimate=probe::radial_centre(count/4,hole_centre);
  if(estimate){
   const auto c=project(*estimate);
   const auto first=hole_centre(0);
   const auto r=std::hypot(first[0]-(*estimate)[0],first[1]-(*estimate)[1])*scale*std::sqrt(2.);
   const auto segments=(48-p.path.size())/4;
   if(segments>=5&&r>0&&r<=100){
    for(unsigned i=0;i<segments;i++){
     const double a=i*360*radians/segments,b=a+150*radians/segments;
     p.path.insert(p.path.end(),{c.x+r*std::cos(a),c.y-.46*r*std::sin(a),
                                 c.x+r*std::cos(b),c.y-.46*r*std::sin(b)});
    }
   }
  }
 }
 if(routine==R::bolt_circle&&state.verified&&count>=12&&count%4==0){
  double pitch=0;
  for(unsigned i=0;i<count;i+=4){
   const double x=(at(i)[0]+at(i+1)[0])/2;
   const double y=(at(i+2)[1]+at(i+3)[1])/2;
   pitch+=std::hypot(x-pitch_centre[0],y-pitch_centre[1])/(count/4);
  }
  const auto q=project(pitch_centre);
  const double radius=pitch*scale*std::sqrt(2.);
  if(radius>0&&radius<=100){
   arc(p,q,radius,radius*.46);
   p.dash(q,first_section);
  }
 }
 return p.take();
}
}
