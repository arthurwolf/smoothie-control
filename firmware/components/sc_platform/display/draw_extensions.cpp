#include "sc_platform/renderer.hpp"
#include <src/draw/lv_draw_triangle.h>
#include <cmath>
#include <cstdlib>

namespace smoothie_control::platform {
namespace {
lv_point_precise_t point(const RenderNode& node,double x,double y) {
    return {lv_value_precise_t(node.bounds.x+x),lv_value_precise_t(node.bounds.y+y)};
}
void triangle(lv_layer_t* layer,lv_point_precise_t a,lv_point_precise_t b,
              lv_point_precise_t c,lv_color_t color,lv_opa_t opacity) {
    lv_draw_triangle_dsc_t draw;
    lv_draw_triangle_dsc_init(&draw);
    draw.bg_color=color;draw.bg_opa=opacity;
    draw.p[0]=a;draw.p[1]=b;draw.p[2]=c;
    lv_draw_triangle(layer,&draw);
}
// A gradient stop: the stop's own colour (token or hex, alpha kept), else the primitive's resolved colour.
lv_gradient_stop_t stop(const palette::Palette& theme,const std::string& value,uint8_t position,lv_color_t fallback) {
    lv_gradient_stop_t out{};out.frac=position;out.color=fallback;out.opa=LV_OPA_COVER;
    if(const auto ink=theme.resolve_text(value)){out.color=lv_color_hex(ink->packed());out.opa=ink->a;}
    return out;
}
}

// These are evaluated primitives, already bounded/flattened by the shared core.
// No SVG parser, binding evaluator or component expansion belongs in this host.
void Renderer::paint_extended_draw(lv_layer_t* layer,const RenderNode& node,
                                  const DrawPrimitive& value,lv_color_t color,lv_opa_t opacity) {
    if(value.kind==DrawPrimitive::Kind::triangle) {
        if(value.points.size()!=3)return;
        triangle(layer,point(node,value.points[0].x,value.points[0].y),
                 point(node,value.points[1].x,value.points[1].y),
                 point(node,value.points[2].x,value.points[2].y),color,opacity);
        return;
    }
    if(value.kind==DrawPrimitive::Kind::ring) {
        const double width=std::clamp(value.thickness,0.0,std::max(0.0,value.radius));
        if(width<=0 || value.radius<=0)return;
        // No angles: a full turn. Negative sweeps are counter-clockwise (the browser canvas reference).
        const auto span=geometry::arc_span(value.has_angles?value.start_angle:0,value.has_angles?value.end_angle:360);
        if(!span)return;
        lv_draw_arc_dsc_t draw;
        lv_draw_arc_dsc_init(&draw);
        draw.color=color;draw.opa=opacity;draw.width=std::max(1,int(std::lround(width)));
        draw.center={int32_t(std::lround(node.bounds.x+value.x)),int32_t(std::lround(node.bounds.y+value.y))};
        // LVGL's radius is the outer radius, matching the shared contract.
        draw.radius=uint16_t(std::clamp(int(std::lround(value.radius)),1,32767));
        draw.start_angle=span->from;draw.end_angle=span->to;draw.rounded=0;
        lv_draw_arc(layer,&draw);
        return;
    }
    if(value.kind==DrawPrimitive::Kind::ellipse) {
        if(value.rx<=0 || value.ry<=0)return;
        // Integrate coverage of disjoint pixels: a triangle fan blends its
        // antialiased radial edges repeatedly and darkens the ellipse center.
        // Clip first so authored radii cannot cause unbounded raster work.
        const double cx=node.bounds.x+value.x,cy=node.bounds.y+value.y;
        const int top=std::clamp(std::floor(cy-value.ry),double(layer->_clip_area.y1),double(layer->_clip_area.y2)+1);
        const int bottom=std::clamp(std::ceil(cy+value.ry)-1,double(layer->_clip_area.y1)-1,double(layer->_clip_area.y2));
        const int left=std::clamp(std::floor(cx-value.rx),double(layer->_clip_area.x1),double(layer->_clip_area.x2)+1);
        const int right=std::clamp(std::ceil(cx+value.rx)-1,double(layer->_clip_area.x1)-1,double(layer->_clip_area.x2));
        for(int y=top;y<=bottom;++y) {
            double starts[4],ends[4];
            for(unsigned sample=0;sample<4;++sample) {
                const double dy=(y+(sample+0.5)/4-cy)/value.ry;
                const double extent=value.rx*std::sqrt(std::max(0.0,1-dy*dy));
                starts[sample]=cx-extent;ends[sample]=cx+extent;
            }
            int run=left;lv_opa_t previous=0;
            auto paint=[&](int end) {
                if(!previous || end<run)return;
                lv_draw_rect_dsc_t draw;lv_draw_rect_dsc_init(&draw);
                draw.bg_color=color;draw.bg_opa=previous;
                const lv_area_t bounds{run,y,end,y};lv_draw_rect(layer,&draw,&bounds);
            };
            // Every subsample fully covers the common interior. Keep fractional edge sampling exact.
            const double inside=std::ceil(*std::max_element(starts,starts+4));
            const double until=std::floor(*std::min_element(ends,ends+4));
            for(int x=left;x<=right;++x) {
                if(x>=inside && x<until) {
                    if(previous!=opacity){paint(x-1);run=x;previous=opacity;}
                    x=int(std::min(double(right),until-1));
                    continue;
                }
                double coverage=0;
                for(unsigned sample=0;sample<4;++sample)
                    coverage+=std::clamp(std::min(double(x+1),ends[sample])-std::max(double(x),starts[sample]),0.0,1.0);
                const auto alpha=lv_opa_t(std::lround(opacity*coverage/4));
                if(alpha==previous)continue;
                paint(x-1);run=x;previous=alpha;
            }
            paint(right);
        }
        return;
    }
    if(value.kind==DrawPrimitive::Kind::gradient_rect) {
        if(value.width<=0 || value.height<=0)return;
        lv_draw_rect_dsc_t draw;
        lv_draw_rect_dsc_init(&draw);
        draw.bg_opa=opacity;
        draw.bg_grad.stops_count=2;
        draw.bg_grad.dir=value.direction=="vertical"?LV_GRAD_DIR_VER:LV_GRAD_DIR_HOR;
        const auto theme=theme_palette();
        draw.bg_grad.stops[0]=stop(theme,value.from,0,color);draw.bg_grad.stops[1]=stop(theme,value.to,255,color);
        draw.bg_color=draw.bg_grad.stops[0].color;
        const lv_area_t bounds{int32_t(std::floor(node.bounds.x+value.x)),int32_t(std::floor(node.bounds.y+value.y)),
            int32_t(std::ceil(node.bounds.x+value.x+value.width))-1,
            int32_t(std::ceil(node.bounds.y+value.y+value.height))-1};
        lv_draw_rect(layer,&draw,&bounds);
    }
}

// Canvas `text` (section 10.14: one unwrapped line): `anchor` places x at the start/middle/end of the line and
// `baseline` places y on the top/middle/bottom of the line box or, by default, on the alphabetic baseline. Decided
// once per presented frame; the painter draws the line where the plan says.
DrawPlan Renderer::plan_draw(const RenderNode& node,const DrawPrimitive& value,const std::string& theme_id) const {
    DrawPlan plan;
    plan.color=theme_palette().resolve_text(value.color);
    plan.extent=draw_extent::of(node.bounds.x,node.bounds.y,value);
    if(value.kind!=DrawPrimitive::Kind::text)return plan;
    if(value.text.empty()) {
        plan.extent={};
        return plan;
    }
    const auto face=plan.face=font(value.text_role,theme_id);
    const double width=lv_text_get_width(value.text.c_str(),static_cast<uint32_t>(value.text.size()),face,0);
    const double ascent=face->line_height-face->base_line;
    const double left=geometry::text_left(node.bounds.x+value.x,value.anchor.c_str(),width);
    const double top=geometry::text_top(node.bounds.y+value.y,value.baseline.c_str(),face->line_height,ascent);
    plan.text_x=int32_t(std::lround(left));plan.text_y=int32_t(std::lround(top));
    plan.text_width=int32_t(std::ceil(width));
    plan.extent=draw_extent::text_line(left,top,width,face->line_height);
    return plan;
}
void Renderer::paint_canvas_text(lv_layer_t* layer,const DrawPrimitive& value,const DrawPlan& plan,
                                 lv_color_t color,lv_opa_t opacity) {
    if(value.text.empty() || !plan.face)return;
    lv_draw_label_dsc_t draw;
    lv_draw_label_dsc_init(&draw);
    draw.text=value.text.c_str();draw.font=plan.face;draw.color=color;draw.opa=opacity;
    draw.align=LV_TEXT_ALIGN_LEFT;draw.flag=LV_TEXT_FLAG_EXPAND;draw.text_local=1;
    lv_area_t line{plan.text_x,plan.text_y,plan.text_x+plan.text_width+2,plan.text_y+plan.face->line_height-1};
    lv_draw_label(layer,&draw,&line);
}
}
