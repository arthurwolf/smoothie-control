#include "draw.hpp"
#include <charconv>
namespace smoothie_control::detail {
Pt apply(const Affine& m,const Pt& p){return Pt{m.a*p.x+m.c*p.y+m.e,m.b*p.x+m.d*p.y+m.f};}
Affine compose(const Affine& parent,const Affine& child){Affine r;r.a=parent.a*child.a+parent.c*child.b;r.b=parent.b*child.a+parent.d*child.b;r.c=parent.a*child.c+parent.c*child.d;r.d=parent.b*child.c+parent.d*child.d;r.e=parent.a*child.e+parent.c*child.f+parent.e;r.f=parent.b*child.e+parent.d*child.f+parent.f;r.sim=parent.sim&&child.sim;r.rot=parent.rot+child.rot;r.s=parent.s*child.s;return r;}
Affine make_transform(double tx,double ty,double rotate_deg,double sx,double sy){double co=cos_degrees(rotate_deg),si=sin_degrees(rotate_deg);Affine r;r.a=co*sx;r.b=si*sx;r.c=-si*sy;r.d=co*sy;r.e=tx;r.f=ty;r.sim=sx==sy&&sx>0;r.rot=rotate_deg;r.s=sx;return r;}
double length_scale(const Affine& m){return m.sim?m.s:std::sqrt(std::fabs(m.a*m.d-m.b*m.c));}
bool axis_aligned(const Affine& m){return (m.b==0&&m.c==0)||(m.a==0&&m.d==0);}
double signed_area2(const std::vector<Pt>& poly){double sum=0;for(std::size_t i=0;i<poly.size();i++){const Pt& p=poly[i];const Pt& q=poly[(i+1)%poly.size()];sum+=p.x*q.y-q.x*p.y;}return sum;}
Box bounds_of(const std::vector<Pt>& points){const double inf=std::numeric_limits<double>::infinity();Box b{inf,inf,-inf,-inf};for(const auto& p:points){if(p.x<b.x0)b.x0=p.x;if(p.x>b.x1)b.x1=p.x;if(p.y<b.y0)b.y0=p.y;if(p.y>b.y1)b.y1=p.y;}return b;}
double circle_segments(double radius_device){double r=std::fabs(radius_device);double k=std::ceil(std::sqrt(r)*1.5);return 4*(k<3?3:k>24?24:k);}
double arc_segments(double radius_device,double sweep_deg){double full=circle_segments(radius_device);double n=std::ceil(full*std::fabs(sweep_deg)/360);return n<1?1:n;}
std::vector<Pt> arc_points(double cx,double cy,double rx,double ry,double start,double end,double segments){std::vector<Pt> out;for(double i=0;i<=segments;i++){double a=i==segments?end:start+(end-start)*i/segments;out.push_back(Pt{cx+rx*cos_degrees(a),cy+ry*sin_degrees(a)});}return out;}
namespace {
double dist(const Pt& p,const Pt& q){return std::sqrt((q.x-p.x)*(q.x-p.x)+(q.y-p.y)*(q.y-p.y));}
double curve_count(double length,double low){double n=std::ceil(length/8);return n<low?low:n>32?32:n;}
double cross(const Pt& o,const Pt& a,const Pt& b){return (a.x-o.x)*(b.y-o.y)-(a.y-o.y)*(b.x-o.x);}
bool inside_tri(const Pt& p,const Pt& a,const Pt& b,const Pt& c){return cross(a,b,p)>=0&&cross(b,c,p)>=0&&cross(c,a,p)>=0;}
Pt meet(const Pt& p,const Pt& q,double sp,double sq){double t=sp/(sp-sq);return Pt{p.x+(q.x-p.x)*t,p.y+(q.y-p.y)*t};}
std::vector<Pt> ccw_edges(const std::vector<Pt>& clipper){if(signed_area2(clipper)>0)return clipper;return std::vector<Pt>(clipper.rbegin(),clipper.rend());}
}
std::vector<Pt> quadratic_points(const Pt& p0,const Pt& p1,const Pt& p2){double n=curve_count(dist(p0,p1)+dist(p1,p2),4);std::vector<Pt> out;for(double i=1;i<=n;i++){double t=i/n,u=1-t;out.push_back(Pt{u*u*p0.x+2*u*t*p1.x+t*t*p2.x,u*u*p0.y+2*u*t*p1.y+t*t*p2.y});}return out;}
std::vector<Pt> cubic_points(const Pt& p0,const Pt& p1,const Pt& p2,const Pt& p3){double n=curve_count(dist(p0,p1)+dist(p1,p2)+dist(p2,p3),6);std::vector<Pt> out;for(double i=1;i<=n;i++){double t=i/n,u=1-t,w0=u*u*u,w1=3*u*u*t,w2=3*u*t*t,w3=t*t*t;out.push_back(Pt{w0*p0.x+w1*p1.x+w2*p2.x+w3*p3.x,w0*p0.y+w1*p1.y+w2*p2.y+w3*p3.y});}return out;}
std::vector<Pt> svg_arc_points(const Pt& from,double rx0,double ry0,double x_rot,bool large,bool sweep,const Pt& to){
 double rx=std::fabs(rx0),ry=std::fabs(ry0);if(rx==0||ry==0||(from.x==to.x&&from.y==to.y))return {to};
 double co=cos_degrees(x_rot),si=sin_degrees(x_rot),dx=(from.x-to.x)/2,dy=(from.y-to.y)/2,x1=co*dx+si*dy,y1=-si*dx+co*dy;
 double lambda=x1*x1/(rx*rx)+y1*y1/(ry*ry);if(lambda>1){double s=std::sqrt(lambda);rx*=s;ry*=s;}
 double num=rx*rx*ry*ry-rx*rx*y1*y1-ry*ry*x1*x1,den=rx*rx*y1*y1+ry*ry*x1*x1;double k=den==0?0:std::sqrt(std::max(0.0,num/den));if(large==sweep)k=-k;
 double cxp=k*rx*y1/ry,cyp=-k*ry*x1/rx,cx=co*cxp-si*cyp+(from.x+to.x)/2,cy=si*cxp+co*cyp+(from.y+to.y)/2;
 double a1=atan2_degrees((y1-cyp)/ry,(x1-cxp)/rx);double sweep_deg=atan2_degrees((-y1-cyp)/ry,(-x1-cxp)/rx)-a1;
 if(!sweep&&sweep_deg>0)sweep_deg-=360;else if(sweep&&sweep_deg<0)sweep_deg+=360;
 double n=arc_segments(std::max(rx,ry),sweep_deg);std::vector<Pt> out;
 for(double i=1;i<=n;i++){if(i==n){out.push_back(to);break;}double a=a1+sweep_deg*i/n,ex=rx*cos_degrees(a),ey=ry*sin_degrees(a);out.push_back(Pt{co*ex-si*ey+cx,si*ex+co*ey+cy});}
 return out;
}
bool is_convex(const std::vector<Pt>& poly){int sign=0;for(std::size_t i=0;i<poly.size();i++){double c=cross(poly[i],poly[(i+1)%poly.size()],poly[(i+2)%poly.size()]);if(c!=0){int s=c>0?1:-1;if(sign==0)sign=s;else if(s!=sign)return false;}}return true;}
TriangulateResult triangulate(const std::vector<Pt>& input,double& budget_left){
 TriangulateResult result;std::vector<Pt> pts;for(const auto& p:input){if(pts.empty()||pts.back().x!=p.x||pts.back().y!=p.y)pts.push_back(p);}
 while(pts.size()>1&&pts.front().x==pts.back().x&&pts.front().y==pts.back().y)pts.pop_back();
 if(pts.size()<3)return result;
 if(signed_area2(pts)==0)return result;
 bool ccw=signed_area2(pts)>0;std::vector<Pt> poly=ccw?pts:std::vector<Pt>(pts.rbegin(),pts.rend());auto& tris=result.triangles;
 if(is_convex(poly)){for(std::size_t i=1;i+1<poly.size();i++)tris.push_back(Triangle{poly[0],poly[i],poly[i+1]});return result;}
 std::vector<std::size_t> idx(poly.size());for(std::size_t i=0;i<idx.size();i++)idx[i]=i;double guard=0;const double guard_limit=double(input.size())*double(input.size());
 while(idx.size()>3){bool clipped=false;for(std::size_t k=0;k<idx.size();k++){std::size_t ia=idx[(k+idx.size()-1)%idx.size()],ib=idx[k],ic=idx[(k+1)%idx.size()];const Pt a=poly[ia],b=poly[ib],c=poly[ic];if(cross(a,b,c)<=0)continue;bool ear=true;for(std::size_t j:idx){if(j==ia||j==ib||j==ic)continue;if(--budget_left<0){result.ok=false;return result;}const Pt& p=poly[j];if(inside_tri(p,a,b,c)&&!((p.x==a.x&&p.y==a.y)||(p.x==b.x&&p.y==b.y)||(p.x==c.x&&p.y==c.y))){ear=false;break;}}if(ear){tris.push_back(Triangle{a,b,c});idx.erase(idx.begin()+std::ptrdiff_t(k));clipped=true;break;}}if(!clipped||++guard>guard_limit){result.ok=false;return result;}}
 tris.push_back(Triangle{poly[idx[0]],poly[idx[1]],poly[idx[2]]});return result;
}
std::vector<Pt> clip_polygon(const std::vector<Pt>& subject,const std::vector<Pt>& clipper){
 std::vector<Pt> out=subject;auto edges=ccw_edges(clipper);
 for(std::size_t i=0;i<edges.size()&&!out.empty();i++){const Pt& a=edges[i];const Pt& b=edges[(i+1)%edges.size()];std::vector<Pt> input;input.swap(out);
  for(std::size_t j=0;j<input.size();j++){const Pt& p=input[j];const Pt& q=input[(j+1)%input.size()];double sp=cross(a,b,p),sq=cross(a,b,q);
   if(sp>=0){out.push_back(p);if(sq<0)out.push_back(meet(p,q,sp,sq));}else if(sq>=0)out.push_back(meet(p,q,sp,sq));}}
 return out;
}
std::optional<std::pair<Pt,Pt>> clip_segment(const Pt& p,const Pt& q,const std::vector<Pt>& clipper){
 auto edges=ccw_edges(clipper);double t0=0,t1=1,dx=q.x-p.x,dy=q.y-p.y;
 for(std::size_t i=0;i<edges.size();i++){const Pt& a=edges[i];const Pt& b=edges[(i+1)%edges.size()];double ex=b.x-a.x,ey=b.y-a.y;double num=ex*(p.y-a.y)-ey*(p.x-a.x),den=ex*dy-ey*dx;
  if(den==0){if(num<0)return std::nullopt;continue;}double t=-num/den;if(den>0){if(t>t0)t0=t;}else if(t<t1)t1=t;if(t0>t1)return std::nullopt;}
 return std::make_pair(Pt{p.x+dx*t0,p.y+dy*t0},Pt{p.x+dx*t1,p.y+dy*t1});
}
bool inside_convex(const Pt& p,const std::vector<Pt>& clipper){auto edges=ccw_edges(clipper);for(std::size_t i=0;i<edges.size();i++)if(cross(edges[i],edges[(i+1)%edges.size()],p)<0)return false;return true;}
std::optional<std::vector<std::vector<Pt>>> dash_polyline(const std::vector<Pt>& points,double on,double off,std::size_t max_pieces){
 std::vector<std::vector<Pt>> pieces;bool drawing=true;double remaining=on;std::vector<Pt> current{points[0]};
 for(std::size_t i=1;i<points.size();i++){Pt p=points[i-1];const Pt& q=points[i];double length=dist(p,q);if(length==0)continue;double ux=(q.x-p.x)/length,uy=(q.y-p.y)/length;
  while(length>remaining){Pt next{p.x+ux*remaining,p.y+uy*remaining};if(drawing){current.push_back(next);pieces.push_back(current);if(pieces.size()>max_pieces)return std::nullopt;}length-=remaining;p=next;drawing=!drawing;if(drawing)current={p};remaining=drawing?on:off;}
  remaining-=length;if(drawing)current.push_back(q);}
 if(drawing&&current.size()>1)pieces.push_back(current);
 return pieces;
}
namespace {
// SVG path data subset (M L H V C S Q T A Z, absolute and relative) flattened to polylines with bounded work.
const char* ARG_COMMANDS="mlhvcsqtaz";
int arg_count(char lower){switch(lower){case 'm':case 'l':case 't':return 2;case 'h':case 'v':return 1;case 'c':return 6;case 's':case 'q':return 4;case 'a':return 7;default:return 0;}}
bool is_space(char c){return c==' '||c=='\t'||c=='\n'||c=='\r'||c=='\f'||c=='\v';}
bool is_digit(char c){return c>='0'&&c<='9';}
}
PathResult flatten_path(const std::string& d,std::size_t max_segments,std::size_t max_points){
 std::size_t i=0;const std::size_t n=d.size();PathResult result;
 auto fail=[&](const std::string& message,const std::string& code="invalid_content"){PathResult r;r.code=code;r.message=message;r.offset=i;return r;};
 auto skip=[&]{while(i<n&&(is_space(d[i])||d[i]==','))i++;};
 auto number=[&]()->std::optional<double>{skip();std::size_t end=std::min(n,i+40),p=i;if(p<end&&(d[p]=='+'||d[p]=='-'))p++;std::size_t q=p;std::size_t digits=0;while(q<end&&is_digit(d[q])){q++;digits++;}
  if(digits>0){if(q<end&&d[q]=='.'){q++;while(q<end&&is_digit(d[q]))q++;}}else{if(!(q<end&&d[q]=='.'))return std::nullopt;std::size_t r=q+1,f=0;while(r<end&&is_digit(d[r])){r++;f++;}if(!f)return std::nullopt;q=r;}
  if(q<end&&(d[q]=='e'||d[q]=='E')){std::size_t r=q+1;if(r<end&&(d[r]=='+'||d[r]=='-'))r++;std::size_t e=0;while(r<end&&is_digit(d[r])){r++;e++;}if(e)q=r;}
  std::string text=d.substr(i,q-i);i=q;if(!text.empty()&&text[0]=='+')text.erase(0,1);double v=0;auto r=std::from_chars(text.data(),text.data()+text.size(),v);if(r.ec!=std::errc()||!std::isfinite(v)||std::fabs(v)>16777216)return std::nullopt;return v;};
 auto flag=[&]()->std::optional<bool>{skip();if(i<n&&(d[i]=='0'||d[i]=='1')){bool v=d[i]=='1';i++;return v;}return std::nullopt;};
 std::vector<Subpath>& subpaths=result.subpaths;std::vector<Pt> current;bool has_current=false;double cx=0,cy=0,sx=0,sy=0;std::size_t segments=0,points=0;char last_cmd=0,cmd=0;std::optional<Pt> last_ctrl;
 auto push=[&](Pt p){if(++points>max_points)return false;current.push_back(p);cx=p.x;cy=p.y;return true;};
 auto start=[&](double x,double y){if(has_current&&!current.empty())subpaths.push_back(Subpath{std::move(current),false});current.clear();has_current=true;sx=x;sy=y;return push(Pt{x,y});};
 for(;;){
  skip();if(i>=n)break;char c=d[i];
  if((c>='a'&&c<='z')||(c>='A'&&c<='Z')){char lower=char(c>='A'&&c<='Z'?c-'A'+'a':c);bool known=false;for(const char* k=ARG_COMMANDS;*k;k++)if(*k==lower)known=true;if(!known)return fail(std::string("Unsupported path command ")+c);cmd=c;i++;}
  else if(cmd==0||cmd=='z'||cmd=='Z')return fail("Path data must begin with a command and numbers cannot follow Z");
  if(cmd==0)return fail("Path data must begin with M");
  char lower=char(cmd>='A'&&cmd<='Z'?cmd-'A'+'a':cmd);bool rel=cmd>='a'&&cmd<='z';
  if(segments==0&&lower!='m')return fail("Path data must begin with M");
  if(++segments>max_segments)return fail("Path segment budget exceeded","limit_exceeded");
  if(lower=='z'){if(!has_current)return fail("Z without subpath");subpaths.push_back(Subpath{std::move(current),true});current.clear();has_current=false;cx=sx;cy=sy;last_cmd='z';last_ctrl.reset();continue;}
  double a[7]={0,0,0,0,0,0,0};int count=arg_count(lower);
  for(int k=0;k<count;k++){if(lower=='a'&&(k==3||k==4)){auto f=flag();if(!f)return fail("Arc flag must be 0 or 1");a[k]=*f?1:0;continue;}auto v=number();if(!v)return fail(std::string("Expected number for ")+cmd);a[k]=*v;}
  double ox=rel?cx:0,oy=rel?cy:0;
  if(!has_current&&lower!='m'){current.clear();has_current=true;sx=cx;sy=cy;if(!push(Pt{cx,cy}))return fail("Flattened point budget exceeded","limit_exceeded");}
  bool ok=true;std::optional<Pt> ctrl;
  switch(lower){
   case 'm':ok=start(ox+a[0],oy+a[1]);cmd=rel?'l':'L';break;
   case 'l':ok=push(Pt{ox+a[0],oy+a[1]});break;
   case 'h':ok=push(Pt{rel?cx+a[0]:a[0],cy});break;
   case 'v':ok=push(Pt{cx,rel?cy+a[0]:a[0]});break;
   case 'c':{Pt p1{ox+a[0],oy+a[1]},p2{ox+a[2],oy+a[3]},p3{ox+a[4],oy+a[5]};for(const auto& p:cubic_points(Pt{cx,cy},p1,p2,p3)){if(!push(p)){ok=false;break;}}ctrl=p2;break;}
   case 's':{Pt r=(last_cmd=='c'||last_cmd=='s')&&last_ctrl?Pt{2*cx-last_ctrl->x,2*cy-last_ctrl->y}:Pt{cx,cy};Pt p2{ox+a[0],oy+a[1]},p3{ox+a[2],oy+a[3]};for(const auto& p:cubic_points(Pt{cx,cy},r,p2,p3)){if(!push(p)){ok=false;break;}}ctrl=p2;break;}
   case 'q':{Pt p1{ox+a[0],oy+a[1]},p2{ox+a[2],oy+a[3]};for(const auto& p:quadratic_points(Pt{cx,cy},p1,p2)){if(!push(p)){ok=false;break;}}ctrl=p1;break;}
   case 't':{Pt r=(last_cmd=='q'||last_cmd=='t')&&last_ctrl?Pt{2*cx-last_ctrl->x,2*cy-last_ctrl->y}:Pt{cx,cy};Pt p2{ox+a[0],oy+a[1]};for(const auto& p:quadratic_points(Pt{cx,cy},r,p2)){if(!push(p)){ok=false;break;}}ctrl=r;break;}
   case 'a':{for(const auto& p:svg_arc_points(Pt{cx,cy},a[0],a[1],a[2],a[3]==1,a[4]==1,Pt{ox+a[5],oy+a[6]})){if(!push(p)){ok=false;break;}}break;}
   default:break;
  }
  if(!ok)return fail("Flattened point budget exceeded","limit_exceeded");
  last_cmd=lower;last_ctrl=ctrl;
 }
 if(has_current&&!current.empty())subpaths.push_back(Subpath{std::move(current),false});
 if(subpaths.empty())return fail("Path has no segments");
 result.ok=true;return result;
}
}
