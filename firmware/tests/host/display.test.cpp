// Production panel initialization, flush, present and shutdown. LVGL drawing,
// LCD/board devices, asset lookup and font measurement are explicit doubles.
#include "sc_platform/renderer.hpp"
#include "sc_platform/asset_retry.hpp"
#include "sc_platform/recovery_geometry.hpp"
#if defined(SC_TEST_DIRECT_CAPTURE)
#include "sc_platform/debug_protocol.hpp"
#include <esp_timer.h>
#endif
#include <esp_lcd_st77916.h>
#include <algorithm>
#include <chrono>
#include <iostream>
#include <limits>
#include <thread>
using namespace smoothie_control;
using namespace smoothie_control::platform;
#if defined(SC_TEST_DIRECT_CAPTURE)
namespace {
DebugProtocol capture;
bool capture_last = false;
}
namespace smoothie_control::platform {
void debug_flush(int x1,int y1,int x2,int y2,const uint8_t* pixels,bool last,uint64_t){capture_last=last;capture.flush(x1,y1,x2,y2,pixels);}
void debug_complete(){capture.complete(capture_last);}
void debug_fail_frame(){capture.fail_frame();}
void debug_present(){}
void debug_record(const char*,uint64_t,uint64_t){}
}
#endif
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::_Exit(1);}}while(false)
namespace smoothie_control::platform {
Status Board::initialize(bool){ready_=true;return {};}
Status Board::shutdown(){return {};}
Status Board::backlight(bool){return {};}
Status Board::pulse_alt_lcd_reset(){return {};}
Status SdSelect::shutdown(){return {};}
Status Volume::unmount(){return {};}
static std::shared_ptr<AssetCache::Entry> available_image;
std::shared_ptr<AssetCache::Entry> AssetCache::find(std::string_view,std::string_view){return available_image;}
void Renderer::draw(lv_event_t*){}
namespace sd_fonts {bool loaded(){return false;}}
const lv_font_t* Renderer::font(const std::string&,const std::string&,double)const{return &lv_font_montserrat_14;}
Result<TextMetrics> Renderer::measure_text(const TextMeasureRequest& request){return Result<TextMetrics>::success({double(request.text.size()*7),14,11,std::nullopt,std::nullopt});}
Result<AssetMetrics> Renderer::measure_asset(const AssetReference&){return Result<AssetMetrics>::failure(sc_error("test_boundary","No image decoding in panel fixture"));}
// Planning measures text with LVGL; the fixture paints nothing, so every node plans no ink and bands are the engine regions alone.
bool Renderer::plan_current()const{return true;}
void Renderer::plan_frame(const RenderFrame*){plan_.assign(frame_->nodes.size(),NodePlan{});}
}
extern "C" esp_err_t esp_lcd_new_panel_axs15231b(esp_lcd_panel_io_handle_t, const esp_lcd_panel_dev_config_t*, esp_lcd_panel_handle_t* out){*out=reinterpret_cast<void*>(2);return ESP_OK;}
struct Fixture {
    Board board{[]{BoardProfile p;p.complete=true;p.width=p.height=360;return p;}()};Volume store{board};AssetCache assets{store,1024};Diagnostics diagnostics;Renderer renderer{board,assets,diagnostics};size_t baseline;
    Fixture(std::string id="", unsigned width=360, unsigned height=360, bool round=false)
        :board([&]{BoardProfile p;p.id=id;p.complete=true;p.width=width;p.height=height;p.round_panel=round;return p;}()),
          baseline(host_live_allocations.load()){
        panel_double::reset();display_double::reset();CHECK(board.initialize(true).ok());
    }
    ~Fixture(){CHECK(renderer.shutdown().ok());CHECK(host_live_allocations.load()==baseline);}
    void flush(lv_area_t area,uint8_t* pixels){display_double::display.flush(&display_double::display,&area,pixels);}
};
void completion_returns_dma_ownership_on_ui_turn(){
    Fixture f;CHECK(f.renderer.initialize(8).ok());CHECK(host_live_allocations.load()==f.baseline+2);CHECK(panel_double::config.trans_queue_depth==2);
    uint8_t pixels[]={0x12,0x34,0x56,0x78};f.flush({0,0,1,0},pixels);CHECK(f.renderer.busy());CHECK(pixels[0]==0x34&&pixels[1]==0x12);CHECK(display_double::ready==0);
    CHECK(f.renderer.completed_spi_bytes()==0);
    panel_double::complete();CHECK(f.renderer.busy());CHECK(display_double::ready==0);f.renderer.tick();CHECK(!f.renderer.busy());CHECK(display_double::ready==1);CHECK(display_double::timer_calls==1);
    CHECK(f.renderer.completed_spi_bytes()==4);
    panel_double::immediate_completion=true;f.flush({0,0,1,0},pixels);CHECK(f.renderer.busy());display_double::display.wait(&display_double::display);CHECK(!f.renderer.busy());CHECK(display_double::ready==2);
    CHECK(f.renderer.completed_spi_bytes()==8);
}
// The ISR double signals a semaphore: the wait sleeps until the transfer is done and a token left by a UI-turn completion cannot end a later wait early.
void flush_wait_sleeps_on_the_transfer_semaphore(){
    using namespace std::chrono;
    Fixture f;CHECK(f.renderer.initialize(8).ok());uint8_t pixels[]={1,2,3,4};
    f.flush({0,0,1,0},pixels);std::thread completer([]{std::this_thread::sleep_for(milliseconds(20));panel_double::complete();});
    display_double::display.wait(&display_double::display);completer.join();CHECK(!f.renderer.busy());CHECK(display_double::ready==1);
    f.flush({0,0,1,0},pixels);panel_double::complete();f.renderer.tick();CHECK(display_double::ready==2); // complete_flush consumed the count, not the semaphore token
    f.flush({0,0,1,0},pixels);const auto started=steady_clock::now();
    std::thread late([]{std::this_thread::sleep_for(milliseconds(40));panel_double::complete();});
    display_double::display.wait(&display_double::display);late.join();CHECK(steady_clock::now()-started>=milliseconds(30));CHECK(!f.renderer.busy());CHECK(display_double::ready==3);
}
void flush_completion_wakes_the_registered_task(){
    Fixture f;CHECK(f.renderer.initialize(8).ok());host_task task;
    f.renderer.wake_on_flush(&task);panel_double::complete();CHECK(task.notifications==1);
    f.renderer.wake_on_flush(nullptr);panel_double::complete();CHECK(task.notifications==1);
}
// Invalidations (LVGL's refresh request) render on the next tick instead of waiting for the refresh timer; several in one turn render once.
void refresh_request_renders_on_the_next_tick(){
    Fixture f;CHECK(f.renderer.initialize(8).ok());CHECK(display_double::refresh_period==16);
    f.renderer.tick();CHECK(display_double::refreshes==0);
    display_double::request_refresh();display_double::request_refresh();f.renderer.tick();CHECK(display_double::refreshes==1);
    f.renderer.tick();CHECK(display_double::refreshes==1);CHECK(display_double::timer_calls==3);
}
// Present callbacks may run while events are draining. Both ordinary and
// recovery frames must wait for the scheduler tick, coalescing invalidations.
void present_and_recovery_coalesce_until_the_scheduler_tick(){
    Fixture f;CHECK(f.renderer.initialize(8).ok());RenderFrame frame;frame.screen_instance_id=3;
    CHECK(f.renderer.present(frame).ok());CHECK(display_double::refreshes==0);
    display_double::request_refresh();CHECK(f.renderer.present(frame).ok());CHECK(display_double::refreshes==0);
    CHECK(f.renderer.present(frame).ok());CHECK(display_double::refreshes==0);
    f.renderer.tick();CHECK(display_double::refreshes==1);
    f.renderer.tick();CHECK(display_double::refreshes==1);
    display_double::request_refresh();f.renderer.recovery("Preparing",{});CHECK(display_double::refreshes==1);
    f.renderer.tick();CHECK(display_double::refreshes==2);
    f.renderer.tick();CHECK(display_double::refreshes==2);
}
// A requested strip height that internal DMA RAM cannot hold steps down by a quarter to the 8-row floor; below the floor initialization fails cleanly.
void recovery_catalogue_scrolls_and_keeps_back_visible(){
    using Kind=InputEvent::Kind;
    for(const bool round:{false,true}){
        const unsigned width=round?360:640, height=round?360:172;
        Fixture f("",width,height,round);
        CHECK(f.renderer.initialize(8).ok());
        const auto geometry=recovery_list_geometry(width,height,round);
        const std::vector<std::string> labels(30,"Offline interface fixture");
        std::optional<std::size_t> opened;
        double saved_scroll=0;
        unsigned back_count=0;
        auto open=[&](std::size_t selected,double scroll){opened=selected;saved_scroll=scroll;};
        auto back=[&]{++back_count;};
        auto send=[&](Kind kind,double x=0,double y=0){
            InputEvent event;event.kind=kind;event.id=1;event.x=x;event.y=y;
            CHECK(f.renderer.recovery_input(event));
        };
        f.renderer.recovery_list(labels,open,back,0,0);
        for(std::size_t row=1;row<labels.size();++row)send(Kind::focus_next);
        send(Kind::activate);
        CHECK(opened==labels.size()-1);
        CHECK(saved_scroll==geometry.scroll_limit(labels.size()));
        const auto last_row=geometry.row(*opened,saved_scroll);
        CHECK(last_row.y>=geometry.list.y);
        CHECK(last_row.y+last_row.height<=geometry.list.y+geometry.list.height);
        const auto restore=[&]{f.renderer.recovery_list(labels,open,back,*opened,saved_scroll);};
        f.renderer.recovery("Interface details",{{"Back to list",restore}},restore);
        send(Kind::back);
        opened.reset();
        const double x=geometry.list.x+12;
        const double y=geometry.list.y+geometry.list.height-23;
        send(Kind::pointer_down,x,y);
        send(Kind::pointer_up,x,y);
        CHECK(opened==labels.size()-1);
        opened.reset();
        const double end_scroll=saved_scroll;
        const double drag_start=geometry.list.y+12;
        send(Kind::pointer_down,x,drag_start);
        send(Kind::pointer_move,x,drag_start+60);
        send(Kind::pointer_up,x,drag_start+60);
        CHECK(!opened);
        send(Kind::pointer_down,x,y);
        send(Kind::pointer_up,x,y);
        CHECK(opened==labels.size()-3);
        CHECK(saved_scroll==end_scroll-60);
        send(Kind::pointer_down,geometry.back.x+12,geometry.back.y+12);
        send(Kind::pointer_up,geometry.back.x+12,geometry.back.y+12);
        CHECK(back_count==1);
        f.renderer.recovery_list({},open,back,0,0);
        send(Kind::activate);
        CHECK(back_count==2);
        f.renderer.recovery_list({"Only interface"},open,back,0,0);
        send(Kind::activate);
        CHECK(opened==0&&saved_scroll==0);
    }
}
void strip_buffers_shrink_to_the_available_dma_block(){
    const auto restore=[]{host_largest_free_block=8*1024*1024;};
    {Fixture f;CHECK(f.renderer.initialize(36).ok());CHECK(display_double::buffer_bytes==360*36*2);}
    {Fixture f;host_largest_free_block=20000;const bool ok=f.renderer.initialize(36).ok();restore();CHECK(ok);CHECK(display_double::buffer_bytes==360*27*2);CHECK(host_live_allocations.load()==f.baseline+2);}
    {Fixture f;host_largest_free_block=360*8*2-1;const auto status=f.renderer.initialize(36);restore();CHECK(status.code=="resource_limit");CHECK(host_live_allocations.load()==f.baseline);}
}
void flush_error_and_bounds_release_lvgl_once(){
    Fixture f;CHECK(f.renderer.initialize(8).ok());uint8_t pixels[2]={1,2};panel_double::draw_error=ESP_FAIL;f.flush({0,0,0,0},pixels);CHECK(!f.renderer.busy());CHECK(display_double::ready==1);CHECK(panel_double::draws==1);
    CHECK(f.renderer.completed_spi_bytes()==0);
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
    // Geometry is admitted where the frame is produced (frame_admission.hpp, render_pure.test.cpp); present keeps the node ceiling.
    frame.screen_instance_id=4;frame.nodes.clear();frame.nodes.resize(1025);CHECK(f.renderer.present(frame).code=="resource_limit");CHECK(f.renderer.input_owner(3,{}));
}
void late_images_and_retry() {
    AssetRetry retry;
    const auto busy=Status::failure("resource_limit","Asset cache pinned capacity");
    CHECK(retry.retry("a",busy,false,10));
    CHECK(!retry.retry("a",busy,false,11));
    CHECK(!retry.allowed("a",5010)&&retry.allowed("a",5011));
    retry.resolved("a");
    CHECK(!retry.retry("a",Status::failure("asset_digest_mismatch",""),false,20));
    CHECK(!retry.allowed("a",900000));
    retry.clear();
    CHECK(retry.allowed("a",30) && retry.empty());
    const auto io = Status::failure("content_io_error", "read failed");
    CHECK(retry.retry("photo",io,true,100));
    CHECK(!retry.retry("photo",io,true,101));
    CHECK(!retry.allowed("photo",5100) && retry.allowed("photo",5101));
    for (unsigned i=0; i<128; ++i)
        CHECK(!retry.retry(std::to_string(i),Status::failure("asset_format_unsupported",""),false,200));
    CHECK(retry.allowed("photo",201) && !retry.allowed("127",201));
    Fixture f;CHECK(f.renderer.initialize(8).ok());
    RenderFrame frame;frame.screen_instance_id=8;frame.revision=1;frame.viewport.width=frame.viewport.height=360;
    RenderNode node;node.id="image";node.asset=AssetReference{"demo","a"};node.bounds=node.clip={20,30,40,50};
    frame.nodes.push_back(node);
    auto shared=std::make_shared<const RenderFrame>(frame);
    CHECK(f.renderer.present(shared).ok());
    available_image=std::make_shared<AssetCache::Entry>();
    CHECK(f.renderer.present(shared).ok());
    CHECK(display_double::area_invalidations.size()==1);
    auto full=display_double::full_invalidations;
    available_image=std::make_shared<AssetCache::Entry>();
    ++frame.revision;
    CHECK(f.renderer.present(frame).ok());
    CHECK(display_double::full_invalidations==full+1);
    CHECK(available_image.use_count()==2);
    ++frame.revision;
    CHECK(f.renderer.present(frame).ok());
    CHECK(available_image.use_count()==2);
    CHECK(display_double::full_invalidations==full+1);
    auto extra=node;
    extra.id="second";
    frame.nodes.push_back(extra);
    ++frame.revision;
    CHECK(f.renderer.present(frame).ok());
    CHECK(available_image.use_count()==3);
    CHECK(display_double::full_invalidations==full+2);
    frame.nodes.pop_back();
    ++frame.revision;
    CHECK(f.renderer.present(frame).ok());
    CHECK(available_image.use_count()==2);
    CHECK(display_double::full_invalidations==full+3);
    frame.nodes.clear();
    ++frame.revision;
    CHECK(f.renderer.present(frame).ok());
    CHECK(available_image.use_count()==1);
    available_image.reset();
}
void partial_repaint_follows_engine_dirty_regions_only_for_consecutive_frames(){
    using dirty_bands::axs15231b_prefix;
    CHECK(axs15231b_prefix({},172,640).empty());
    CHECK(axs15231b_prefix({{0,642,10,5},{174,3,7,9}},172,640).empty());
    int rows=-1;
    const auto bar=axs15231b_prefix({{42,307.5,20,10},{1,15,12,10}},172,640,&rows);
    CHECK(rows==13);
    CHECK(axs15231b_prefix({{10,1,5,8}},172,640,&rows).y2==10 && rows==0);
    CHECK(axs15231b_prefix({{10,308.9,5,8}},172,640,&rows).y2==318 && rows==306);
    CHECK(axs15231b_prefix({},172,640,&rows).empty() && rows==0);
    CHECK(bar.x1==0&&bar.y1==0&&bar.x2==171&&bar.y2==319);
    CHECK(axs15231b_prefix({{10,638,2,8}},172,640).y2==639);
    Fixture f;CHECK(f.renderer.initialize(8).ok());
    RenderFrame a;a.screen_instance_id=7;a.revision=10;a.viewport.width=a.viewport.height=360;RenderNode node;node.id="test-only";node.bounds={0,0,5,5};node.clip=node.bounds;a.nodes.push_back(node);
    CHECK(f.renderer.present(a).ok());CHECK(display_double::full_invalidations==1&&display_double::area_invalidations.empty()); // nothing painted before: whole surface
    auto next=[&](uint64_t revision,std::vector<Rect> dirty){RenderFrame b=a;b.revision=revision;b.dirty_regions=std::move(dirty);return b;};
    // Consecutive revision of the same screen: only the engine's dirty rectangle (padded by 2 px for focus ring/antialiasing).
    CHECK(f.renderer.present(next(11,{{100,100,28,14}})).ok());CHECK(display_double::full_invalidations==1&&display_double::area_invalidations.size()==1);
    const auto area=display_double::area_invalidations.back();CHECK(area.x1==98&&area.y1==98&&area.x2==129&&area.y2==115);
    // Unchanged frame (no dirty regions) repaints nothing; an edge-hugging region is clamped to the viewport. A band is as wide as its
    // region plus the text that overhangs it (dirty_bands.hpp); CONFIG_SC_DISPLAY_FULL_WIDTH_BANDS restores full-width bands.
    CHECK(f.renderer.present(next(12,{})).ok());CHECK(display_double::full_invalidations==1&&display_double::area_invalidations.size()==1);
    CHECK(f.renderer.present(next(13,{{-5,-5,10,10},{350,350,40,40}})).ok());CHECK(display_double::area_invalidations.size()==3);
    CHECK(display_double::area_invalidations[1].x1==0&&display_double::area_invalidations[1].y1==0&&display_double::area_invalidations[1].x2==6&&display_double::area_invalidations[1].y2==6);
    CHECK(display_double::area_invalidations[2].x1==348&&display_double::area_invalidations[2].y1==348&&display_double::area_invalidations[2].x2==359&&display_double::area_invalidations[2].y2==359);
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
#if defined(SC_TEST_DIRECT_CAPTURE)
void keyboard_tracks_touches_without_repainting_until_release(){
    Fixture f;CHECK(f.renderer.initialize(8).ok());
    RenderFrame frame;frame.screen_instance_id=8;frame.revision=1;frame.viewport.width=frame.viewport.height=360;
    CHECK(f.renderer.present(frame).ok());
    CHECK(f.renderer.show_text_entry({},[](bool,std::string){}).ok());
    const auto view=f.renderer.entry_view();
    CHECK(!view.cells.empty());
    const auto first=std::find_if(view.cells.begin(),view.cells.end(),[](const auto& k){return k.label=="a";});
    CHECK(first!=view.cells.end());
    const auto &box=first->box;
    InputEvent event;event.x=box.x+1;event.y=box.y+1;
    auto send=[&](InputEvent::Kind kind){
        event.kind=kind;
        CHECK(f.renderer.entry_input(event,[]{CHECK(false);},[]{CHECK(false);}));
    };
    const auto before=display_double::full_invalidations;
    send(InputEvent::Kind::pointer_down);
    send(InputEvent::Kind::pointer_cancel);
    send(InputEvent::Kind::pointer_up);
    CHECK(f.renderer.entry_->draft().empty());
    send(InputEvent::Kind::pointer_down);
    CHECK(display_double::full_invalidations==before);
    send(InputEvent::Kind::pointer_up);
    CHECK(f.renderer.entry_->draft()=="a");
    CHECK(display_double::full_invalidations==before+1);
    f.renderer.cancel_host_text_entry();
}
// A direct-mode dirty rectangle still presents a complete framebuffer. Capture
// must become available only after that framebuffer's scan-out flip completes.
void direct_framebuffer_capture_waits_for_presented_frame(){
    Fixture f;CHECK(f.renderer.initialize(8).ok());
    std::vector<uint16_t> pixels(360*360,0x1234),live(360*360),frozen(360*360);
    std::vector<uint8_t> seen(360*360);
    pixels[359]=0xabcd;pixels.back()=0x9876;
    capture.attach(360,360,live.data(),frozen.data(),seen.data());
    f.renderer.direct_mode_=true;f.renderer.buffer_bytes_=pixels.size()*sizeof(uint16_t);
    f.flush({10,10,11,11},reinterpret_cast<uint8_t*>(pixels.data()));
    CHECK(capture.command("1 snapshot").find("not_ready")!=std::string::npos);
    f.renderer.flushes_done_.fetch_add(1);f.renderer.tick();
    CHECK(capture.command("2 snapshot").find("OK 1 360 360")!=std::string::npos);
    CHECK(capture.command("3 pixels 1 359 1").find("abcd")!=std::string::npos);
    CHECK(capture.command("4 pixels 1 129599 1").find("9876")!=std::string::npos);
    panel_double::draw_error=ESP_FAIL;
    f.flush({0,0,1,1},reinterpret_cast<uint8_t*>(pixels.data()));
    CHECK(capture.command("5 snapshot").find("not_ready")!=std::string::npos);
    panel_double::draw_error=ESP_OK;
}
// The interrupt can claim a flip just before the timeout, but publish its
// completion afterwards. The timeout must not manufacture a second completion.
void timeout_waits_for_claimed_interrupt_completion(){
    using namespace std::chrono;
    Fixture f;CHECK(f.renderer.initialize(8).ok());
    std::vector<uint16_t> pixels(360*360,0x1234),live(360*360),frozen(360*360);
    std::vector<uint8_t> seen(360*360);
    capture.attach(360,360,live.data(),frozen.data(),seen.data());
    f.renderer.direct_mode_=true;f.renderer.buffer_bytes_=pixels.size()*sizeof(uint16_t);
    f.flush({0,0,1,1},reinterpret_cast<uint8_t*>(pixels.data()));
    CHECK(f.renderer.flip_.on_frame()); // interrupt claimed the target; publication is delayed
    std::atomic<bool> returned{false};
    std::thread waiter([&]{display_double::display.wait(&display_double::display);returned.store(true);});
    {std::unique_lock<std::mutex> lock(f.renderer.flush_done_->mutex);f.renderer.flush_done_->changed.wait(lock,[&]{return f.renderer.flush_done_->waits>0;});}
    host_time_us.fetch_add(300000);
    std::this_thread::sleep_for(milliseconds(350));
    const bool returned_before_interrupt=returned.load();
    f.renderer.flushes_done_.fetch_add(1);xSemaphoreGive(f.renderer.flush_done_);
    waiter.join();
    CHECK(!returned_before_interrupt);
    f.flush({0,0,1,1},reinterpret_cast<uint8_t*>(pixels.data()));
    f.renderer.tick();CHECK(f.renderer.busy()); // no stale completion may retire this frame
    CHECK(f.renderer.flip_.on_frame());f.renderer.flushes_done_.fetch_add(1);f.renderer.tick();CHECK(!f.renderer.busy());
}
void timeout_cancels_unclaimed_flip_without_publishing_capture(){
    Fixture f;CHECK(f.renderer.initialize(8).ok());
    std::vector<uint16_t> pixels(360*360,0x1234),live(360*360),frozen(360*360);std::vector<uint8_t> seen(360*360);
    capture.attach(360,360,live.data(),frozen.data(),seen.data());
    f.renderer.direct_mode_=true;f.renderer.buffer_bytes_=pixels.size()*sizeof(uint16_t);
    f.flush({0,0,1,1},reinterpret_cast<uint8_t*>(pixels.data()));
    std::thread waiter([&]{display_double::display.wait(&display_double::display);});
    {std::unique_lock<std::mutex> lock(f.renderer.flush_done_->mutex);f.renderer.flush_done_->changed.wait(lock,[&]{return f.renderer.flush_done_->waits>0;});}
    host_time_us.fetch_add(300000);waiter.join();
    CHECK(capture.command("6 snapshot").find("not_ready")!=std::string::npos);
    CHECK(!f.renderer.flip_.on_frame());
    f.flush({0,0,1,1},reinterpret_cast<uint8_t*>(pixels.data()));f.renderer.tick();CHECK(f.renderer.busy());
    CHECK(f.renderer.flip_.on_frame());f.renderer.flushes_done_.fetch_add(1);f.renderer.tick();CHECK(!f.renderer.busy());
}
int main(){ { Fixture f; CHECK(f.renderer.initialize(8).ok()); f.renderer.frame_.reset(); CHECK(!f.renderer.alarm_overlay_visible());
    RenderFrame normal; CHECK(f.renderer.present(normal).ok());
    f.renderer.recovery_list({"one", "two"}, [](std::size_t, double){}, []{}, 1, 0);
    CHECK(f.renderer.recovery_list_.has_value());
    RenderFrame alarm; for (const auto *id : {"~alarm.backdrop", "~alarm.panel", "~alarm.title", "~alarm.reason", "~alarm.unlock", "~alarm.home"}) {
        RenderNode node; node.id=id; alarm.nodes.push_back(node);
    }
    CHECK(f.renderer.present(alarm).ok()); CHECK(f.renderer.recovery_list_.has_value());
    CHECK(f.renderer.present(normal).ok()); CHECK(f.renderer.recovery_visible_ && f.renderer.recovery_list_.has_value());
    CHECK(!f.renderer.present(std::shared_ptr<const RenderFrame>{}).ok()); } keyboard_tracks_touches_without_repainting_until_release();direct_framebuffer_capture_waits_for_presented_frame();timeout_waits_for_claimed_interrupt_completion();timeout_cancels_unclaimed_flip_without_publishing_capture();std::cout<<"direct framebuffer capture passed\n";}
#else
int main(){late_images_and_retry();recovery_catalogue_scrolls_and_keeps_back_visible();manufacturer_identity_selects_only_evidenced_tables();flush_wait_sleeps_on_the_transfer_semaphore();flush_completion_wakes_the_registered_task();refresh_request_renders_on_the_next_tick();present_and_recovery_coalesce_until_the_scheduler_tick();strip_buffers_shrink_to_the_available_dma_block();completion_returns_dma_ownership_on_ui_turn();flush_error_and_bounds_release_lvgl_once();detach_failure_retains_dma_and_retries_exact_owner();failed_initialization_and_frame_admission();partial_repaint_follows_engine_dirty_regions_only_for_consecutive_frames();std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_display\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
#endif
