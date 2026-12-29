// Actual LVGL9.2 software drawing and production render/present/editor/dialog.
// Headless attachment, asset lookup and unused board/storage teardown are explicit
// doubles. The pixel buffer is test output, never a physical display or menu.
#include "sc_platform/renderer.hpp"
#include "sc_platform/frame_admission.hpp"
#include "sc_platform/sd_fonts.hpp"
#include <algorithm>
#include <cstring>
#include <unity.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "test_home_png.hpp"
#include "test_font_fixture.hpp"
#include <esp_vfs.h>
#include <cerrno>
#include <sys/stat.h>
namespace { int font_allocations_before_failure = -1; }
extern "C" void *__real_lv_malloc(size_t size);
extern "C" void *__wrap_lv_malloc(size_t size) {
    if (font_allocations_before_failure == 0) {
        font_allocations_before_failure = -1;
        return nullptr;
    }
    if (font_allocations_before_failure > 0) --font_allocations_before_failure;
    return __real_lv_malloc(size);
}
using namespace smoothie_control;
using namespace smoothie_control::platform;

namespace {
constexpr int width=360,height=360;
std::vector<uint16_t> pixels;
unsigned flushes=0;
unsigned scheduled_refreshes=0;
unsigned long flushed_pixels=0;
std::shared_ptr<AssetCache::Entry> raster_fixture;
void capture(lv_display_t* display,const lv_area_t* area,uint8_t* source){
    const auto* words=reinterpret_cast<const uint16_t*>(source);
    for(int y=area->y1;y<=area->y2;++y){
        std::copy_n(words,area->x2-area->x1+1,pixels.begin()+y*lv_display_get_horizontal_resolution(display)+area->x1);
        words+=area->x2-area->x1+1;
    }
    ++flushes;flushed_pixels+=(unsigned long)(area->x2-area->x1+1)*(area->y2-area->y1+1);lv_display_flush_ready(display);
}
}
namespace smoothie_control::platform {
Status Board::shutdown(){return {};}
Status SdSelect::shutdown(){return {};}
Status Volume::unmount(){return {};}
std::shared_ptr<AssetCache::Entry> AssetCache::find(std::string_view,std::string_view){return raster_fixture;}
Status Renderer::initialize(unsigned lines){
    const int width=board_.profile().width,height=board_.profile().height;
    lv_init();lvgl_owned_=true;pixels.assign(width*height,0);flushes=0;scheduled_refreshes=0;
    buffer_bytes_=width*lines*2;first_=allocate_dma(buffer_bytes_);second_=allocate_dma(buffer_bytes_);
    if(!first_||!second_)return {"resource_limit","Headless test DMA buffers"};
    display_=lv_display_create(width,height);
    if(!display_)return {"resource_limit","Headless test LVGL display"};
    lv_display_set_color_format(display_,LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(display_,first_.get(),second_.get(),buffer_bytes_,LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(display_,capture);
    auto* screen=lv_display_get_screen_active(display_);
    lv_obj_set_style_bg_color(screen,lv_color_black(),0);lv_obj_set_style_bg_opa(screen,LV_OPA_COVER,0);
    surface_=lv_obj_create(screen);lv_obj_remove_style_all(surface_);lv_obj_set_pos(surface_,0,0);lv_obj_set_size(surface_,width,height);
    lv_obj_remove_flag(surface_,LV_OBJ_FLAG_SCROLLABLE);lv_obj_remove_flag(surface_,LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(surface_,&Renderer::draw,LV_EVENT_DRAW_MAIN,this);
    return {};
}
void Renderer::refresh_now(){if(refresh_requested_){refresh_requested_=false;++scheduled_refreshes;}}
void Renderer::tick(){refresh_now();lv_tick_inc(40);lv_timer_handler();}
Status Renderer::shutdown(){
    cancel_dialog();cancel_editor();frame_assets_.clear();frame_=std::make_shared<const RenderFrame>();assets_.clear();
    if(display_){lv_display_delete(display_);display_=nullptr;surface_=nullptr;}
    first_.reset();second_.reset();
    if(lvgl_owned_){lv_deinit();lvgl_owned_=false;}
    return {};
}
}
TEST_CASE("headless LVGL paints actual recovery shell without SD fonts", "[platform][render]"){
    BoardProfile profile;profile.width=width;profile.height=height;profile.id="virtual-recovery-fixture";
    Board board(profile);Volume store(board);AssetCache assets(store,1024);Diagnostics diagnostics;
    Renderer renderer(board,assets,diagnostics);
    TEST_ASSERT_FALSE(sd_fonts::loaded());
    TEST_ASSERT_TRUE(renderer.initialize(8).ok());
    renderer.recovery("SD content recovery failed.",{{"Retry",[]{}}});
    renderer.tick();
    TEST_ASSERT_GREATER_THAN_UINT(0,scheduled_refreshes);
    TEST_ASSERT_GREATER_THAN_UINT(0,flushes);
    TEST_ASSERT_GREATER_THAN_UINT(0,std::count_if(pixels.begin(),pixels.end(),[](uint16_t value){return value!=0;}));
    // Text and the retry affordance must both survive the circular mask.
    unsigned text_ink=0,choice_ink=0;
    for(int y=70;y<210;++y)for(int x=55;x<305;++x)text_ink+=pixels[y*width+x]!=0;
    for(int y=216;y<242;++y)for(int x=80;x<280;++x)choice_ink+=pixels[y*width+x]!=0;
    TEST_ASSERT_GREATER_THAN_UINT(0,text_ink);TEST_ASSERT_GREATER_THAN_UINT(0,choice_ink);
    // Exercise the exact Application admission boundary against real LVGL output.
    // The companion host test obtains this frame from actual pre-start core events.
    const auto recovery_pixels=pixels;
    RenderFrame pre_start;pre_start.viewport.width=width;pre_start.viewport.height=height;
    pre_start.dirty_regions.push_back({0,0,width,height});RuntimeSnapshot no_content;
    if(frame_admission::current_screen_owner(pre_start,no_content))
        TEST_ASSERT_TRUE(renderer.present(pre_start).ok());
    renderer.tick();
    TEST_ASSERT_TRUE(recovery_pixels==pixels);
    TEST_ASSERT_FALSE(frame_admission::current_screen_owner(pre_start,no_content));
    TEST_ASSERT_TRUE(renderer.shutdown().ok());
}
TEST_CASE("headless LVGL paints production color clipping and circle mask", "[platform][render]"){
    BoardProfile profile;profile.width=width;profile.height=height;Board board(profile);Volume store(board);AssetCache assets(store,1024);Diagnostics diagnostics;Renderer renderer(board,assets,diagnostics);
    TEST_ASSERT_TRUE(renderer.initialize(8).ok());
    RenderFrame frame;frame.screen_instance_id=1;frame.viewport.width=width;frame.viewport.height=height;
    RenderNode background;background.id="test-only-color";background.bounds={0,0,width,height};background.clip=background.bounds;background.style.background="#ff0000";background.interaction.enabled=true;frame.nodes.push_back(background);
    TEST_ASSERT_TRUE(renderer.present(frame).ok());TEST_ASSERT_EQUAL_UINT(0,scheduled_refreshes);
    frame.nodes[0].style.background="#00ff00";frame.revision=1;
    TEST_ASSERT_TRUE(renderer.present(frame).ok());TEST_ASSERT_EQUAL_UINT(0,scheduled_refreshes);
    renderer.tick();TEST_ASSERT_EQUAL_UINT(1,scheduled_refreshes);TEST_ASSERT_GREATER_THAN_UINT(0,flushes);
    TEST_ASSERT_EQUAL_HEX16(0x07e0,pixels[180*width+180]);TEST_ASSERT_EQUAL_HEX16(0x07e0,pixels[0]);
    frame.viewport.shape=Viewport::Shape::round;TEST_ASSERT_TRUE(renderer.present(frame).ok());renderer.tick();
    TEST_ASSERT_EQUAL_HEX16(0,pixels[0]);TEST_ASSERT_EQUAL_HEX16(0x07e0,pixels[180*width+180]);
    frame.viewport.shape=Viewport::Shape::rect;frame.nodes[0].clip={100,100,20,20};TEST_ASSERT_TRUE(renderer.present(frame).ok());renderer.tick();
    TEST_ASSERT_EQUAL_HEX16(0x07e0,pixels[110*width+110]);TEST_ASSERT_EQUAL_HEX16(0,pixels[90*width+90]);
    // Exercise evaluated component primitives through the production adapter.
    frame.nodes.clear();RenderNode vector;vector.id="evaluated-vector";vector.kind=PrimitiveKind::svg;
    vector.bounds={0,0,width,height};vector.clip=vector.bounds;vector.interaction.enabled=true;
    DrawPrimitive triangle;triangle.kind=DrawPrimitive::Kind::triangle;triangle.color="#00ff00";
    triangle.points={{30,30},{90,30},{60,90}};vector.draw.push_back(triangle);
    DrawPrimitive ellipse;ellipse.kind=DrawPrimitive::Kind::ellipse;ellipse.color="#0000ff";
    ellipse.x=150;ellipse.y=60;ellipse.rx=25;ellipse.ry=15;vector.draw.push_back(ellipse);
    DrawPrimitive ring;ring.kind=DrawPrimitive::Kind::ring;ring.color="#ffffff";
    ring.x=240;ring.y=60;ring.radius=25;ring.thickness=6;vector.draw.push_back(ring);
    DrawPrimitive gradient;gradient.kind=DrawPrimitive::Kind::gradient_rect;
    gradient.x=30;gradient.y=120;gradient.width=100;gradient.height=20;
    gradient.from="#ff0000";gradient.to="#0000ff";gradient.direction="horizontal";vector.draw.push_back(gradient);
    frame.nodes.push_back(vector);TEST_ASSERT_TRUE(renderer.present(frame).ok());renderer.tick();
    TEST_ASSERT_EQUAL_HEX16(0x07e0,pixels[45*width+60]);
    TEST_ASSERT_EQUAL_HEX16(0x001f,pixels[60*width+150]);
    TEST_ASSERT_EQUAL_HEX16(0,pixels[60*width+240]);
    TEST_ASSERT_NOT_EQUAL(0,pixels[60*width+263]);
    TEST_ASSERT_NOT_EQUAL(pixels[130*width+35],pixels[130*width+125]);
    auto metric=renderer.measure_text({"Measured text","body",180,"",1});TEST_ASSERT_TRUE(metric.ok);TEST_ASSERT_GREATER_THAN(0,metric.value.width);TEST_ASSERT_GREATER_THAN(0,metric.value.height);
    TEST_ASSERT_TRUE(renderer.shutdown().ok());pixels.clear();pixels.shrink_to_fit();
}

TEST_CASE("headless LVGL preserves icon size and centers antialiased button text", "[platform][render]"){
    BoardProfile profile;Board board(profile);Volume store(board);AssetCache assets(store,65536);Diagnostics diagnostics;Renderer renderer(board,assets,diagnostics);
    TEST_ASSERT_TRUE(renderer.initialize(8).ok());
    // A labelled test-only alpha mask, larger than its destination. It catches
    // the production source/destination double-scaling regression without PNG.
    Bytes alpha(96*96,255);
    raster_fixture=std::make_shared<AssetCache::Entry>();
    auto& image=raster_fixture->image;
    image.header.magic=LV_IMAGE_HEADER_MAGIC;image.header.cf=LV_COLOR_FORMAT_A8;
    image.header.w=96;image.header.h=96;image.header.stride=96;
    image.data=alpha.data();image.data_size=alpha.size();
    RenderFrame frame;frame.screen_instance_id=1;frame.viewport.width=width;frame.viewport.height=height;
    RenderNode icon;icon.id="test-alpha";icon.kind=PrimitiveKind::icon;
    icon.bounds={30,30,24,24};icon.clip={0,0,width,height};icon.asset=AssetReference{"test","alpha"};
    icon.interaction.enabled=true;icon.style.foreground="#ffffff";frame.nodes.push_back(icon);
    TEST_ASSERT_TRUE(renderer.present(frame).ok());renderer.tick();
    TEST_ASSERT_EQUAL_HEX16(0xffff,pixels[45*width+45]);
    TEST_ASSERT_EQUAL_HEX16(0,pixels[60*width+60]);
    unsigned covered=0;for(int y=30;y<54;++y)for(int x=30;x<54;++x)if(pixels[y*width+x])++covered;
    TEST_ASSERT_GREATER_THAN_UINT(450,covered);
    frame.nodes.clear();RenderNode button;button.id="test-button";button.kind=PrimitiveKind::button;
    button.bounds={80,100,200,60};button.clip={0,0,width,height};button.text="Center";
    button.interaction.enabled=true;button.style.background="#000000";button.style.foreground="#ffffff";
    frame.nodes.push_back(button);TEST_ASSERT_TRUE(renderer.present(frame).ok());renderer.tick();
    int left=280,right=80,top=160,bottom=100;unsigned intermediate=0;
    for(int y=100;y<160;++y)for(int x=80;x<280;++x){auto pixel=pixels[y*width+x];if(!pixel)continue;
        left=std::min(left,x);right=std::max(right,x);top=std::min(top,y);bottom=std::max(bottom,y);
        if(pixel!=0xffff)++intermediate;}
    TEST_ASSERT_INT_WITHIN(5,179,(left+right)/2);
    TEST_ASSERT_INT_WITHIN(6,129,(top+bottom)/2);
    TEST_ASSERT_GREATER_THAN_UINT(0,intermediate);
    // Font measurement and drawing select the same finite face set.
    ThemeTokens tokens;tokens.id="test-font";tokens.text["body"].size=18;renderer.theme_tokens(tokens);
    auto metrics=renderer.measure_text({"Center","body",200,"test-font",1});TEST_ASSERT_TRUE(metrics.ok);
    TEST_ASSERT_EQUAL(lv_font_montserrat_18.line_height,metrics.value.height); // No SD: use the compiled face matching the authored role.
    ESP_LOGI("sc_render_test","Decode authored home PNG; stack minimum %u",unsigned(uxTaskGetStackHighWaterMark(nullptr)));
    raster_fixture=std::make_shared<AssetCache::Entry>();
    auto& source=raster_fixture->source;source.header.magic=LV_IMAGE_HEADER_MAGIC;
    source.header.cf=LV_COLOR_FORMAT_RAW;source.data=test_home_png;source.data_size=sizeof(test_home_png);
    TEST_ASSERT_EQUAL(LV_RESULT_OK,lv_image_decoder_open(&raster_fixture->decoded,&source,nullptr));
    ESP_LOGI("sc_render_test","Authored home PNG decoded");
    raster_fixture->opened=true;TEST_ASSERT_NOT_NULL(raster_fixture->decoded.decoded);
    ESP_LOGI("sc_render_test","Converting decoded descriptor: %ux%u flags %u data %p",unsigned(raster_fixture->decoded.decoded->header.w),unsigned(raster_fixture->decoded.decoded->header.h),unsigned(raster_fixture->decoded.decoded->header.flags),raster_fixture->decoded.decoded->data);
    raster_fixture->use_decoded_image();
    ESP_LOGI("sc_render_test","Converted decoded descriptor");
    TEST_ASSERT_EQUAL(0,raster_fixture->image.header.flags&LV_IMAGE_FLAGS_ALLOCATED);
    frame.nodes[0].asset=AssetReference{"test","home.png"};
    frame.nodes.push_back(icon);ESP_LOGI("sc_render_test","Present authored PNG frame");
    TEST_ASSERT_TRUE(renderer.present(frame).ok());ESP_LOGI("sc_render_test","Paint authored PNG frame");renderer.tick();
    ESP_LOGI("sc_render_test","Painted authored PNG frame");
    unsigned ink=0,antialiased=0;
    for(int y=30;y<54;++y)for(int x=30;x<54;++x){auto pixel=pixels[y*width+x];if(pixel)++ink;if(pixel&&pixel!=0xffff)++antialiased;}
    TEST_ASSERT_GREATER_THAN_UINT(30,ink);TEST_ASSERT_LESS_THAN_UINT(450,ink);
    TEST_ASSERT_GREATER_THAN_UINT(0,antialiased);
    // Export actual production-renderer pixels for visual inspection. This is
    // a labelled test specimen, not an authored product screen.
    std::printf("SC_RENDER_PIXELS_BEGIN\n");
    for(int y=0;y<height;++y){
        std::printf("SC_RENDER_ROW %d",y);
        for(int x=0;x<width;){const auto color=pixels[y*width+x];int end=x+1;
            while(end<width&&pixels[y*width+end]==color)++end;
            std::printf(" %d:%04x",end-x,unsigned(color));x=end;}
        std::printf("\n");
    }
    std::printf("SC_RENDER_PIXELS_END\n");
    // Drop the fixture owner first; the renderer's frame pin then releases the
    // last decoder before lv_deinit. Production AssetCache follows this order.
    raster_fixture.reset();TEST_ASSERT_TRUE(renderer.shutdown().ok());pixels.clear();
}

TEST_CASE("narrow icon buttons preserve a readable single-line caption beside key hints", "[platform][render]"){
    BoardProfile profile;Board board(profile);Volume store(board);AssetCache assets(store,65536);Diagnostics diagnostics;Renderer renderer(board,assets,diagnostics);
    TEST_ASSERT_TRUE(renderer.initialize(8).ok());
    // Invisible icon isolates caption ink while exercising real image-group layout.
    Bytes transparent(96*96,0);raster_fixture=std::make_shared<AssetCache::Entry>();
    auto& image=raster_fixture->image;image.header.magic=LV_IMAGE_HEADER_MAGIC;
    image.header.cf=LV_COLOR_FORMAT_A8;image.header.w=96;image.header.h=96;image.header.stride=96;
    image.data=transparent.data();image.data_size=transparent.size();
    auto transparent_fixture=raster_fixture;
    Bytes opaque(96*96,255);
    auto opaque_fixture=std::make_shared<AssetCache::Entry>();
    opaque_fixture->image=image;
    opaque_fixture->image.data=opaque.data();
    ThemeTokens theme;theme.id="narrow-buttons";theme.text["body"].size=16;theme.text["body"].line_height=1;
    const char* captions[]={"Prepare","Settings","Back","Home"};
    for(unsigned index=0;index<4;++index){
        raster_fixture=transparent_fixture;
        RenderFrame frame;frame.revision=index*2+1;frame.screen_instance_id=1;frame.viewport.width=width;frame.viewport.height=height;frame.theme_tokens=std::make_shared<const ThemeTokens>(theme);
        // Test frames bypass core damage calculation: explicitly request the
        // repaint after changing caption/asset, rather than inspecting old ink.
        frame.dirty_regions={{80,100,111,44}};
        RenderNode button;button.id="narrow";button.kind=PrimitiveKind::button;
        const int button_width=index<2?111:79;
        button.bounds={80,100,double(button_width),44};button.clip={0,0,width,height};button.content_inset_right=24;
        button.text=captions[index];button.asset=AssetReference{"test","transparent"};button.interaction.enabled=true;
        button.style.background="#000000";button.style.foreground="#ffffff";frame.nodes.push_back(button);
        TEST_ASSERT_TRUE(renderer.present(frame).ok());renderer.tick();
        int top=144,bottom=99;unsigned ink=0;
        for(int y=100;y<144;++y)for(int x=80;x<80+button_width;++x)if(pixels[y*width+x]){top=std::min(top,y);bottom=std::max(bottom,y);++ink;}
        TEST_ASSERT_GREATER_THAN_UINT(10,ink);
        TEST_ASSERT_LESS_OR_EQUAL_INT(lv_font_montserrat_16.line_height,bottom-top+1);
        // Include the icon's actual raster footprint for group alignment. The
        // reserved hint gutter is excluded, just as it is in the browser's
        // content area. Allow glyph side bearings and integer pixel rounding.
        raster_fixture=opaque_fixture;
        ++frame.revision;
        TEST_ASSERT_TRUE(renderer.present(frame).ok());renderer.tick();
        int left=80+button_width,right=79;
        for(int y=100;y<144;++y)for(int x=80;x<80+button_width;++x)
            if(pixels[y*width+x]){left=std::min(left,x);right=std::max(right,x);}
        TEST_ASSERT_LESS_OR_EQUAL_INT(4,std::abs((left+right)-(160+button_width-24-1)));
        TEST_ASSERT_LESS_THAN_INT(80+button_width-24,right);
    }
    // Entry destruction drops LVGL decoder state, so all fixture references
    // must retire while LVGL is alive; the renderer releases its final pin.
    transparent_fixture.reset();opaque_fixture.reset();
    raster_fixture.reset();TEST_ASSERT_TRUE(renderer.shutdown().ok());pixels.clear();
}

// Middle-dot/dash/ellipsis coverage now comes from the SD font files (data/fonts); generate_sd_fonts.py verifies those glyphs, and the on-device screenshot checks cover rendering.

TEST_CASE("partial title repaint preserves every glyph across narrow damage regions", "[platform][render]"){
    BoardProfile profile;Board board(profile);Volume store(board);AssetCache assets(store,65536);Diagnostics diagnostics;Renderer renderer(board,assets,diagnostics);
    TEST_ASSERT_TRUE(renderer.initialize(8).ok());
    Bytes alpha(96*96,255);raster_fixture=std::make_shared<AssetCache::Entry>();
    auto& image=raster_fixture->image;image.header.magic=LV_IMAGE_HEADER_MAGIC;image.header.cf=LV_COLOR_FORMAT_A8;
    image.header.w=96;image.header.h=96;image.header.stride=96;image.data=alpha.data();image.data_size=alpha.size();
    ThemeTokens theme;theme.id="title-repaint";theme.text["body"].size=18;
    RenderFrame frame;frame.revision=1;frame.screen_instance_id=1;frame.viewport.width=width;frame.viewport.height=height;frame.theme_tokens=std::make_shared<const ThemeTokens>(theme);
    RenderNode title;title.id="title";title.kind=PrimitiveKind::text;title.text="Printer status";
    title.bounds={123,30,210,25};title.clip={0,0,width,height};title.interaction.enabled=true;
    title.style.foreground="#ffffff";frame.nodes.push_back(title);
    TEST_ASSERT_TRUE(renderer.present(frame).ok());renderer.tick();
    const auto title_reference=pixels;

    RenderNode icon;icon.id="title-icon";icon.kind=PrimitiveKind::icon;icon.bounds={98,31,16,16};
    icon.clip={0,0,width,height};icon.asset=AssetReference{"test","title-alpha"};icon.interaction.enabled=true;icon.style.foreground="#c7d2fe";
    frame.nodes.insert(frame.nodes.begin(),icon);
    RenderNode subtitle=title;subtitle.id="subtitle";subtitle.text="DEMO \xc2\xb7 No machine";subtitle.bounds={98,54,210,20};frame.nodes.push_back(subtitle);
    RenderNode button=title;button.id="menu";button.kind=PrimitiveKind::button;button.text="Settings";button.bounds={181,231,111,44};
    button.content_inset_right=24;button.asset=AssetReference{"test","title-alpha"};button.style.background="#30343a";frame.nodes.push_back(button);
    TEST_ASSERT_TRUE(renderer.present(frame).ok());renderer.tick();
    for(int y=30;y<54;++y)for(int x=123;x<333;++x)
        TEST_ASSERT_EQUAL_HEX16(title_reference[y*width+x],pixels[y*width+x]);
    const auto baseline=pixels;
    // A hint/animation can dirty only part of an otherwise unchanged title.
    // The painter must replay complete text layout under the dirty clip.
    for(const auto& damage:decltype(frame.dirty_regions){{100,28,48,28},{130,30,11,22},{149,32,20,18},{110,38,80,3}}){
        ++frame.revision;frame.dirty_regions={damage};
        TEST_ASSERT_TRUE(renderer.present(frame).ok());renderer.tick();
        TEST_ASSERT_EQUAL_MEMORY(baseline.data(),pixels.data(),baseline.size()*sizeof(uint16_t));
    }
    // A replacement screen must repaint the title completely even when its
    // supplied damage names only a small region from the previous scene.
    frame.screen_instance_id=2;++frame.revision;frame.nodes[1].text="Print from";
    TEST_ASSERT_TRUE(renderer.present(frame).ok());renderer.tick();
    const auto replacement=pixels;
    ++frame.revision;frame.dirty_regions={{100,28,48,28}};
    TEST_ASSERT_TRUE(renderer.present(frame).ok());renderer.tick();
    TEST_ASSERT_EQUAL_MEMORY(replacement.data(),pixels.data(),replacement.size()*sizeof(uint16_t));
    raster_fixture.reset();TEST_ASSERT_TRUE(renderer.shutdown().ok());pixels.clear();
}

// Gray level (6-bit green channel) of a white-on-black RGB565 pixel: 255 maps to 63, so the source alpha a gives about a/4.
static int gray6(uint16_t pixel){return (pixel>>5)&0x3f;}
static RenderNode decoration_node(const char* id,Rect bounds,std::vector<DrawPrimitive> draw){
    // Exactly what the engine emits for ~hint.* / ~more.* nodes: disabled, non-interactive, presentation-only canvases.
    RenderNode node;node.id=id;node.kind=PrimitiveKind::canvas;node.bounds=bounds;node.clip=bounds;node.decoration=true;
    node.style.foreground="#ffffff";node.style.background="#00000000";node.interaction.enabled=false;node.a11y.role="presentation";node.draw=std::move(draw);return node;
}
static DrawPrimitive rounded(double x,double y,double w,double h,double radius,const char* color){DrawPrimitive p;p.kind=DrawPrimitive::Kind::rounded_rect;p.x=x;p.y=y;p.width=w;p.height=h;p.radius=radius;p.color=color;return p;}
static DrawPrimitive chevron(double cx,double cy,const char* color){DrawPrimitive p;p.kind=DrawPrimitive::Kind::polyline;p.points={{cx-4,cy+2},{cx,cy-2},{cx+4,cy+2}};p.width=2;p.color=color;return p;}

TEST_CASE("headless LVGL paints engine decorations with exact alpha and bounded partial repaint", "[platform][render][controls]"){
    BoardProfile profile;profile.width=width;profile.height=height;Board board(profile);Volume store(board);AssetCache assets(store,1024);Diagnostics diagnostics;Renderer renderer(board,assets,diagnostics);
    TEST_ASSERT_TRUE(renderer.initialize(8).ok());
    RenderFrame frame;frame.screen_instance_id=1;frame.revision=1;frame.viewport.width=width;frame.viewport.height=height;
    // Key hint cap: 24 px rounded square, 0x38 alpha, over the black screen. Disabled-control dimming (x0.5) must not apply.
    frame.nodes.push_back(decoration_node("~hint.test",{20,20,24,24},{rounded(0,0,24,24,6,"#ffffff38")}));
    // Triangle glyph with 0xb3 alpha.
    DrawPrimitive triangle;triangle.kind=DrawPrimitive::Kind::triangle;triangle.color="#ffffffb3";triangle.points={{12,2},{2,22},{22,22}};
    frame.nodes.push_back(decoration_node("~hint.triangle",{100,20,24,24},{triangle}));
    // Ring half, 180..360 degrees clockwise from +x on a y-down plane: the upper half only (encoder clockwise hint).
    DrawPrimitive ring;ring.kind=DrawPrimitive::Kind::ring;ring.x=30;ring.y=30;ring.radius=25;ring.thickness=6;ring.color="#ffffffff";ring.start_angle=180;ring.end_angle=360;ring.has_angles=true;
    frame.nodes.push_back(decoration_node("~hint.ring",{200,20,60,60},{ring}));
    // Scroll-more indicator: translucent pill with a brighter chevron.
    frame.nodes.push_back(decoration_node("~more.test.bottom",{300,20,28,14},{rounded(0,0,28,14,5,"#ffffff59"),chevron(14,7,"#ffffffb3")}));
    TEST_ASSERT_TRUE(renderer.present(frame).ok());renderer.tick();
    const int hint=gray6(pixels[32*width+32]);
    TEST_ASSERT_GREATER_OR_EQUAL_INT(12,hint);TEST_ASSERT_LESS_OR_EQUAL_INT(16,hint); // 0x38/4 = 14, halved would be 7
    TEST_ASSERT_EQUAL_HEX16(0,pixels[10*width+10]);
    const int glyph=gray6(pixels[36*width+112]);
    TEST_ASSERT_GREATER_OR_EQUAL_INT(42,glyph);TEST_ASSERT_LESS_OR_EQUAL_INT(46,glyph); // 0xb3/4 = 44, halved would be 22
    TEST_ASSERT_EQUAL_HEX16(0,pixels[22*width+102]); // outside the triangle
    TEST_ASSERT_GREATER_OR_EQUAL_INT(55,gray6(pixels[28*width+230])); // ring centre (230,50): upper arc at radius 22 is lit
    TEST_ASSERT_EQUAL_HEX16(0,pixels[72*width+230]); // lower half stays dark
    TEST_ASSERT_EQUAL_HEX16(0,pixels[50*width+230]); // hollow centre
    const int pill=gray6(pixels[22*width+305]);
    TEST_ASSERT_GREATER_OR_EQUAL_INT(20,pill);TEST_ASSERT_LESS_OR_EQUAL_INT(24,pill); // 0x59/4 = 22
    int brightest=0;for(int y=24;y<32;++y)for(int x=308;x<321;++x)brightest=std::max(brightest,gray6(pixels[y*width+x]));
    TEST_ASSERT_GREATER_THAN_INT(pill+8,brightest); // the chevron is drawn above the pill
    // Partial repaint: move the pill by 3 px in the next consecutive revision and let the engine's dirty rectangle drive the repaint.
    auto changed=frame;changed.revision=2;
    changed.nodes[3]=decoration_node("~more.test.bottom",{300,23,28,14},{rounded(0,0,28,14,5,"#ffffff59"),chevron(14,7,"#ffffffb3")});
    changed.dirty_regions={{300,20,28,17}};
    flushed_pixels=0;TEST_ASSERT_TRUE(renderer.present(changed).ok());renderer.tick();
    const auto partial_pixels=flushed_pixels;const auto partial=pixels;
    TEST_ASSERT_LESS_THAN_UINT(width*height/8,partial_pixels); // bounded: a few thousand pixels, not the 129600 of a full repaint
    TEST_ASSERT_GREATER_THAN_UINT(0,partial_pixels);
    // The same scene forced through a full repaint (revision gap) must match the partial result pixel for pixel.
    auto full=changed;full.revision=9;full.dirty_regions.clear();
    flushed_pixels=0;TEST_ASSERT_TRUE(renderer.present(full).ok());renderer.tick();
    TEST_ASSERT_GREATER_THAN_UINT(width*height/2,flushed_pixels);
    TEST_ASSERT_TRUE(partial==pixels);
    TEST_ASSERT_TRUE(renderer.shutdown().ok());pixels.clear();pixels.shrink_to_fit();
}

// A rejected machine request is simulated as presentation-only frame data; no machine or transport exists here.
TEST_CASE("removing a request notification restores the underlying pixels", "[platform][render][toast]"){
    BoardProfile profile;profile.width=width;profile.height=height;Board board(profile);Volume store(board);AssetCache assets(store,1024);Diagnostics diagnostics;Renderer renderer(board,assets,diagnostics);
    TEST_ASSERT_TRUE(renderer.initialize(8).ok());
    RenderFrame frame;frame.screen_instance_id=1;frame.revision=1;frame.viewport.width=width;frame.viewport.height=height;
    RenderNode background;background.id="background";background.kind=PrimitiveKind::container;background.bounds={0,0,width,height};background.clip=background.bounds;background.style.background="#234567";frame.nodes.push_back(background);
    TEST_ASSERT_TRUE(renderer.present(frame).ok());renderer.tick();const auto clean=pixels;
    RenderNode toast;toast.id="~toast.0.box";toast.kind=PrimitiveKind::container;toast.bounds={120,140,130,30};toast.clip=toast.bounds;toast.decoration=true;toast.interaction.enabled=false;toast.style.background="#ffffff";toast.style.border_color="#ff0000";toast.style.border_width=3;toast.style.opacity=0.3;toast.style.radius=15;
    frame.revision=2;frame.dirty_regions={toast.bounds};frame.nodes.push_back(toast);
    TEST_ASSERT_TRUE(renderer.present(frame).ok());renderer.tick();TEST_ASSERT_TRUE(clean!=pixels);
    // At the pill's midline the red border and translucent white fill must both paint over the background.
    const auto border=pixels[155*width+121],fill=pixels[155*width+140];
    TEST_ASSERT_TRUE(border!=clean[155*width+121]);TEST_ASSERT_TRUE(fill!=clean[155*width+140]);
    TEST_ASSERT_GREATER_THAN_INT((border>>5)&63,((border>>11)&31)*2);
    TEST_ASSERT_GREATER_THAN_INT((border>>5)&63,(fill>>5)&63);
    frame.revision=3;frame.nodes.pop_back();frame.dirty_regions={toast.bounds};flushed_pixels=0;
    TEST_ASSERT_TRUE(renderer.present(frame).ok());renderer.tick();const auto partial=pixels;
    TEST_ASSERT_GREATER_THAN_UINT(0,flushed_pixels);TEST_ASSERT_LESS_THAN_UINT(width*height/4,flushed_pixels);
    TEST_ASSERT_TRUE(clean==partial);
    frame.revision=9;frame.dirty_regions.clear();TEST_ASSERT_TRUE(renderer.present(frame).ok());renderer.tick();
    TEST_ASSERT_TRUE(partial==pixels);
    TEST_ASSERT_TRUE(renderer.shutdown().ok());pixels.clear();pixels.shrink_to_fit();
}

// ---- Themed painter, wrapped text, pie arcs, closed outlines and anchored canvas text (production LVGL pixels) ----
namespace {
struct Ink{int left=1<<20,top=1<<20,right=-1,bottom=-1;unsigned count=0;bool any()const{return count>0;}};
Ink ink_in(int x0,int y0,int x1,int y1){
    Ink ink;
    for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x)if(pixels[y*width+x]){
        ink.left=std::min(ink.left,x);ink.right=std::max(ink.right,x);ink.top=std::min(ink.top,y);ink.bottom=std::max(ink.bottom,y);++ink.count;}
    return ink;
}
RenderNode text_node(const char* id,Rect bounds,const char* text){
    RenderNode node;node.id=id;node.kind=PrimitiveKind::text;node.bounds=bounds;node.clip={0,0,width,height};node.text=text;
    node.interaction.enabled=true;node.style.foreground="#ffffff";node.style.background="#00000000";return node;
}
RenderFrame fresh_frame(unsigned revision){
    RenderFrame frame;frame.screen_instance_id=1;frame.revision=revision;frame.viewport.width=width;frame.viewport.height=height;return frame;
}
}

TEST_CASE("headless LVGL breaks, clamps, ellipsizes and aligns authored text like its measurement", "[platform][render][text]"){
    BoardProfile profile;profile.width=width;profile.height=height;Board board(profile);Volume store(board);AssetCache assets(store,1024);Diagnostics diagnostics;Renderer renderer(board,assets,diagnostics);
    TEST_ASSERT_TRUE(renderer.initialize(8).ok());
    const char* sentence="one two three four five six seven eight";
    const double line_height=lv_font_montserrat_14.line_height;
    // Measurement: the wrapped box is several lines tall and reports the line count and pitch it used.
    auto wrapped=renderer.measure_text({sentence,"body",100,"",1,std::string("word"),std::nullopt});
    TEST_ASSERT_TRUE(wrapped.ok);TEST_ASSERT_TRUE(wrapped.value.lines.has_value());TEST_ASSERT_TRUE(wrapped.value.line_height.has_value());
    TEST_ASSERT_TRUE(*wrapped.value.lines>=3);TEST_ASSERT_TRUE(wrapped.value.width<=100.0);
    TEST_ASSERT_TRUE(*wrapped.value.line_height==line_height);
    TEST_ASSERT_TRUE(*wrapped.value.lines*line_height==wrapped.value.height);
    // max_lines clamps the box but still reports every line the text needs.
    auto clamped=renderer.measure_text({sentence,"body",100,"",1,std::string("word"),std::size_t(2)});
    TEST_ASSERT_TRUE(clamped.ok);TEST_ASSERT_TRUE(*wrapped.value.lines==*clamped.value.lines);TEST_ASSERT_TRUE(2*line_height==clamped.value.height);
    // `none` is one line however narrow the box.
    auto single=renderer.measure_text({sentence,"body",20,"",1,std::string("none"),std::nullopt});
    TEST_ASSERT_TRUE(single.ok);TEST_ASSERT_TRUE(*single.value.lines==1);TEST_ASSERT_TRUE(line_height==single.value.height);
    // Legacy text (no wrap, no max_lines) keeps LVGL's native measurement and reports no line data.
    auto legacy=renderer.measure_text({"Legacy","body",200,"",1});
    TEST_ASSERT_TRUE(legacy.ok);TEST_ASSERT_FALSE(legacy.value.lines.has_value());TEST_ASSERT_FALSE(legacy.value.line_height.has_value());

    auto frame=fresh_frame(1);
    auto a=text_node("wrapped",{20,20,100,wrapped.value.height},sentence);a.text_wrap="word";frame.nodes.push_back(a);
    auto b=text_node("ellipsized",{20,150,100,line_height},sentence);b.text_wrap="word";b.text_max_lines=1;b.text_overflow="ellipsis";frame.nodes.push_back(b);
    auto c=text_node("centered",{20,200,200,line_height},"Hi");c.text_wrap="word";c.text_align="center";frame.nodes.push_back(c);
    auto d=text_node("ended",{20,240,200,line_height},"Hi");d.text_wrap="word";d.text_align="end";frame.nodes.push_back(d);
    auto e=text_node("started",{20,280,200,line_height},"Hi");e.text_wrap="word";frame.nodes.push_back(e);
    TEST_ASSERT_TRUE(renderer.present(frame).ok());renderer.tick();
    // Wrapped: ink on every line, never wider than the box, never taller than the measured height.
    const auto block=ink_in(0,0,width-1,140);
    TEST_ASSERT_TRUE(block.any());TEST_ASSERT_GREATER_OR_EQUAL_INT(20,block.left);TEST_ASSERT_LESS_OR_EQUAL_INT(120,block.right);
    TEST_ASSERT_GREATER_THAN_INT(int(20+line_height*(*wrapped.value.lines-1)),block.bottom);
    TEST_ASSERT_LESS_OR_EQUAL_INT(int(20+wrapped.value.height),block.bottom+1);
    // Ellipsized: one line only, inside the box, with ink where the dots end the line.
    const auto dots=ink_in(0,145,width-1,195);
    TEST_ASSERT_TRUE(dots.any());TEST_ASSERT_LESS_OR_EQUAL_INT(120,dots.right);TEST_ASSERT_LESS_OR_EQUAL_INT(int(150+line_height),dots.bottom+1);
    TEST_ASSERT_GREATER_THAN_INT(60,dots.right-dots.left); // the line is filled up to the dots, not abandoned short
    // Alignment: centre, end and start place the same word at different offsets.
    const auto mid=ink_in(0,198,width-1,230),end=ink_in(0,238,width-1,270),start=ink_in(0,278,width-1,320);
    TEST_ASSERT_TRUE(mid.any()&&end.any()&&start.any());
    TEST_ASSERT_INT_WITHIN(6,120,(mid.left+mid.right)/2);
    TEST_ASSERT_GREATER_OR_EQUAL_INT(208,end.right);TEST_ASSERT_LESS_OR_EQUAL_INT(221,end.right);
    TEST_ASSERT_LESS_OR_EQUAL_INT(24,start.left);
    TEST_ASSERT_TRUE(renderer.shutdown().ok());pixels.clear();pixels.shrink_to_fit();
}

TEST_CASE("headless LVGL draws arcs as pies, closes polylines and anchors canvas text", "[platform][render][canvas]"){
    BoardProfile profile;profile.width=width;profile.height=height;Board board(profile);Volume store(board);AssetCache assets(store,1024);Diagnostics diagnostics;Renderer renderer(board,assets,diagnostics);
    TEST_ASSERT_TRUE(renderer.initialize(8).ok());
    auto frame=fresh_frame(1);
    RenderNode canvas;canvas.id="canvas";canvas.kind=PrimitiveKind::canvas;canvas.bounds={0,0,width,height};canvas.clip=canvas.bounds;
    canvas.interaction.enabled=true;canvas.style.foreground="#ffffff";canvas.style.background="#00000000";
    auto arc=[](double x,double y,double radius,double from,double to){DrawPrimitive p;p.kind=DrawPrimitive::Kind::arc;p.x=x;p.y=y;p.radius=radius;p.start_angle=from;p.end_angle=to;p.color="#ffffff";return p;};
    canvas.draw.push_back(arc(60,100,30,0,90));    // clockwise quarter towards +y: the lower right
    canvas.draw.push_back(arc(160,100,30,0,-90));  // counter-clockwise quarter towards -y: the upper right
    DrawPrimitive outline;outline.kind=DrawPrimitive::Kind::polyline;outline.points={{220,70},{280,70},{280,130},{220,130}};
    outline.closed=true;outline.width=2;outline.color="#ffffff";canvas.draw.push_back(outline);
    DrawPrimitive inherited;inherited.kind=DrawPrimitive::Kind::rect;inherited.x=300;inherited.y=80;inherited.width=20;inherited.height=20; // no colour: the node foreground
    canvas.draw.push_back(inherited);
    auto label=[](double x,double y,const char* anchor,const char* baseline){DrawPrimitive p;p.kind=DrawPrimitive::Kind::text;p.x=x;p.y=y;p.text="HI";p.anchor=anchor;p.baseline=baseline;p.color="#ffffff";return p;};
    canvas.draw.push_back(label(100,200,"middle","top"));
    canvas.draw.push_back(label(260,260,"start",""));
    canvas.draw.push_back(label(100,320,"end","bottom"));
    frame.nodes.push_back(canvas);
    TEST_ASSERT_TRUE(renderer.present(frame).ok());renderer.tick();
    // Pie: filled to the centre, only the swept quadrant.
    TEST_ASSERT_NOT_EQUAL(0,pixels[110*width+68]);TEST_ASSERT_NOT_EQUAL(0,pixels[118*width+78]);
    TEST_ASSERT_EQUAL_HEX16(0,pixels[90*width+50]);TEST_ASSERT_EQUAL_HEX16(0,pixels[110*width+50]);TEST_ASSERT_EQUAL_HEX16(0,pixels[90*width+70]);
    // Negative sweep: the quadrant above and to the right of the centre, not three quarters of a turn.
    TEST_ASSERT_NOT_EQUAL(0,pixels[90*width+168]);TEST_ASSERT_NOT_EQUAL(0,pixels[82*width+178]);
    TEST_ASSERT_EQUAL_HEX16(0,pixels[110*width+170]);TEST_ASSERT_EQUAL_HEX16(0,pixels[90*width+150]);TEST_ASSERT_EQUAL_HEX16(0,pixels[110*width+150]);
    // Closed polyline: the closing edge (x=220) exists and the interior stays empty.
    const auto closing=ink_in(218,90,222,110);
    TEST_ASSERT_TRUE(closing.any());
    TEST_ASSERT_EQUAL_HEX16(0,pixels[100*width+250]);
    // A primitive with no colour is drawn in the node foreground.
    TEST_ASSERT_EQUAL_HEX16(0xffff,pixels[90*width+310]);
    // Canvas text: `middle` centres on x, `top` starts the line box at y.
    const auto top=ink_in(40,190,160,230);
    TEST_ASSERT_TRUE(top.any());TEST_ASSERT_INT_WITHIN(5,100,(top.left+top.right)/2);
    TEST_ASSERT_GREATER_OR_EQUAL_INT(200,top.top);TEST_ASSERT_LESS_OR_EQUAL_INT(207,top.top);
    // Default baseline: y is the alphabetic baseline, so capital letters end on it.
    const auto alphabetic=ink_in(240,230,340,280);
    TEST_ASSERT_TRUE(alphabetic.any());TEST_ASSERT_GREATER_OR_EQUAL_INT(258,alphabetic.bottom);TEST_ASSERT_LESS_OR_EQUAL_INT(261,alphabetic.bottom);
    TEST_ASSERT_LESS_OR_EQUAL_INT(263,alphabetic.left);TEST_ASSERT_GREATER_OR_EQUAL_INT(258,alphabetic.left);
    // `end` + `bottom`: the line ends at x and its box ends at y.
    const auto bottom=ink_in(40,290,160,340);
    TEST_ASSERT_TRUE(bottom.any());TEST_ASSERT_GREATER_OR_EQUAL_INT(96,bottom.right);TEST_ASSERT_LESS_OR_EQUAL_INT(101,bottom.right);
    TEST_ASSERT_LESS_OR_EQUAL_INT(320,bottom.bottom);
    TEST_ASSERT_TRUE(renderer.shutdown().ok());pixels.clear();pixels.shrink_to_fit();
}

TEST_CASE("headless LVGL colours components from the theme and paints no surface nobody authored", "[platform][render][theme]"){
    BoardProfile profile;profile.width=width;profile.height=height;Board board(profile);Volume store(board);AssetCache assets(store,1024);Diagnostics diagnostics;Renderer renderer(board,assets,diagnostics);
    TEST_ASSERT_TRUE(renderer.initialize(8).ok());
    ThemeTokens tokens;tokens.id="themed";tokens.colors={{"foreground","#ffffff"},{"background","#000000"},{"surface","#000000"},{"accent","#ff0000"},{"raised","#0000ff"}};
    auto frame=fresh_frame(1);frame.theme_tokens=std::make_shared<const ThemeTokens>(tokens);
    RenderNode progress;progress.id="progress";progress.kind=PrimitiveKind::progress;progress.bounds={20,20,200,12};progress.clip={0,0,width,height};
    progress.interaction.enabled=true;progress.style.foreground="#ffffff";progress.style.background="#00000000";progress.value=JsonValue(0.5);
    frame.nodes.push_back(progress);
    // A container with no authored surface paints nothing: no kind-gated box behind it.
    RenderNode bare;bare.id="bare";bare.kind=PrimitiveKind::container;bare.bounds={20,60,100,40};bare.clip={0,0,width,height};bare.interaction.enabled=true;
    bare.style.foreground="#ffffff";bare.style.background="#00000000";frame.nodes.push_back(bare);
    RenderNode disc;disc.id="plain-button";disc.kind=PrimitiveKind::button;disc.bounds={20,110,100,30};disc.clip={0,0,width,height};disc.text="Go";
    disc.interaction.enabled=true;disc.style.foreground="#ffffff";disc.style.background="#00000000";frame.nodes.push_back(disc);
    TEST_ASSERT_TRUE(renderer.present(frame).ok());renderer.tick();
    TEST_ASSERT_EQUAL_HEX16(0xf800,pixels[26*width+40]);  // fill: the theme accent
    TEST_ASSERT_EQUAL_HEX16(0x001f,pixels[26*width+200]); // track: the theme's raised surface
    TEST_ASSERT_FALSE(ink_in(0,55,width-1,105).any());    // the bare container left the black screen alone
    const auto go=ink_in(0,105,width-1,145);
    TEST_ASSERT_TRUE(go.any());TEST_ASSERT_GREATER_OR_EQUAL_INT(20,go.left);TEST_ASSERT_LESS_OR_EQUAL_INT(120,go.right); // only the caption, no box
    TEST_ASSERT_LESS_THAN_UINT(900,go.count);
    // Another theme recolours the same frame without touching the node data.
    tokens.id="themed-2";tokens.colors["accent"]="#00ff00";tokens.colors["raised"]="#ff00ff";
    frame.theme_tokens=std::make_shared<const ThemeTokens>(tokens);frame.revision=9;frame.dirty_regions.clear();
    TEST_ASSERT_TRUE(renderer.present(frame).ok());renderer.tick();
    TEST_ASSERT_EQUAL_HEX16(0x07e0,pixels[26*width+40]);TEST_ASSERT_EQUAL_HEX16(0xf81f,pixels[26*width+200]);
    TEST_ASSERT_TRUE(renderer.shutdown().ok());pixels.clear();pixels.shrink_to_fit();
}

TEST_CASE("missing SD fonts fail admission while compiled recovery remains usable", "[platform][render][fonts]"){
    const auto missing=sd_fonts::load("/absent-sd-fonts");
    TEST_ASSERT_FALSE(missing.ok());
    TEST_ASSERT_EQUAL_STRING("data_missing", missing.code.c_str());
    TEST_ASSERT_FALSE(sd_fonts::loaded());
    const auto* recovery=sd_fonts::fallback();
    TEST_ASSERT_NOT_NULL(recovery);
    TEST_ASSERT_NOT_NULL(recovery->fallback);
    lv_font_glyph_dsc_t middle_dot{};
    TEST_ASSERT_TRUE(recovery->fallback->get_glyph_dsc(recovery->fallback,&middle_dot,0x00b7,' '));
    TEST_ASSERT_GREATER_THAN(0,middle_dot.box_w);
    TEST_ASSERT_GREATER_THAN(0,middle_dot.box_h);
}

TEST_CASE("file names use equal advances for narrow and wide letters", "[platform][render][fonts]") {
    const auto *font = sd_fonts::face(15, true);
    lv_font_glyph_dsc_t narrow{}, wide{};
    TEST_ASSERT_TRUE(lv_font_get_glyph_dsc(font, &narrow, 'i', 'W'));
    TEST_ASSERT_TRUE(lv_font_get_glyph_dsc(font, &wide, 'W', 'i'));
    TEST_ASSERT_GREATER_THAN(0, narrow.adv_w);
    TEST_ASSERT_EQUAL_UINT(narrow.adv_w, wide.adv_w);
}

TEST_CASE("compiled recovery Montserrat faces retain their symbol fallbacks", "[platform][render][fonts]"){
    constexpr double sizes[]={12,14,16,18,20,22,24,28,32};
    int32_t previous_height=0;
    for(const auto size:sizes){
        const auto* face=sd_fonts::face(size);
        TEST_ASSERT_NOT_NULL(face);
        TEST_ASSERT_GREATER_THAN(previous_height,face->line_height);
        previous_height=face->line_height;
        TEST_ASSERT_NOT_NULL(face->fallback);
        for(const uint32_t code:{0x00b7u,0x25b8u,0x25beu}){
            lv_font_glyph_dsc_t glyph{};
            TEST_ASSERT_TRUE(face->fallback->get_glyph_dsc(face->fallback,&glyph,code,' '));
            TEST_ASSERT_GREATER_THAN(0,glyph.box_w);
            TEST_ASSERT_GREATER_THAN(0,glyph.box_h);
        }
        TEST_ASSERT_NOT_NULL(face->fallback->get_glyph_bitmap);
    }
}

namespace {
std::vector<uint8_t> font_file;
size_t font_position = 0;
int corrupt_font_case = 0;
int font_open(const char* path, int, int) {
    constexpr int sizes[]={12,14,16,18,20,22,24,28,32};
    for(size_t i=0;i<sizeof(sizes)/sizeof(sizes[0]);++i){
        const auto expected=std::string("/data/fonts/montserrat-")+std::to_string(sizes[i])+".bin";
        if(path!=expected) continue;
        // Reuse one actual generated face to fit the small SDK test partition.
        font_file.assign(font_12,font_12+sizeof(font_12));
        font_file[14]=uint8_t(sizes[i]); font_file[15]=0;
        if(corrupt_font_case && i==0){
            const auto read32=[](size_t at){return size_t(font_file[at]) | size_t(font_file[at+1])<<8 |
                                                   size_t(font_file[at+2])<<16 | size_t(font_file[at+3])<<24;};
            const size_t cmap=48,loca=cmap+read32(cmap),glyf=loca+read32(loca);
            const size_t kern=glyf+read32(glyf);
            switch(corrupt_font_case){
            case 1: font_file[cmap+22]=0xff; font_file[cmap+23]=0xff; break; // glyph id
            case 2: for(size_t j=0;j<4;++j)font_file[loca+8+j]=0xff; break; // count overflow
            case 3: for(size_t j=0;j<4;++j)font_file[loca+16+j]=0; break; // reversed glyph offset
            case 4: font_file[kern+16]=0xff; break; // class beyond table
            case 5: font_file.pop_back(); break; // truncated table
            }
        }
        font_position=0;return 0;
    }
    errno=ENOENT;return -1;
}
ssize_t font_read(int,void* out,size_t size){
    const size_t amount=std::min(size,font_file.size()-font_position);
    std::memcpy(out,font_file.data()+font_position,amount);font_position+=amount;return amount;
}
off_t font_seek(int,off_t offset,int whence){
    const off_t base=whence==SEEK_SET?0:whence==SEEK_CUR?off_t(font_position):off_t(font_file.size());
    const off_t next=base+offset;
    if(next<0 || size_t(next)>font_file.size()){errno=EINVAL;return -1;}
    font_position=size_t(next);return next;
}
int font_close(int){return 0;}
int font_stat(int,struct stat* out){std::memset(out,0,sizeof(*out));out->st_mode=S_IFREG|0444;out->st_size=font_file.size();return 0;}
}
TEST_CASE("corrupt SD font mappings recover before valid fonts load", "[platform][render][fonts]"){
    lv_init();esp_vfs_t vfs{};vfs.flags=ESP_VFS_FLAG_DEFAULT;
    vfs.open=font_open;vfs.read=font_read;vfs.lseek=font_seek;vfs.close=font_close;vfs.fstat=font_stat;
    TEST_ASSERT_EQUAL(ESP_OK,esp_vfs_register("/fonttest",&vfs,nullptr));
    for(corrupt_font_case=1;corrupt_font_case<=5;++corrupt_font_case){
        const auto corrupt=sd_fonts::load("/fonttest");
        TEST_ASSERT_FALSE_MESSAGE(corrupt.ok(),"Malformed font must not be admitted");
        TEST_ASSERT_FALSE(sd_fonts::loaded());
        TEST_ASSERT_NOT_NULL(sd_fonts::fallback());
    }
    corrupt_font_case=0;
    for(int fail_at=0;fail_at<9;++fail_at){
        font_allocations_before_failure=fail_at;
        const auto exhausted=sd_fonts::load("/fonttest");
        font_allocations_before_failure=-1;
        TEST_ASSERT_FALSE_MESSAGE(exhausted.ok(),"Font allocation failure must leave recovery usable");
        TEST_ASSERT_FALSE(sd_fonts::loaded());
        TEST_ASSERT_NOT_NULL(sd_fonts::fallback());
    }
    TEST_ASSERT_TRUE(sd_fonts::load("/fonttest").ok());
    TEST_ASSERT_TRUE(sd_fonts::loaded());
    TEST_ASSERT_TRUE(sd_fonts::loaded_for(0));
    TEST_ASSERT_FALSE(sd_fonts::loaded_for(1));
    TEST_ASSERT_FALSE(sd_fonts::load("/fonttest", 1).ok());
    TEST_ASSERT_NOT_EQUAL(sd_fonts::fallback(),sd_fonts::face(12));
    auto *reference=lv_binfont_create_from_buffer(font_file.data(),uint32_t(font_file.size()));
    TEST_ASSERT_NOT_NULL(reference);
    const auto *decoded=sd_fonts::face(32);
    const auto *reference_data=static_cast<const lv_font_fmt_txt_dsc_t *>(reference->dsc);
    const auto *decoded_data=static_cast<const lv_font_fmt_txt_dsc_t *>(decoded->dsc);
    TEST_ASSERT_EQUAL_INT(reference->line_height,decoded->line_height);
    TEST_ASSERT_EQUAL_INT(reference->base_line,decoded->base_line);
    constexpr uint32_t symbols[]={0x00b2,0x00b7,0x00d7,0x2013,0x2014,0x2026,0x2212,0x25b8,0x25be};
    for(uint32_t code=32;code<=126;++code){
        lv_font_glyph_dsc_t expected{},actual{};
        TEST_ASSERT_TRUE(lv_font_get_glyph_dsc(reference,&expected,code,'A'));
        TEST_ASSERT_TRUE(lv_font_get_glyph_dsc(decoded,&actual,code,'A'));
        TEST_ASSERT_EQUAL_UINT(expected.adv_w,actual.adv_w);
        TEST_ASSERT_EQUAL_UINT(expected.box_w,actual.box_w); TEST_ASSERT_EQUAL_UINT(expected.box_h,actual.box_h);
        TEST_ASSERT_EQUAL_INT(expected.ofs_x,actual.ofs_x); TEST_ASSERT_EQUAL_INT(expected.ofs_y,actual.ofs_y);
        const size_t bytes=(size_t(expected.box_w)*expected.box_h+1)/2;
        if(bytes){
            const auto *a=reference_data->glyph_bitmap+reference_data->glyph_dsc[expected.gid.index].bitmap_index;
            const auto *b=decoded_data->glyph_bitmap+decoded_data->glyph_dsc[actual.gid.index].bitmap_index;
            TEST_ASSERT_EQUAL_MEMORY(a,b,bytes);
        }
    }
    for(const auto code:symbols){
        lv_font_glyph_dsc_t expected{},actual{};
        TEST_ASSERT_TRUE(lv_font_get_glyph_dsc(reference,&expected,code,0));
        TEST_ASSERT_TRUE(lv_font_get_glyph_dsc(decoded,&actual,code,0));
        TEST_ASSERT_EQUAL_UINT(expected.adv_w,actual.adv_w);
        TEST_ASSERT_EQUAL_UINT(expected.box_w,actual.box_w); TEST_ASSERT_EQUAL_UINT(expected.box_h,actual.box_h);
        TEST_ASSERT_EQUAL_INT(expected.ofs_x,actual.ofs_x); TEST_ASSERT_EQUAL_INT(expected.ofs_y,actual.ofs_y);
        const size_t bytes=(size_t(expected.box_w)*expected.box_h+1)/2;
        if(bytes){
            const auto *a=reference_data->glyph_bitmap+reference_data->glyph_dsc[expected.gid.index].bitmap_index;
            const auto *b=decoded_data->glyph_bitmap+decoded_data->glyph_dsc[actual.gid.index].bitmap_index;
            TEST_ASSERT_EQUAL_MEMORY(a,b,bytes);
        }
    }
    for(const uint32_t code:{0x25b8u,0x25beu}){
        lv_font_glyph_dsc_t glyph{};
        TEST_ASSERT_NOT_NULL(decoded->fallback);
        TEST_ASSERT_TRUE(decoded->fallback->get_glyph_dsc(decoded->fallback,&glyph,code,0));
        TEST_ASSERT_GREATER_THAN(0,glyph.box_w);
        TEST_ASSERT_GREATER_THAN(0,glyph.box_h);
    }
    lv_binfont_destroy(reference);
    TEST_ASSERT_EQUAL(ESP_OK,esp_vfs_unregister("/fonttest"));
    lv_deinit();
}

TEST_CASE("headless LVGL masks secret text inputs", "[platform][render]") {
    BoardProfile profile; profile.width=width; profile.height=height;
    Board board(profile); Volume store(board); AssetCache assets(store,1024); Diagnostics diagnostics;
    Renderer renderer(board,assets,diagnostics); TEST_ASSERT_TRUE(renderer.initialize(8).ok());
    RenderFrame frame; frame.screen_instance_id=1; frame.viewport.width=width; frame.viewport.height=height;
    frame.dirty_regions.push_back({0,0,width,height});
    RenderNode field; field.id="secret"; field.kind=PrimitiveKind::text_input; field.bounds={80,100,200,40};
    field.clip=field.bounds; field.interaction.enabled=true; field.secret=true; field.text="abcdefgh";
    frame.nodes.push_back(field); TEST_ASSERT_TRUE(renderer.present(frame).ok()); renderer.tick();
    const auto first=pixels;
    frame.nodes[0].text="12345678"; ++frame.revision;
    TEST_ASSERT_TRUE(renderer.present(frame).ok()); renderer.tick();
    TEST_ASSERT_TRUE(first==pixels);
    frame.nodes[0].secret=false; ++frame.revision;
    TEST_ASSERT_TRUE(renderer.present(frame).ok()); renderer.tick();
    TEST_ASSERT_FALSE(first==pixels);
    TEST_ASSERT_TRUE(renderer.shutdown().ok());
}

#include "test_review.hpp"
#include "../../../../native/core/src/probe_preview.hpp"
#include <esp_timer.h>
#include <esp_heap_caps.h>

#include <freertos/semphr.h>
// Keep the input decoder and layout off the Unity runner's stack. Record
// the high water mark on a dedicated measuring stack, as in the decode tests.
namespace {
struct ReviewTrial {
    SemaphoreHandle_t finished;
    int failed_line;
};
#define CHECK_REVIEW(condition) do { if(!(condition)) return __LINE__; } while(false)
constexpr unsigned map_pairs=20;
struct MapTimes {
    std::array<unsigned,map_pairs> durations{},empty{};
    std::array<unsigned,2*map_pairs> stop_route{};
};
int run_probe_review(int width,int height,MapTimes* measured){
    using namespace smoothie_control::detail;
    BoardProfile profile;profile.width=width;profile.height=height;profile.round_panel=width==height;
    Board board(profile);Volume store(board);AssetCache assets(store,1024);
    Diagnostics diagnostics;Renderer renderer(board,assets,diagnostics);
    CHECK_REVIEW(renderer.initialize(8).ok());
    RuntimeConfig config;
    config.viewport.width=width;config.viewport.height=height;
    config.viewport.shape=profile.round_panel?Viewport::Shape::round:Viewport::Shape::rect;
    config.viewport.orientation=width<height?Viewport::Orientation::portrait:Viewport::Orientation::landscape;
    config.measurement_port=&renderer;
    config.theme.colors={{"foreground","#ffffff"},{"background","#000000"},{"success","#44ff55"},
        {"warning","#ffcc33"},{"raised","#333333"},{"danger_surface","#442222"},{"error","#ff5555"}};
    config.theme.text={{"body",{}},{"section",{}}};
    ScreenSession screen;
    screen.id=1;screen.path="shared/machine-v1/probing/review.yaml";
    {
        auto decoded=decode_screen(Bytes(review_yaml,review_yaml+sizeof(review_yaml)-1),config.limits,screen.path);
        CHECK_REVIEW(decoded.ok);
        screen.definition=std::make_shared<const ScreenDefinition>(std::move(decoded.value));
    }
    BindingSnapshot snapshot;
    snapshot.session={{"probe_routine","hole_centre"}};
    snapshot.machine=Object{{"interface_profile",Object{{"probe",true}}},
        {"capabilities",Object{{"probing.available",true},{"probe_stop",true},{"probe_cycle",true}}},
        {"probing",Object{{"routine","hole_centre"},{"stage","Search"},{"run",1},{"review","Last X 0 Y 0"}}}};
    ProbeProgress state;
    state.routine="hole_centre";state.stage="Search";state.position={0,0,-1};
    const auto* routine=probe::find(state.routine);
    CHECK_REVIEW(routine!=nullptr);
    const auto initial=heap_caps_get_free_size(MALLOC_CAP_8BIT);
    flushed_pixels=0;
    const auto internal=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
    const auto external=heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    // Twenty map/clear pairs per geometry, including the first comparison.
    // Time only the render path. Compare the entire returned framebuffer.
    std::vector<uint16_t> populated,empty;
    for(unsigned step=0;step<6+2*(measured?map_pairs:1);step++){
        const unsigned n=step<6?step:6+step%2;
        const double x=n/2==1?0:(n%2?-1:1),y=n/2==1?(n%2?-1:1):0;
        state.destination={x*10,y*10,-1};
        if(n>=6){
            // Stress the largest grid during withdrawal, with Stop still visible.
            state.routine="surface_map";state.stage="Withdraw";
            routine=probe::find(state.routine);
            CHECK_REVIEW(routine!=nullptr);
            snapshot.session={{"probe_routine","surface_map"},{"p_surface_map_grid",7}};
            snapshot.machine=Object{{"interface_profile",Object{{"probe",true}}},
                {"capabilities",Object{{"probing.available",true},{"probe_stop",true},{"probe_cycle",true}}},
                {"probing",Object{{"routine","surface_map"},{"stage","Withdraw"},{"run",2},{"review","X 30 Y 30"}}}};
            state.contacts.clear();
            for(unsigned i=0;i<49;i++){
                const double col=i/7%2?6-i%7:i%7;
                state.contacts.insert(state.contacts.end(),{col*5,5.*(i/7),col/10,0.,0.,-1.});
            }
            state.position={30,30,.6};
            state.destination={30,30,3};
        }
        const auto start=esp_timer_get_time();
        // Repeat the same map with empty layers to isolate the drawing cost.
        if(n==7)snapshot.screen["preview"]=Object{};
        else snapshot.screen["preview"]=probe_preview::observed(*routine,snapshot.session,state);
        const auto projected=esp_timer_get_time();
        auto scene=build_scene(screen,config,snapshot,step+1,step+1,{});
        const auto built=esp_timer_get_time();
        CHECK_REVIEW(scene.ok);
        auto& frame=scene.value.frame;
        bool stop=false,preview=false;
        InputEvent tap;
        tap.source=InputEvent::Source::touch;
        tap.kind=InputEvent::Kind::pointer_down;
        tap.timestamp=100;
        for(const auto& node:frame.nodes){
            if(node.id=="probe_stop"){
                stop=node.interaction.enabled&&node.clip.width>0&&node.clip.height>0;
                tap.x=node.clip.x+node.clip.width/2;
                tap.y=node.clip.y+node.clip.height/2;
            }
            if(node.id=="probe_preview"){
                preview=node.clip.width>0&&node.clip.height>0;
                if(n==7)preview=preview&&node.draw.empty();
                else preview=preview&&node.draw.size()>=(n==6?84u+49u:1u);
            }
        }
        CHECK_REVIEW(stop);
        CHECK_REVIEW(preview);
        const auto previous=flushes;
        const auto before_pixels=flushed_pixels;
        CHECK_REVIEW(renderer.present(frame).ok());
        renderer.tick();
        const auto painted=esp_timer_get_time();
        CHECK_REVIEW(flushes>previous);
        // Route a complete tap through the production hit tester. No
        // machine service is attached. Time routing separately from paint.
        const auto input_start=esp_timer_get_time();
        const auto down=route_input(tap,{},frame,scene.value.definitions,screen.id,nullptr,screen.scroll);
        tap.kind=InputEvent::Kind::pointer_up;
        tap.timestamp+=40;
        const auto up=route_input(tap,down.state,frame,scene.value.definitions,screen.id,nullptr,screen.scroll);
        const auto routed=esp_timer_get_time();
        CHECK_REVIEW(!down.activate_id&&up.activate_id&&*up.activate_id=="probe_stop");
        screen.frame=std::make_shared<const RenderFrame>(std::move(frame));
        if(n>=6&&measured){
            auto& durations=n==6?measured->durations:measured->empty;
            durations[(step-6)/2]=unsigned(painted-start);
            measured->stop_route[step-6]=unsigned(routed-input_start);
        }
        if(step>=8){
            CHECK_REVIEW(pixels==(n==6?populated:empty));
            if(n==7)vTaskDelay(1);
            continue;
        }
        if(measured&&n<7)std::printf("SC_PROBE_REVIEW contacts=%u build_us=%u paint_us=%u pixels_total=%lu heap_delta=%d stack_remaining=%u\n",
            unsigned(state.contacts.size()/6),unsigned(built-start),unsigned(painted-built),flushed_pixels,
            int(initial)-int(heap_caps_get_free_size(MALLOC_CAP_8BIT)),unsigned(uxTaskGetStackHighWaterMark(nullptr)));
        if(measured)std::printf("SC_REVIEW_PANEL width=%d height=%d step=%u projection_us=%u layout_us=%u paint_us=%u dirty_pixels=%lu internal_delta=%d external_delta=%d\n",
            width,height,n,unsigned(projected-start),unsigned(built-projected),unsigned(painted-built),flushed_pixels-before_pixels,
            int(internal)-int(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),
            int(external)-int(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));
        if(n<6)state.contacts.insert(state.contacts.end(),{x*8,y*8,-1.,x,y,0.});
        if(n==6)populated=pixels;
        if(n==7){
            empty=pixels;
            CHECK_REVIEW(empty!=populated);
        }
    }
    CHECK_REVIEW(renderer.shutdown().ok());
    pixels.clear();pixels.shrink_to_fit();
    return 0;
}
#undef CHECK_REVIEW
void run_review_task(void* arg){
    auto& trial=*static_cast<ReviewTrial*>(arg);
    constexpr int sizes[][2]={{360,360},{600,450},{800,480},{172,640},{640,172}};
    for(const auto& size:sizes){
        // Compare identical post-disposal boundaries. Live frames retain
        // variable allocator padding, caches and two full pixel references.
        trial.failed_line=run_probe_review(size[0],size[1],nullptr);
        if(trial.failed_line)break;
        MapTimes measured;
        const auto initial=heap_caps_get_free_size(MALLOC_CAP_8BIT);
        trial.failed_line=run_probe_review(size[0],size[1],&measured);
        if(trial.failed_line)break;
        const auto remaining=heap_caps_get_free_size(MALLOC_CAP_8BIT);
        auto& times=measured.durations;
        std::sort(times.begin(),times.end());
        std::printf("SC_REVIEW_REPEAT width=%d height=%d pairs=%u p95_us=%u worst_us=%u baseline_free=%u final_free=%u\n",
            size[0],size[1],map_pairs,times[18],times.back(),unsigned(initial),unsigned(remaining));
        std::sort(measured.empty.begin(),measured.empty.end());
        std::sort(measured.stop_route.begin(),measured.stop_route.end());
        std::printf("SC_REVIEW_INPUT width=%d height=%d empty_p95_us=%u empty_worst_us=%u stop_taps=%u route_p95_us=%u route_worst_us=%u\n",
            size[0],size[1],measured.empty[18],measured.empty.back(),unsigned(measured.stop_route.size()),
            measured.stop_route[37],measured.stop_route.back());
        if(remaining<initial){trial.failed_line=__LINE__;break;}
    }
    std::printf("SC_REVIEW_STACK bytes=%u failed_line=%d\n",
        unsigned(96*1024-uxTaskGetStackHighWaterMark(nullptr)),trial.failed_line);
    xSemaphoreGive(trial.finished);
    vTaskDelete(nullptr);
}
}
TEST_CASE("headless LVGL paints the authored probe review and keeps Stop available", "[platform][probe]"){
    ReviewTrial trial{xSemaphoreCreateBinary(),-1};
    TEST_ASSERT_NOT_NULL(trial.finished);
    TEST_ASSERT_EQUAL(pdPASS,xTaskCreate(run_review_task,"probe-review",96*1024,&trial,4,nullptr));
    TEST_ASSERT_EQUAL(pdTRUE,xSemaphoreTake(trial.finished,portMAX_DELAY));
    vSemaphoreDelete(trial.finished);
    TEST_ASSERT_EQUAL_INT(0,trial.failed_line);
}
