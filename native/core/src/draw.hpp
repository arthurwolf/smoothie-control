#pragma once
#include "internal.hpp"
#include <array>
#include <functional>
// Draw pipeline internals (components-v0.1 sections 3 and 4). Mirrors packages/core/src/render/draw_geometry.ts,
// path_data.ts, draw_eval.ts and content/{draw_decoder,svg_parser}.ts; only IEEE arithmetic and the deterministic degree
// functions are used so results are bit-identical to the TypeScript runtime.
namespace smoothie_control::detail {
using Pt=Point;
/** Affine map x' = a*x + c*y + e, y' = b*x + d*y + f. `sim` = rotation + uniform positive scale (then `rot` degrees and `s` apply). */
struct Affine {double a=1,b=0,c=0,d=1,e=0,f=0;bool sim=true;double rot=0,s=1;};
Pt apply(const Affine& m,const Pt& p);
Affine compose(const Affine& parent,const Affine& child);
Affine make_transform(double tx,double ty,double rotate_deg,double sx,double sy);
double length_scale(const Affine& m);
bool axis_aligned(const Affine& m);
double signed_area2(const std::vector<Pt>& poly);
struct Box {double x0=0,y0=0,x1=0,y1=0;};
Box bounds_of(const std::vector<Pt>& points);
double circle_segments(double radius_device);
double arc_segments(double radius_device,double sweep_deg);
std::vector<Pt> arc_points(double cx,double cy,double rx,double ry,double start,double end,double segments);
std::vector<Pt> quadratic_points(const Pt& p0,const Pt& p1,const Pt& p2);
std::vector<Pt> cubic_points(const Pt& p0,const Pt& p1,const Pt& p2,const Pt& p3);
std::vector<Pt> svg_arc_points(const Pt& from,double rx0,double ry0,double x_rot,bool large,bool sweep,const Pt& to);
bool is_convex(const std::vector<Pt>& poly);
using Triangle=std::array<Pt,3>;
struct TriangulateResult {std::vector<Triangle> triangles;bool ok=true;};
TriangulateResult triangulate(const std::vector<Pt>& input,double& budget_left);
std::vector<Pt> clip_polygon(const std::vector<Pt>& subject,const std::vector<Pt>& clipper);
std::optional<std::pair<Pt,Pt>> clip_segment(const Pt& p,const Pt& q,const std::vector<Pt>& clipper);
bool inside_convex(const Pt& p,const std::vector<Pt>& clipper);
/** nullopt when more than max_pieces pieces would be produced. */
std::optional<std::vector<std::vector<Pt>>> dash_polyline(const std::vector<Pt>& points,double on,double off,std::size_t max_pieces);
struct Subpath {std::vector<Pt> points;bool closed=false;};
struct PathResult {bool ok=false;std::vector<Subpath> subpaths;std::string code,message;std::size_t offset=0;};
PathResult flatten_path(const std::string& d,std::size_t max_segments,std::size_t max_points);

// Part style resolution (part_style.cpp, components-v0.1 section 6).
std::optional<std::string> theme_color(const ThemeTokens& theme,const std::string& name,int depth=0);
std::string resolve_color(const ThemeTokens& theme,const std::string& text);
void apply_focus_contrast(RenderFrame& frame);
std::string with_alpha(const std::string& color,double alpha);
PartStyle part_style(const ComponentOrigin* origin,const ThemeTokens& theme,const std::string* part=nullptr);
NodeStyle node_style_for_part(const ComponentOrigin& origin,const ThemeTokens& theme);
std::optional<std::string> part_color(const ComponentOrigin* origin,const ThemeTokens& theme,const std::string& reference);
// Theme layers of screen nodes (theme `primitives`, part `states`, `edges` and `corners`; part_style.cpp).
/** The theme style of a node: its library part when that part sets edges or states, else `primitives.<kind>`; nullptr when none. */
const ThemePartStyle* theme_layer(const NodeDefinition& node,const ThemeTokens& theme);
/** Fills the fields a node did not author from its theme primitive style (library nodes already carry their part style). */
void apply_theme_primitive(NodeStyle& style,const NodeDefinition& node,const ThemeTokens& theme);
/** True when the theme restyles this node while pressed or focused, so a restamp must resolve its style again. */
bool has_interaction_style(const NodeDefinition& node,const ThemeTokens& theme);
/** Interaction flags that select theme `states`. */
struct StyleStates {bool pressed=false,focused=false,disabled=false;};
/** Final step of node styling: theme state overrides, edge and shadow colors resolved to hex and the theme corner policy. `chosen_background`:
 the screen or the theme chose the background (the layout default fill does not count); rings, shadows and rounding need a chosen fill or a border. */
void finish_node_style(NodeStyle& style,const NodeDefinition& node,const ThemeTokens& theme,const StyleStates& states,const Rect& bounds,bool chosen_background);
/** The box every shadow of a node box can darken (offset, spread and blur, CSS meaning); `bounds` itself when there is none. */
Rect shadow_reach(const Rect& bounds,const std::vector<BoxShadow>& shadows);
/** Sets `node.shadow_clip` from its shadows and the overflow limit it was placed in (`parent_clip`: the nearest scrolling
 *  container, list or screen, not every ancestor box); clears it when the node has no shadows. */
void place_shadow_clip(RenderNode& node,const Rect& parent_clip);
/** What a node can paint: its bounds, plus its shadow area. Damage of a changed node covers this, so a shadow never lingers. */
Rect paint_area(const RenderNode& node);
// Draw evaluation (draw_eval.cpp, components-v0.1 sections 3 and 4).
enum class FitMode {meet,slice,stretch,none};
FitMode parse_fit(const std::string& text);
Affine view_transform(double width,double height,const std::optional<std::array<double,4>>& view_box,FitMode fit);
struct DrawEnv {
 const Limits* limits=nullptr;const ThemeTokens* theme=nullptr;const BindingSnapshot* snapshot=nullptr;double width=0,height=0;
 std::optional<std::array<double,4>> view_box;FitMode fit=FitMode::meet;std::string foreground;
 const ComponentOrigin* component=nullptr;const JsonValue* component_state=nullptr;std::string node_id;const std::map<std::string,double>* locals=nullptr;
 /** Parses an expression text without its leading "=" (draw scope); callers cache. */
 std::function<Result<std::shared_ptr<const BindingExpression>>(const std::string&)> parse;
};
struct DrawEvalResult {std::vector<DrawPrimitive> primitives;std::vector<ScError> diagnostics;bool unknown=false;};
DrawEvalResult evaluate_draw(const JsonValue& items,const DrawEnv& env);
/** Validates an authored draw list (draw_decoder.cpp). `where` is the diagnostic prefix. */
Result<bool> validate_draw_list(const JsonValue& value,const Limits& limits,const std::string& where);
struct SvgFailure {std::string code,message;std::size_t line=1,column=1;};
struct SvgDocument {JsonValue items;std::array<double,4> view_box{};std::string fit;};
struct SvgResult {bool ok=false;SvgDocument value;SvgFailure error;};
/** Bounded SVG subset to authored draw items (svg_parser.cpp). */
SvgResult parse_svg(const std::string& markup,const Limits& limits);
}
