#include "draw.hpp"
// Draw vocabulary evaluation (components-v0.1 sections 3 and 4).
// Authored items stay JSON; nothing here keeps a tree beyond the call.
namespace smoothie_control::detail {
FitMode parse_fit(const std::string& text){return text=="slice"?FitMode::slice:text=="stretch"?FitMode::stretch:text=="none"?FitMode::none:FitMode::meet;}
Affine view_transform(double width,double height,const std::optional<std::array<double,4>>& view_box,FitMode fit){
 Affine r;if(!view_box)return r;const double vx=(*view_box)[0],vy=(*view_box)[1],vw=(*view_box)[2],vh=(*view_box)[3];
 if(fit==FitMode::none){r.e=-vx;r.f=-vy;return r;}
 if(fit==FitMode::stretch){double sx=width/vw,sy=height/vh;r.a=sx;r.d=sy;r.e=-vx*sx;r.f=-vy*sy;r.sim=sx==sy;r.rot=0;r.s=sx;return r;}
 double kx=width/vw,ky=height/vh,s=fit==FitMode::slice?std::max(kx,ky):std::min(kx,ky);r.a=s;r.d=s;r.e=(width-vw*s)/2-vx*s;r.f=(height-vh*s)/2-vy*s;r.sim=true;r.rot=0;r.s=s;return r;}
namespace {
using Clips=std::vector<std::vector<Pt>>;
struct Frame {Affine T;Clips clips;double alpha=1;int depth=0;};
using Locals=std::map<std::string,double>;
bool fillable(const std::string& k){return k=="rect"||k=="rounded_rect"||k=="circle"||k=="ellipse"||k=="arc"||k=="ring"||k=="polygon"||k=="triangle"||k=="path";}
double sweep_of(double start,double end){double d=end-start;if(d>=360||d<=-360)return 360;if(d>=0)return d;return d-360*std::floor(d/360);}
std::vector<Pt> rect_outline(double x,double y,double w,double h,double r,double ls){
 if(r<=0)return {{x,y},{x+w,y},{x+w,y+h},{x,y+h}};
 double n=arc_segments(r*ls,90);
 std::vector<Pt> out;
 auto corner=[&](double cx,double cy,double from){for(const auto& p:arc_points(cx,cy,r,r,from,from+90,n))out.push_back(p);};
 corner(x+r,y+r,180);corner(x+w-r,y+r,270);corner(x+w-r,y+h-r,0);corner(x+r,y+h-r,90);return out;}
std::vector<Pt> drop_last(std::vector<Pt> v){if(!v.empty())v.pop_back();return v;}
std::vector<Pt> box_corners(double x0,double y0,double x1,double y1){return {{x0,y0},{x1,y0},{x1,y1},{x0,y1}};}
class Evaluator {
public:
 const DrawEnv& env;const Limits& limits;DrawEvalResult out;std::size_t max_out,max_ops,max_depth,max_repeat,max_points,max_segments;double ops=0;bool stopped=false;double triangulation_left;Locals base_locals;Affine view;
 explicit Evaluator(const DrawEnv& e):env(e),limits(*e.limits){
  max_out=limits.max_draw_primitives;max_ops=limits.max_draw_operations;max_depth=limits.max_group_depth;max_repeat=limits.max_repeat_count;max_points=limits.max_flattened_points;max_segments=limits.max_path_segments;triangulation_left=double(max_ops);
  view=view_transform(env.width,env.height,env.view_box,env.fit);
  // Text uses the host font in pixels, even with a logical view box.
  base_locals["canvas_width"]=env.width;
  base_locals["canvas_height"]=env.height;
  base_locals["w"]=env.view_box?(*env.view_box)[2]:env.width;base_locals["h"]=env.view_box?(*env.view_box)[3]:env.height;if(env.locals)for(const auto& kv:*env.locals)base_locals[kv.first]=kv.second;}
 void diag(const std::string& code,const std::string& message,const std::string& path){if(out.diagnostics.size()<16){ScError e=sc_error(code,message);e.path=env.node_id+"."+path;out.diagnostics.push_back(std::move(e));}}
 void stop(const std::string& message,const std::string& path){if(!stopped)diag("limit_exceeded",message,path);stopped=true;}
 bool charge(double n,const std::string& path){ops+=n;if(ops>double(max_ops)){stop("Draw operation budget exceeded",path);return false;}return true;}
 // Repeated coordinates share the same immutable authored strings for
 // this evaluation. Cache only the parse, never the loop-dependent value.
 struct ParsedField {const std::string* source=nullptr;std::shared_ptr<const BindingExpression> expression;};
 std::array<ParsedField,8> recent{};
 unsigned cursor=0;
 BoundValue run(const std::string& text,const Locals& locals,const std::string& path){
  if(!charge(1,path)){BoundValue b;b.reason=sc_error("limit_exceeded","Draw operation budget exceeded");return b;}
  EvalContext ctx;ctx.theme=env.theme;ctx.locals=&locals;ctx.component=env.component_state;
  for(const auto& item:recent)if(item.source==&text)
   return evaluate_binding(*item.expression,*env.snapshot,limits,ctx);
  auto parsed=env.parse(text.substr(1));if(!parsed.ok){BoundValue b;b.reason=parsed.error;return b;}
  recent[cursor++%recent.size()]={&text,parsed.value};
  return evaluate_binding(*parsed.value,*env.snapshot,limits,ctx);}
 void emit(DrawPrimitive p,const std::string& path){if(stopped)return;if(out.primitives.size()>=max_out){stop("Draw primitive budget exceeded",path);return;}out.primitives.push_back(std::move(p));}
 static Pt sp(const Pt& p){return Pt{snap(p.x),snap(p.y)};}
 static bool inside_all(const Clips& clips,const std::vector<Pt>& points){for(const auto& c:clips)for(const auto& p:points)if(!inside_convex(p,c))return false;return true;}
 void fill_poly(const Frame& frame,const std::vector<Pt>& poly,const std::string& color,const std::string& path){
  if(poly.size()<3||stopped)return;
  auto result=triangulate(poly,triangulation_left);
  if(!result.ok)diag("limit_exceeded","Polygon could not be fully triangulated (self-intersecting or too complex)",path);
  for(const auto& tri:result.triangles){std::vector<Pt> pieces(tri.begin(),tri.end());for(const auto& clip:frame.clips){pieces=clip_polygon(pieces,clip);if(pieces.size()<3)break;}if(pieces.size()<3)continue;
   for(std::size_t i=1;i+1<pieces.size();i++){Pt a=sp(pieces[0]),b=sp(pieces[i]),c=sp(pieces[i+1]);if((b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x)==0)continue;DrawPrimitive p;p.kind=DrawPrimitive::Kind::triangle;p.points={a,b,c};p.color=color;emit(std::move(p),path);}}}
 void fill_circle(const Frame& frame,const Pt& c,double r,const std::string& color,const std::string& path){
  if(r<=0)return;
  if(frame.clips.empty()||inside_all(frame.clips,box_corners(c.x-r,c.y-r,c.x+r,c.y+r))){DrawPrimitive p;p.kind=DrawPrimitive::Kind::circle;p.x=snap(c.x);p.y=snap(c.y);p.radius=snap(r);p.color=color;emit(std::move(p),path);}
  else fill_poly(frame,drop_last(arc_points(c.x,c.y,r,r,0,360,circle_segments(r))),color,path);}
 std::vector<std::vector<Pt>> clip_polyline(const Frame& frame,const std::vector<Pt>& points){
  std::vector<std::vector<Pt>> runs{points};
  for(const auto& clip:frame.clips){std::vector<std::vector<Pt>> next;for(const auto& run_points:runs){std::vector<Pt> current;bool has=false;
   for(std::size_t i=0;i+1<run_points.size();i++){auto seg=clip_segment(run_points[i],run_points[i+1],clip);
    if(!seg){if(has)next.push_back(current);current.clear();has=false;continue;}
    if(has&&current.back().x==seg->first.x&&current.back().y==seg->first.y)current.push_back(seg->second);
    else{if(has)next.push_back(current);current={seg->first,seg->second};has=true;}}
   if(has)next.push_back(current);}runs=std::move(next);}
  return runs;}
 void stroke_line(const Frame& frame,const std::vector<Pt>& points,bool closed,const std::string& color,double width,const std::optional<std::array<double,2>>& dash,const std::string& cap,const std::string& join,const std::string& path){
  if(width<=0||points.size()<2||stopped)return;
  double wd=snap(width);
  // A plain map edge needs no dash expansion, caps or clipping. Avoid
  // allocating intermediate polylines for every pair of grid neighbours.
  if(!closed&&!dash&&cap=="butt"&&frame.clips.empty()&&points.size()==2){
   DrawPrimitive p;p.kind=DrawPrimitive::Kind::line;p.color=color;p.width=wd;
   p.points={sp(points[0]),sp(points[1])};
   emit(std::move(p),path);return;
  }
  std::vector<Pt> base=points;if(closed)base.push_back(points[0]);std::vector<std::vector<Pt>> pieces;
  if(dash){double room=double(max_out)-double(out.primitives.size());auto d=dash_polyline(base,(*dash)[0],(*dash)[1],std::size_t(room<0?0:room));if(!d){stop("Dash pattern produces too many pieces",path);return;}pieces=std::move(*d);}else pieces.push_back(base);
  for(const auto& piece:pieces){if(piece.size()<2)continue;std::vector<Pt> pts=piece;
   if(cap=="square"&&!(closed&&!dash)){Pt a=pts[0],b=pts[1],y=pts[pts.size()-1],z=pts[pts.size()-2];auto ext=[&](const Pt& p,const Pt& q){double dx=p.x-q.x,dy=p.y-q.y,len=std::sqrt(dx*dx+dy*dy);return len==0?p:Pt{p.x+dx/len*width/2,p.y+dy/len*width/2};};
    std::vector<Pt> next;next.push_back(ext(a,b));for(std::size_t i=1;i+1<pts.size();i++)next.push_back(pts[i]);next.push_back(ext(y,z));pts=std::move(next);}
   bool whole=closed&&!dash&&frame.clips.empty()&&points.size()>=3;
   std::vector<std::vector<Pt>> runs=whole?std::vector<std::vector<Pt>>{points}:clip_polyline(frame,pts);
   for(const auto& r:runs){if(r.size()<2)continue;std::vector<Pt> sp_points;for(const auto& p:r)sp_points.push_back(sp(p));DrawPrimitive p;p.color=color;p.width=wd;p.points=std::move(sp_points);
    if(whole){p.kind=DrawPrimitive::Kind::polyline;p.closed=true;}else p.kind=r.size()==2?DrawPrimitive::Kind::line:DrawPrimitive::Kind::polyline;emit(std::move(p),path);}
   if(cap=="round"&&!(closed&&!dash)){fill_circle(frame,pts[0],width/2,color,path);fill_circle(frame,pts[pts.size()-1],width/2,color,path);}
   if(join=="round"&&pts.size()>2&&pts.size()<=64)for(std::size_t i=1;i+1<pts.size();i++)fill_circle(frame,pts[i],width/2,color,path);}}

 // ---- leaf ----
 struct Leaf {
  Evaluator& ev;const Object& item;const Frame& frame;const Locals& locals;const std::string& path;bool failed=false;
  void fail(const std::string& message,const std::string& code="invalid_content"){failed=true;ev.diag(code,message,path);}
  void unknown_field(const std::string& key,const ScError& reason){failed=true;ev.out.unknown=true;ev.diag("unknown_value",key+": "+reason.message,path);}
  // Returns false when the value is unknown (diagnosed). `out` stays null for non-expression raw values pointing into the item.
  bool value_of(const std::string& key,const JsonValue* raw,JsonValue& holder,const JsonValue*& result){
   if(auto s=std::get_if<std::string>(&raw->data))if(!s->empty()&&(*s)[0]=='='){auto r=ev.run(*s,locals,path);if(!r.known){unknown_field(key,r.reason);return false;}holder=r.value;result=&holder;return true;}
   result=raw;return true;}
  std::optional<double> num(const std::string& key,std::optional<double> fallback=std::nullopt,bool nonneg=false){
   auto raw=field(item,key);if(!raw)return fallback;JsonValue holder;const JsonValue* v=nullptr;if(!value_of(key,raw,holder,v))return std::nullopt;
   auto n=std::get_if<double>(&v->data);if(!n||!std::isfinite(*n)||std::fabs(*n)>16777216||(nonneg&&*n<0)){fail(key+" must be a"+(nonneg?" non-negative":"")+" bounded number");return std::nullopt;}return *n;}
  std::optional<std::string> text(const std::string& key){
   auto raw=field(item,key);if(!raw)return std::nullopt;JsonValue holder;const JsonValue* v=nullptr;if(!value_of(key,raw,holder,v))return std::nullopt;
   auto t=scalar_text_opt(*v);if(!t){fail(key+" must be text");return std::nullopt;}return t;}
  std::optional<std::string> colour(const std::string& key){
   auto raw=field(item,key);if(!raw)return std::nullopt;std::string t;
   auto rs=std::get_if<std::string>(&raw->data);
   if(rs&&!rs->empty()&&(*rs)[0]=='='){JsonValue holder;const JsonValue* v=nullptr;if(!value_of(key,raw,holder,v))return std::nullopt;auto vs=std::get_if<std::string>(&v->data);if(!vs){fail(key+" must produce a color");return std::nullopt;}t=*vs;}
   else if(rs)t=*rs;else{fail(key+" must be a color");return std::nullopt;}
   if(t=="none")return std::string("none");
   if(t=="current")return ev.env.foreground;
   if(t.rfind("part:",0)==0){auto c=part_color(ev.env.component,*ev.env.theme,t);if(!c){fail("Unknown part color "+t);return std::nullopt;}return c;}
   return resolve_color(*ev.env.theme,t);}
  std::optional<std::vector<Pt>> point_list(std::size_t minimum){
   auto raw=field(item,"points");auto list=raw?array(*raw):nullptr;if(!list||list->size()<minimum){fail("points are missing");return std::nullopt;}
   std::vector<Pt> pts;pts.reserve(std::min(list->size(),ev.max_points));for(const auto& p:*list){auto po=object(p);const JsonValue* rx=po?field(*po,"x"):nullptr;const JsonValue* ry=po?field(*po,"y"):nullptr;
    if(!rx||!ry){fail("point coordinates must be numbers");return std::nullopt;}
    JsonValue h1,h2;const JsonValue *px=nullptr,*py=nullptr;if(!value_of("points.x",rx,h1,px))return std::nullopt;if(!value_of("points.y",ry,h2,py))return std::nullopt;
    auto nx=std::get_if<double>(&px->data);auto ny=std::get_if<double>(&py->data);if(!nx||!ny||!std::isfinite(*nx)||!std::isfinite(*ny)){fail("point coordinates must be numbers");return std::nullopt;}pts.push_back(Pt{*nx,*ny});}
   return pts;}
 };
 void leaf(const Object& item,const std::string& kind,const Frame& frame,const Locals& locals,const std::string& path){
  Leaf L{*this,item,frame,locals,path};
  if(!charge(1,path))return;
  auto opacity=L.num("opacity",1.0);double alpha=frame.alpha*opacity.value_or(1),a=alpha<0?0:alpha>1?1:alpha;
  std::optional<double> sw;
  if(kind=="line"||kind=="polyline"){auto inner=L.num("width",1.0,true);sw=L.num("stroke_width",inner,true);}else sw=L.num("stroke_width",1.0,true);
  auto fill=L.colour("fill"),stroke=L.colour("stroke");auto legacy=L.colour("color");
  if(kind=="line"||kind=="polyline"){if(!stroke)stroke=legacy;fill.reset();}
  else if(fillable(kind)){if(!fill&&legacy)fill=legacy;if(!fill&&!stroke)fill=env.foreground;}
  else if(kind=="text"){if(!fill)fill=legacy?legacy:std::optional<std::string>(env.foreground);}
  if(fill&&*fill=="none")fill.reset();
  if(stroke&&*stroke=="none")stroke.reset();
  std::optional<std::string> fill_color,stroke_color;if(fill)fill_color=with_alpha(*fill,a);if(stroke)stroke_color=with_alpha(*stroke,a);
  const double ls=length_scale(frame.T);const Affine& T=frame.T;auto tp=[&](const Pt& p){return apply(T,p);};
  std::optional<std::array<double,2>> dash;
  if(auto dr=field(item,"dash")){if(auto dl=array(*dr)){if(dl->size()==2){JsonValue h1,h2;const JsonValue *von=nullptr,*voff=nullptr;bool ok1=L.value_of("dash",&(*dl)[0],h1,von);bool ok2=L.value_of("dash",&(*dl)[1],h2,voff);
   auto on=ok1?std::get_if<double>(&von->data):nullptr;auto off=ok2?std::get_if<double>(&voff->data):nullptr;
   if(on&&off&&*on>0&&*off>=0)dash=std::array<double,2>{*on*ls,*off*ls};else if(ok1&&ok2)L.fail("dash needs [on > 0, off >= 0]");}}}
  std::string cap="butt",join="miter";if(auto c=field(item,"cap"))if(auto s=std::get_if<std::string>(&c->data))cap=*s;if(auto j=field(item,"join"))if(auto s=std::get_if<std::string>(&j->data))join=*s;
  const double sw_dev=sw.value_or(1)*ls;
  auto device_outline=[&](const std::vector<Pt>& local){std::vector<Pt> r;r.reserve(local.size());for(const auto& p:local)r.push_back(tp(p));return r;};
  auto stroke_shape=[&](const std::vector<Pt>& local,bool closed){if(stroke_color&&sw)stroke_line(frame,device_outline(local),closed,*stroke_color,sw_dev,dash,cap,join,path);};
  auto fill_shape=[&](const std::vector<Pt>& local){if(fill_color)fill_poly(frame,device_outline(local),*fill_color,path);};
  if(kind=="rect"||kind=="rounded_rect"){
   auto x=L.num("x"),y=L.num("y"),w=L.num("width",std::nullopt,true),h=L.num("height",std::nullopt,true);std::optional<double> radius=kind=="rounded_rect"?L.num("radius",0.0,true):std::optional<double>(0.0);
   if(L.failed||!x||!y||!w||!h||!radius)return;
   double r=std::min(*radius,std::min(*w/2,*h/2));auto local=rect_outline(*x,*y,*w,*h,r,ls);
   if(fill_color){Pt c0=tp({*x,*y}),c1=tp({*x+*w,*y+*h});double x0=std::min(c0.x,c1.x),x1=std::max(c0.x,c1.x),y0=std::min(c0.y,c1.y),y1=std::max(c0.y,c1.y);
    if(axis_aligned(T)&&(r==0||T.sim)&&inside_all(frame.clips,box_corners(x0,y0,x1,y1))){double sx0=snap(x0),sy0=snap(y0),sw2=snap(x1)-sx0,sh2=snap(y1)-sy0;DrawPrimitive p;p.x=sx0;p.y=sy0;p.width=sw2;p.height=sh2;p.color=*fill_color;
     if(r==0)p.kind=DrawPrimitive::Kind::rect;else{p.kind=DrawPrimitive::Kind::rounded_rect;p.radius=snap(r*T.s);}emit(std::move(p),path);}
    else fill_shape(local);}
   stroke_shape(local,true);return;}
  if(kind=="circle"){
   auto x=L.num("x"),y=L.num("y"),r=L.num("radius",std::nullopt,true);if(L.failed||!x||!y||!r)return;Pt c=tp({*x,*y});double rd=*r*ls;
   if(fill_color){if(T.sim)fill_circle(frame,c,rd,*fill_color,path);else fill_shape(drop_last(arc_points(*x,*y,*r,*r,0,360,circle_segments(rd))));}
   if(stroke_color&&sw){if(!dash&&T.sim&&inside_all(frame.clips,box_corners(c.x-rd-sw_dev,c.y-rd-sw_dev,c.x+rd+sw_dev,c.y+rd+sw_dev))){double outer=rd+sw_dev/2;DrawPrimitive p;p.kind=DrawPrimitive::Kind::ring;p.x=snap(c.x);p.y=snap(c.y);p.radius=snap(outer);p.thickness=snap(std::min(sw_dev,outer));p.color=*stroke_color;emit(std::move(p),path);}
    else stroke_shape(drop_last(arc_points(*x,*y,*r,*r,0,360,circle_segments(rd))),true);}
   return;}
  if(kind=="ellipse"){
   auto x=L.num("x"),y=L.num("y"),rx=L.num("rx",std::nullopt,true),ry=L.num("ry",std::nullopt,true);if(L.failed||!x||!y||!rx||!ry)return;Pt c=tp({*x,*y});
   auto poly=drop_last(arc_points(*x,*y,*rx,*ry,0,360,circle_segments(std::max(*rx,*ry)*ls)));
   if(fill_color){if(axis_aligned(T)){bool straight=T.b==0&&T.c==0;double rdx=straight?*rx*std::fabs(T.a):*ry*std::fabs(T.c),rdy=straight?*ry*std::fabs(T.d):*rx*std::fabs(T.b);
     if(inside_all(frame.clips,box_corners(c.x-rdx,c.y-rdy,c.x+rdx,c.y+rdy))){DrawPrimitive p;p.kind=DrawPrimitive::Kind::ellipse;p.x=snap(c.x);p.y=snap(c.y);p.rx=snap(rdx);p.ry=snap(rdy);p.color=*fill_color;emit(std::move(p),path);}else fill_shape(poly);}
    else fill_shape(poly);}
   stroke_shape(poly,true);return;}
  if(kind=="arc"){
   auto x=L.num("x"),y=L.num("y"),r=L.num("radius",std::nullopt,true),s=L.num("start_angle"),e=L.num("end_angle");if(L.failed||!x||!y||!r||!s||!e)return;
   double sweep=sweep_of(*s,*e);Pt c=tp({*x,*y});double rd=*r*ls,start_dev=*s+T.rot;
   if(fill_color){if(T.sim&&inside_all(frame.clips,box_corners(c.x-rd,c.y-rd,c.x+rd,c.y+rd))){DrawPrimitive p;p.kind=DrawPrimitive::Kind::arc;p.x=snap(c.x);p.y=snap(c.y);p.radius=snap(rd);p.color=*fill_color;p.start_angle=snap(start_dev);p.end_angle=snap(start_dev+sweep);emit(std::move(p),path);}
    else{std::vector<Pt> shape{{*x,*y}};for(const auto& q:arc_points(*x,*y,*r,*r,*s,*s+sweep,arc_segments(rd,sweep)))shape.push_back(q);fill_shape(shape);}}
   if(stroke_color&&sw){if(!dash&&T.sim&&inside_all(frame.clips,box_corners(c.x-rd-sw_dev,c.y-rd-sw_dev,c.x+rd+sw_dev,c.y+rd+sw_dev))){double outer=rd+sw_dev/2;DrawPrimitive p;p.kind=DrawPrimitive::Kind::ring;p.x=snap(c.x);p.y=snap(c.y);p.radius=snap(outer);p.thickness=snap(std::min(sw_dev,outer));p.color=*stroke_color;p.has_angles=true;p.start_angle=snap(start_dev);p.end_angle=snap(start_dev+sweep);emit(std::move(p),path);}
    else stroke_shape(arc_points(*x,*y,*r,*r,*s,*s+sweep,arc_segments(rd,sweep)),false);}
   return;}
  if(kind=="ring"){
   auto x=L.num("x"),y=L.num("y"),r=L.num("radius",std::nullopt,true),th=L.num("thickness",std::nullopt,true),s=L.num("start_angle",0.0),e=L.num("end_angle",360.0);if(L.failed||!x||!y||!r||!th||!s||!e)return;
   double sweep=sweep_of(*s,*e);Pt c=tp({*x,*y});double rd=*r*ls,t=std::min(*th,*r),n=arc_segments(rd,sweep);auto outer=arc_points(*x,*y,*r,*r,*s,*s+sweep,n),inner=arc_points(*x,*y,*r-t,*r-t,*s,*s+sweep,n);
   if(fill_color){if(T.sim&&inside_all(frame.clips,box_corners(c.x-rd,c.y-rd,c.x+rd,c.y+rd))){DrawPrimitive p;p.kind=DrawPrimitive::Kind::ring;p.x=snap(c.x);p.y=snap(c.y);p.radius=snap(rd);p.thickness=snap(t*ls);p.color=*fill_color;p.has_angles=true;p.start_angle=snap(*s+T.rot);p.end_angle=snap(*s+T.rot+sweep);emit(std::move(p),path);}
    else for(double i=0;i<n;i++){std::size_t k=std::size_t(i);fill_shape({outer[k],outer[k+1],inner[k+1],inner[k]});}}
   if(stroke_color){if(sweep>=360){stroke_shape(drop_last(outer),true);if(*r-t>0)stroke_shape(drop_last(inner),true);}else{std::vector<Pt> loop=outer;std::reverse(inner.begin(),inner.end());for(const auto& q:inner)loop.push_back(q);stroke_shape(loop,true);}}
   return;}
  if(kind=="line"||kind=="polyline"){auto pts=L.point_list(2);if(L.failed||!pts)return;if(pts->size()>max_points){L.fail("Too many points");return;}stroke_shape(*pts,false);return;}
  if(kind=="polygon"||kind=="triangle"){auto pts=L.point_list(3);if(L.failed||!pts)return;if(kind=="triangle"&&pts->size()!=3){L.fail("triangle needs exactly 3 points");return;}if(pts->size()>max_points){L.fail("Too many points");return;}fill_shape(*pts);stroke_shape(*pts,true);return;}
  if(kind=="path"){
   auto d=L.text("d");if(L.failed||!d)return;auto flat=flatten_path(*d,max_segments,max_points);if(!flat.ok){L.fail("Path data: "+flat.message+" (offset "+std::to_string(flat.offset)+")",flat.code);return;}
   for(const auto& sub:flat.subpaths){if(!charge(double(sub.points.size()),path))return;if(fill_color&&sub.points.size()>=3)fill_shape(sub.points);stroke_shape(sub.points,sub.closed);}return;}
  if(kind=="text"){
   auto x=L.num("x");auto y=L.num("y");auto t=L.text("text");if(L.failed||!x||!y||!t)return;Pt p=tp({*x,*y});for(const auto& c:frame.clips)if(!inside_convex(p,c))return;
   DrawPrimitive d;d.kind=DrawPrimitive::Kind::text;d.x=snap(p.x);d.y=snap(p.y);d.text=*t;d.color=with_alpha(fill?*fill:env.foreground,a);
   if(auto r=field(item,"text_role"))if(auto s=std::get_if<std::string>(&r->data))d.text_role=*s;
   if(auto an=field(item,"anchor"))if(auto s=std::get_if<std::string>(&an->data))if(*s=="start"||*s=="middle"||*s=="end")d.anchor=*s;
   if(auto bl=field(item,"baseline"))if(auto s=std::get_if<std::string>(&bl->data))if(*s=="top"||*s=="middle"||*s=="bottom"||*s=="alphabetic")d.baseline=*s;
   emit(std::move(d),path);return;}
  if(kind=="image"){
   auto x=L.num("x"),y=L.num("y"),w=L.num("width",std::nullopt,true),h=L.num("height",std::nullopt,true);auto asset=field(item,"asset");auto as=asset?std::get_if<std::string>(&asset->data):nullptr;if(L.failed||!x||!y||!w||!h||!as)return;
   Box box=bounds_of({tp({*x,*y}),tp({*x+*w,*y}),tp({*x+*w,*y+*h}),tp({*x,*y+*h})});
   for(const auto& clip:frame.clips){Box cb=bounds_of(clip);if(box.x1<cb.x0||box.x0>cb.x1||box.y1<cb.y0||box.y0>cb.y1)return;}
   DrawPrimitive d;d.kind=DrawPrimitive::Kind::image;d.x=snap(box.x0);d.y=snap(box.y0);d.width=snap(box.x1)-snap(box.x0);d.height=snap(box.y1)-snap(box.y0);d.asset=*as;emit(std::move(d),path);return;}
  if(kind=="gradient_rect"){
   auto x=L.num("x"),y=L.num("y"),w=L.num("width",std::nullopt,true),h=L.num("height",std::nullopt,true);auto from=L.colour("from"),to=L.colour("to");if(L.failed||!x||!y||!w||!h||!from||!to)return;
   auto dir=field(item,"direction");auto ds=dir?std::get_if<std::string>(&dir->data):nullptr;bool vertical=ds&&*ds=="vertical";Pt c0=tp({*x,*y}),c1=tp({*x+*w,*y+*h});std::string f=with_alpha(*from,a),t=with_alpha(*to,a);
   if(T.b==0&&T.c==0&&T.a>0&&T.d>0&&inside_all(frame.clips,box_corners(c0.x,c0.y,c1.x,c1.y))){DrawPrimitive d;d.kind=DrawPrimitive::Kind::gradient_rect;d.x=snap(c0.x);d.y=snap(c0.y);d.width=snap(c1.x)-snap(c0.x);d.height=snap(c1.y)-snap(c0.y);d.from=f;d.to=t;d.direction=vertical?"vertical":"horizontal";emit(std::move(d),path);return;}
   auto pf=parse_hex(f),pt=parse_hex(t);const int K=16;
   for(int k=0;k<K;k++){double u0=double(k)/K,u1=double(k+1)/K;std::string color=pf&&pt?format_hex(mix_rgba(*pf,*pt,(double(k)+0.5)/K)):f;
    std::vector<Pt> quad=vertical?std::vector<Pt>{{*x,*y+*h*u0},{*x+*w,*y+*h*u0},{*x+*w,*y+*h*u1},{*x,*y+*h*u1}}:std::vector<Pt>{{*x+*w*u0,*y},{*x+*w*u1,*y},{*x+*w*u1,*y+*h},{*x+*w*u0,*y+*h}};
    std::vector<Pt> device;for(const auto& q:quad)device.push_back(tp(q));fill_poly(frame,device,color,path);}
   return;}
 }
 // ---- walk ----
 void walk(const Array& list,const Frame& frame,const Locals& locals,const std::string& path){
  for(std::size_t index=0;index<list.size()&&!stopped;index++){
   auto item_obj=object(list[index]);const Object& item=*item_obj;std::string here=path+"["+std::to_string(index)+"]";if(!charge(1,here))return;
   if(auto guard=field(item,"if")){std::optional<bool> truth;
    if(auto b=std::get_if<bool>(&guard->data))truth=*b;else if(auto n=std::get_if<double>(&guard->data))truth=*n!=0;
    else if(auto s=std::get_if<std::string>(&guard->data)){if(!s->empty()&&(*s)[0]=='='){auto r=run(*s,locals,here);if(!r.known){out.unknown=true;diag("unknown_value","if: "+r.reason.message,here);continue;}if(auto rb=std::get_if<bool>(&r.value.data))truth=*rb;else if(auto rn=std::get_if<double>(&r.value.data))truth=*rn!=0;}}
    if(!truth){diag("invalid_content","if must be a boolean or number",here);continue;}if(!*truth)continue;}
   std::string kind=string(field(item,"kind"));
   if(kind=="repeat"){auto raw=field(item,"count");std::optional<double> count;
    if(raw){if(auto n=std::get_if<double>(&raw->data))count=*n;else if(auto s=std::get_if<std::string>(&raw->data))if(!s->empty()&&(*s)[0]=='='){auto r=run(*s,locals,here);if(!r.known){out.unknown=true;diag("unknown_value","count: "+r.reason.message,here);continue;}if(auto rn=std::get_if<double>(&r.value.data))count=*rn;}}
    if(!count||!(std::isfinite(*count)&&std::floor(*count)==*count)||*count<0||*count>double(max_repeat)){diag(count&&*count>double(max_repeat)?"limit_exceeded":"invalid_content","repeat count must be an integer within the repeat budget",here);continue;}
    std::string variable="i";if(auto v=field(item,"var"))if(auto s=std::get_if<std::string>(&v->data))variable=*s;
    auto items=field(item,"items");const Array* body=items?array(*items):nullptr;if(!body)continue;
    if(*count==0)continue;
    Locals next=locals;
    auto& counter=next[variable];
    auto& total=next["n"];
    const auto body_path=here+".items";
    for(double i=0;i<*count&&!stopped;i++){
     counter=i;total=*count;
     walk(*body,frame,next,body_path);
    }
    continue;}
   if(kind=="group"){
    if(frame.depth+1>int(max_depth)){diag("limit_exceeded","Group nesting budget exceeded",here);continue;}
    Object empty;const Object* tr=&empty;if(auto t=field(item,"transform"))if(auto to=object(*t))tr=to;
    bool failed=false;
    auto val=[&](const JsonValue* v,double fallback)->double{if(!v)return fallback;if(auto n=std::get_if<double>(&v->data))return *n;
     if(auto s=std::get_if<std::string>(&v->data))if(!s->empty()&&(*s)[0]=='='){auto r=run(*s,locals,here);if(r.known)if(auto rn=std::get_if<double>(&r.value.data))return *rn;if(!r.known)out.unknown=true;}
     failed=true;diag("invalid_content","group transform values must be numbers",here);return fallback;};
    const JsonValue* translate0=nullptr;const JsonValue* translate1=nullptr;const JsonValue* scale0=nullptr;const JsonValue* scale1=nullptr;
    if(auto tl=field(*tr,"translate"))if(auto ta=array(*tl)){if(ta->size()>0)translate0=&(*ta)[0];if(ta->size()>1)translate1=&(*ta)[1];}
    if(auto sc=field(*tr,"scale")){if(auto sa=array(*sc)){if(sa->size()>0)scale0=&(*sa)[0];if(sa->size()>1)scale1=&(*sa)[1];}else{scale0=sc;scale1=sc;}}
    double tx=val(translate0,0),ty=val(translate1,0),rot=val(field(*tr,"rotate"),0),sx=val(scale0,1),sy=val(scale1,1);double gop=field(item,"opacity")?val(field(item,"opacity"),1):1;if(failed)continue;
    Affine T2=compose(frame.T,make_transform(tx,ty,rot,sx,sy));Clips clips=frame.clips;
    if(auto clip=field(item,"clip")){auto co=object(*clip);Object none;const Object& c=co?*co:none;double cx=val(field(c,"x"),0),cy=val(field(c,"y"),0),cw=val(field(c,"width"),0),ch=val(field(c,"height"),0);if(failed)continue;
     std::vector<Pt> poly;for(const auto& p:box_corners(cx,cy,cx+cw,cy+ch))poly.push_back(apply(T2,p));clips.push_back(std::move(poly));}
    auto body=field(item,"draw");const Array* list2=body?array(*body):nullptr;if(!list2)continue;
    Frame inner;inner.T=T2;inner.clips=std::move(clips);inner.alpha=frame.alpha*(gop<0?0:gop>1?1:gop);inner.depth=frame.depth+1;walk(*list2,inner,locals,here+".draw");continue;}
   leaf(item,kind,frame,locals,here);}}
};
}
DrawEvalResult evaluate_draw(const JsonValue& items,const DrawEnv& env){
 Evaluator ev(env);auto list=array(items);if(!list)return ev.out;
 Frame root;root.T=ev.view;root.alpha=1;root.depth=0;ev.walk(*list,root,ev.base_locals,"draw");return std::move(ev.out);}
}
