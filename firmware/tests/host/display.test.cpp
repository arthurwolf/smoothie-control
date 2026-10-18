// Production panel initialization, flush, present and shutdown. LVGL drawing,
// LCD/board devices, asset lookup and font measurement are explicit doubles.
#include "sc_platform/renderer.hpp"
#include <iostream>
#include <limits>
using namespace smoothie_control;
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::_Exit(1);}}while(false)
namespace smoothie_control::platform {
Status Board::initialize(bool){ready_=true;return {};}
Status Board::shutdown(){return {};}
Status Board::backlight(bool){return {};}
Status SdSelect::shutdown(){return {};}
Status RevisionStore::unmount(){return {};}
std::shared_ptr<AssetCache::Entry> AssetCache::find(const AssetReference&){return {};}
void Renderer::draw(lv_event_t*){}
const lv_font_t* Renderer::font(const std::string&,const std::string&)const{return &lv_font_montserrat_14;}
Result<TextMetrics> Renderer::measure_text(const TextMeasureRequest& request){return Result<TextMetrics>::success({double(request.text.size()*7),14,11,std::nullopt,std::nullopt});}
Result<AssetMetrics> Renderer::measure_asset(const AssetReference&){return Result<AssetMetrics>::failure(sc_error("test_boundary","No image decoding in panel fixture"));}
}
struct Fixture {
    Board board{[]{BoardProfile p;p.complete=true;p.width=p.height=360;return p;}()};RevisionStore store{board};AssetCache assets{store,1024};Diagnostics diagnostics;Renderer renderer{board,assets,diagnostics};size_t baseline;
    Fixture(std::string id=""):board([&]{BoardProfile p;p.id=id;p.complete=true;p.width=p.height=360;return p;}()),baseline(host_live_allocations.load()){panel_double::reset();display_double::reset();CHECK(board.initialize(true).ok());}
    ~Fixture(){CHECK(renderer.shutdown().ok());CHECK(host_live_allocations.load()==baseline);}
    void flush(lv_area_t area,uint8_t* pixels){display_double::display.flush(&display_double::display,&area,pixels);}
};
void completion_returns_dma_ownership_on_ui_turn(){
    Fixture f;CHECK(f.renderer.initialize(8).ok());CHECK(host_live_allocations.load()==f.baseline+2);CHECK(panel_double::config.trans_queue_depth==1);
    uint8_t pixels[]={0x12,0x34,0x56,0x78};f.flush({0,0,1,0},pixels);CHECK(f.renderer.busy());CHECK(pixels[0]==0x34&&pixels[1]==0x12);CHECK(display_double::ready==0);
    panel_double::complete();CHECK(f.renderer.busy());CHECK(display_double::ready==0);f.renderer.tick();CHECK(!f.renderer.busy());CHECK(display_double::ready==1);CHECK(display_double::timer_calls==1);
    panel_double::immediate_completion=true;f.flush({0,0,1,0},pixels);CHECK(f.renderer.busy());display_double::display.wait(&display_double::display);CHECK(!f.renderer.busy());CHECK(display_double::ready==2);
}
void flush_error_and_bounds_release_lvgl_once(){
    Fixture f;CHECK(f.renderer.initialize(8).ok());uint8_t pixels[2]={1,2};panel_double::draw_error=ESP_FAIL;f.flush({0,0,0,0},pixels);CHECK(!f.renderer.busy());CHECK(display_double::ready==1);CHECK(panel_double::draws==1);
    f.flush({0,0,359,359},pixels);CHECK(!f.renderer.busy());CHECK(display_double::ready==2);CHECK(panel_double::draws==1);f.renderer.tick();CHECK(display_double::ready==2);
}
void detach_failure_retains_dma_and_retries_exact_owner(){
    Fixture f;CHECK(f.renderer.initialize(8).ok());panel_double::delete_io_error=ESP_FAIL;CHECK(!f.renderer.shutdown().ok());CHECK(host_live_allocations.load()==f.baseline+2);CHECK(panel_double::panel_deletes==1);CHECK(display_double::display_deletes==1);CHECK(display_double::deinitializations==0);
    panel_double::delete_io_error=ESP_OK;CHECK(f.renderer.shutdown().ok());CHECK(host_live_allocations.load()==f.baseline);CHECK(panel_double::io_deletes==2);CHECK(panel_double::panel_deletes==1);CHECK(display_double::deinitializations==1);CHECK(f.renderer.shutdown().ok());CHECK(display_double::deinitializations==1);
}
void failed_initialization_and_frame_admission(){
    Fixture f;CHECK(!f.renderer.initialize(7).ok());CHECK(host_live_allocations.load()==f.baseline);
    host_fail_allocation=true;CHECK(!f.renderer.initialize(8).ok());host_fail_allocation=false;CHECK(f.renderer.shutdown().ok());CHECK(host_live_allocations.load()==f.baseline);
    CHECK(f.renderer.initialize(8).ok());CHECK(f.renderer.initialize(8).code=="display_already_initialized");RenderFrame frame;frame.screen_instance_id=3;RenderNode node;node.id="test-only";node.bounds={0,0,5,5};node.clip=node.bounds;frame.nodes.push_back(node);CHECK(f.renderer.present(frame).ok());CHECK(f.renderer.input_owner(3,{}));
    frame.screen_instance_id=4;frame.nodes[0].bounds.x=std::numeric_limits<double>::quiet_NaN();CHECK(f.renderer.present(frame).code=="render_geometry_invalid");CHECK(f.renderer.input_owner(3,{}));
    frame.nodes.clear();frame.nodes.resize(1025);CHECK(f.renderer.present(frame).code=="resource_limit");CHECK(f.renderer.input_owner(3,{}));
}
void partial_repaint_follows_engine_dirty_regions_only_for_consecutive_frames(){
    Fixture f;CHECK(f.renderer.initialize(8).ok());
    RenderFrame a;a.screen_instance_id=7;a.revision=10;a.viewport.width=a.viewport.height=360;RenderNode node;node.id="test-only";node.bounds={0,0,5,5};node.clip=node.bounds;a.nodes.push_back(node);
    CHECK(f.renderer.present(a).ok());CHECK(display_double::full_invalidations==1&&display_double::area_invalidations.empty()); // nothing painted before: whole surface
    auto next=[&](uint64_t revision,std::vector<Rect> dirty){RenderFrame b=a;b.revision=revision;b.dirty_regions=std::move(dirty);return b;};
    // Consecutive revision of the same screen: only the engine's dirty rectangle (padded by 2 px for focus ring/antialiasing).
    CHECK(f.renderer.present(next(11,{{100,100,28,14}})).ok());CHECK(display_double::full_invalidations==1&&display_double::area_invalidations.size()==1);
    const auto area=display_double::area_invalidations.back();CHECK(area.x1==0&&area.y1==98&&area.x2==359&&area.y2==115);
    // Unchanged frame (no dirty regions) repaints nothing; an edge-hugging region is clamped to the viewport. Dirty areas are full-width bands (present.cpp).
    CHECK(f.renderer.present(next(12,{})).ok());CHECK(display_double::full_invalidations==1&&display_double::area_invalidations.size()==1);
    CHECK(f.renderer.present(next(13,{{-5,-5,10,10},{350,350,40,40}})).ok());CHECK(display_double::area_invalidations.size()==3);
    CHECK(display_double::area_invalidations[1].x1==0&&display_double::area_invalidations[1].y1==0&&display_double::area_invalidations[1].x2==359);
    CHECK(display_double::area_invalidations[2].x1==0&&display_double::area_invalidations[2].x2==359&&display_double::area_invalidations[2].y2==359);
    // A dirty region covering the viewport is one whole-surface area, still a partial call.
    CHECK(f.renderer.present(next(14,{{0,0,360,360}})).ok());CHECK(display_double::area_invalidations.size()==4);CHECK(display_double::area_invalidations.back().x2==359&&display_double::area_invalidations.back().y2==359);
    const auto full=display_double::full_invalidations;
    CHECK(f.renderer.present(next(16,{{1,1,2,2}})).ok());CHECK(display_double::full_invalidations==full+1); // revision gap: a dropped frame breaks the diff chain
    auto other_screen=next(17,{{1,1,2,2}});other_screen.screen_instance_id=8;CHECK(f.renderer.present(other_screen).ok());CHECK(display_double::full_invalidations==full+2);
    auto reshaped=next(18,{{1,1,2,2}});reshaped.screen_instance_id=8;reshaped.viewport.shape=Viewport::Shape::round;CHECK(f.renderer.present(reshaped).ok());CHECK(display_double::full_invalidations==full+3);
    auto repeated=reshaped;CHECK(f.renderer.present(repeated).ok());CHECK(display_double::full_invalidations==full+4); // same revision re-presented (assets arrived)
    f.renderer.recovery("test-only",{});CHECK(display_double::full_invalidations==full+6); // cancel_editor + shell present
    CHECK(f.renderer.present(next(19,{{1,1,2,2}})).ok());CHECK(display_double::full_invalidations==full+7); // recovery shell was painted: no partial
}
void manufacturer_identity_selects_only_evidenced_tables(){
    {Fixture f("waveshare-original-touch-185");CHECK(f.renderer.initialize(8).ok());CHECK(panel_double::selected_init_count==184);CHECK(panel_double::config.pclk_hz==40000000);CHECK(panel_double::io_deletes==1);}
    {Fixture f("waveshare-original-touch-185");panel_double::identity[1]=0x7f;CHECK(f.renderer.initialize(8).ok());CHECK(panel_double::selected_init_count==181);}
    {Fixture f("waveshare-original-touch-185");panel_double::identity[1]=0x42;CHECK(f.renderer.initialize(8).code=="display_panel_unknown");CHECK(panel_double::selected_init_count==0);CHECK(f.renderer.shutdown().ok());CHECK(panel_double::io_deletes==1);}
}
// Canvas geometry is untrusted numbers: the painter casts it to int32, so present() refuses NaN, infinity, huge values and
// oversized point lists with the exact status a bad node rectangle gets, and keeps the frame on screen.
void canvas_geometry_is_admitted_only_when_finite_and_bounded(){
    Fixture f;CHECK(f.renderer.initialize(8).ok());
    auto canvas_frame=[](unsigned screen,DrawPrimitive primitive){
        RenderFrame frame;frame.screen_instance_id=screen;RenderNode node;node.id="canvas-test";node.kind=PrimitiveKind::canvas;node.bounds={0,0,50,50};node.clip=node.bounds;
        node.draw.push_back(primitive);frame.nodes.push_back(node);return frame;};
    DrawPrimitive good;good.kind=DrawPrimitive::Kind::circle;good.x=10;good.y=10;good.radius=5;good.color="#ffffff";
    CHECK(f.renderer.present(canvas_frame(10,good)).ok());
    for(double bad:{std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity(),-1e8,1e8}){
        auto primitive=good;primitive.radius=bad;CHECK(f.renderer.present(canvas_frame(11,primitive)).code=="render_geometry_invalid");
        primitive=good;primitive.start_angle=bad;CHECK(f.renderer.present(canvas_frame(11,primitive)).code=="render_geometry_invalid");
        primitive=good;primitive.x=bad;CHECK(f.renderer.present(canvas_frame(11,primitive)).code=="render_geometry_invalid");
    }
    auto poly=good;poly.kind=DrawPrimitive::Kind::polyline;poly.points.assign(4096,{1,1});CHECK(f.renderer.present(canvas_frame(12,poly)).ok());
    poly.points.push_back({1,1});CHECK(f.renderer.present(canvas_frame(12,poly)).code=="resource_limit");
    poly.points.assign(3,{1,std::numeric_limits<double>::quiet_NaN()});CHECK(f.renderer.present(canvas_frame(12,poly)).code=="render_geometry_invalid");
    // The refused frames left the last good screen in place.
    CHECK(f.renderer.input_owner(12,{}));
}
int main(){manufacturer_identity_selects_only_evidenced_tables();canvas_geometry_is_admitted_only_when_finite_and_bounded();completion_returns_dma_ownership_on_ui_turn();flush_error_and_bounds_release_lvgl_once();detach_failure_retains_dma_and_retries_exact_owner();failed_initialization_and_frame_admission();partial_repaint_follows_engine_dirty_regions_only_for_consecutive_frames();std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_display\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
