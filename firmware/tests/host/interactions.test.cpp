// Actual dialog/editor/gesture code; presentation and font measurement are
// explicit in-memory doubles. No rendering, raster decoding or hardware claim.
#include "sc_platform/renderer.hpp"
#include "../../components/sc_platform/display/alarm_overlay.hpp"
#include "sc_platform/recovery_geometry.hpp"
#include <iostream>
#include <tuple>
using namespace smoothie_control;
using namespace smoothie_control::platform;
static unsigned checks=0;
static RenderFrame staged_frame;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
namespace smoothie_control::platform {
Status Board::shutdown(){return {};}
Status SdSelect::shutdown(){return {};}
Status Volume::unmount(){return {};}
Status Renderer::shutdown(){cancel_dialog();cancel_editor();return {};}
Status Renderer::stage_frame(std::shared_ptr<const RenderFrame> frame){static lv_obj_t surface;surface_=&surface;staged_frame=*frame;frame_=std::move(frame);recovery_visible_=false;return {};}
Status Renderer::present(std::shared_ptr<const RenderFrame> frame){return stage_frame(std::move(frame));}
bool Renderer::alarm_overlay_visible() const { return frame_ && platform::alarm_overlay_visible(*frame_); }
namespace sd_fonts {bool loaded(){return false;}}
const lv_font_t* Renderer::font(const std::string&,const std::string&,double)const{return &lv_font_montserrat_14;}
Result<TextMetrics> Renderer::measure_text(const TextMeasureRequest& request){const auto lines=1+std::count(request.text.begin(),request.text.end(),'\n');return Result<TextMetrics>::success({double(request.text.size()*7),double(lines*14),11,double(lines),14});}
Result<AssetMetrics> Renderer::measure_asset(const AssetReference&){return Result<AssetMetrics>::failure(sc_error("test_boundary","Asset measurement is outside this interaction fixture"));}
}
struct Fixture {Board board{{}};Volume store{board};AssetCache assets{store,1024};Diagnostics diagnostics;Renderer renderer{board,assets,diagnostics};Fixture(){renderer.present(RenderFrame{});}};
InputEvent event(InputEvent::Kind kind){InputEvent result;result.kind=kind;return result;}
InputEvent key(const std::string& value){auto result=event(InputEvent::Kind::key);result.key=value;result.pressed=true;return result;}
InputEvent text(const std::string& value,InputEvent::EditMode mode=InputEvent::EditMode::append){auto result=event(InputEvent::Kind::text);result.text=value;result.edit_mode=mode;return result;}
DialogDefinition dialog(bool input=false){DialogDefinition d;d.id="test-only";d.text="Qualification";d.cancelable=true;d.choices={{"accept","Accept"},{"cancel","Cancel"}};if(input){d.input=DialogInput{};d.input->max_length=3;}return d;}
void modal_ownership_and_reentrant_completion(){
    Fixture f;unsigned calls=0;JsonValue payload;
    CHECK(f.renderer.show_dialog(dialog(),[&](std::string id,JsonValue result){CHECK(id=="test-only");++calls;payload=std::move(result);CHECK(f.renderer.show_dialog(dialog(),[&](std::string,JsonValue){++calls;}).ok());}).ok());
    CHECK(f.renderer.show_dialog(dialog(),{}).code=="dialog_busy");
    CHECK(f.renderer.dialog_input(event(InputEvent::Kind::focus_next)));
    CHECK(f.renderer.dialog_input(event(InputEvent::Kind::activate)));CHECK(calls==1);
    CHECK(std::get<std::string>(std::get<JsonValue::Object>(payload.data).at("choice").data)=="cancel");
    f.renderer.cancel_dialog();CHECK(calls==2);f.renderer.cancel_dialog();CHECK(calls==2);
    CHECK(!f.renderer.dialog_input(event(InputEvent::Kind::activate)));
}
void composition_unicode_replacement_and_cancel(){
    Fixture f;JsonValue payload;unsigned calls=0;
    CHECK(f.renderer.show_dialog(dialog(true),[&](std::string,JsonValue result){payload=std::move(result);++calls;}).ok());
    CHECK(f.renderer.dialog_input(text("ab")));
    CHECK(f.renderer.dialog_input(event(InputEvent::Kind::composition_start)));
    auto update=event(InputEvent::Kind::composition_update);update.text="é";CHECK(f.renderer.dialog_input(update));
    CHECK(f.renderer.dialog_input(key("Enter")));CHECK(calls==0);
    auto end=event(InputEvent::Kind::composition_end);end.text="é";CHECK(f.renderer.dialog_input(end));
    CHECK(f.renderer.dialog_input(text("z"))); // fourth scalar is rejected
    CHECK(f.renderer.dialog_input(key("Backspace"))); // remove one complete scalar
    CHECK(f.renderer.dialog_input(text("\xed\xa0\x80"))); // reject surrogate UTF-8
    CHECK(f.renderer.dialog_input(text("xyz",InputEvent::EditMode::replace)));
    CHECK(f.renderer.dialog_input(key("Enter")));CHECK(calls==0); // finish editing only
    CHECK(f.renderer.dialog_input(event(InputEvent::Kind::activate)));CHECK(calls==1);
    CHECK(std::get<std::string>(std::get<JsonValue::Object>(payload.data).at("value").data)=="xyz");
    CHECK(f.renderer.show_dialog(dialog(),[&](std::string,JsonValue value){CHECK(std::holds_alternative<std::nullptr_t>(value.data));++calls;}).ok());
    CHECK(f.renderer.dialog_input(key("Escape")));CHECK(calls==2);
}
void numeric_dialog_rejects_incomplete_and_out_of_range(){
    Fixture f;unsigned calls=0;JsonValue payload;auto d=dialog(true);d.input->kind=DialogInput::Kind::number;d.input->min=1;d.input->max=10;
    CHECK(f.renderer.show_dialog(d,[&](std::string,JsonValue value){++calls;payload=std::move(value);}).ok());
    CHECK(f.renderer.dialog_input(text("-")));CHECK(f.renderer.dialog_input(key("Enter")));
    CHECK(f.renderer.dialog_input(event(InputEvent::Kind::activate)));CHECK(calls==0);
    CHECK(f.renderer.dialog_input(text("11",InputEvent::EditMode::replace)));CHECK(f.renderer.dialog_input(key("Enter")));
    CHECK(f.renderer.dialog_input(event(InputEvent::Kind::activate)));CHECK(calls==0);
    CHECK(f.renderer.dialog_input(text("5",InputEvent::EditMode::replace)));CHECK(f.renderer.dialog_input(key("Enter")));
    CHECK(f.renderer.dialog_input(event(InputEvent::Kind::activate)));CHECK(calls==1);
    CHECK(std::get<double>(std::get<JsonValue::Object>(payload.data).at("value").data)==5);
}
void modal_touch_keyboard_uses_shared_entry_geometry(){
    for (auto [width,height,round] : {std::tuple{640,172,false}, std::tuple{172,640,false},
                                     std::tuple{360,360,true}, std::tuple{800,480,false}}) {
        Fixture f;
        RenderFrame frame;
        frame.viewport.width=width;
        frame.viewport.height=height;
        frame.viewport.shape=round ? Viewport::Shape::round : Viewport::Shape::rect;
        CHECK(f.renderer.present(frame).ok());
        f.renderer.entry_controls(ControlScheme::none,true);
        JsonValue payload;
        unsigned calls=0;
        auto input_dialog=dialog(true);
        input_dialog.input->kind=DialogInput::Kind::number;
        CHECK(f.renderer.show_dialog(input_dialog,[&](std::string,JsonValue result){payload=std::move(result);++calls;}).ok());
        entry::Config config;
        config.charset=entry::Charset::number;
        entry::Model model(config);
        const auto view=model.layout(width,height,round,0);
        for (auto label : {"5","Done"}) {
            auto cell=std::find_if(view.cells.begin(),view.cells.end(),[&](const auto& key){return key.label==label;});
            CHECK(cell!=view.cells.end());
            auto touch=event(InputEvent::Kind::pointer_down);
            touch.x=cell->box.x+cell->box.w/2;
            touch.y=cell->box.y+cell->box.h/2;
            CHECK(f.renderer.dialog_input(touch));
            touch.kind=InputEvent::Kind::pointer_up;
            CHECK(f.renderer.dialog_input(touch));
        }
        CHECK(calls==0);
        CHECK(f.renderer.dialog_input(event(InputEvent::Kind::activate)));
        CHECK(calls==1);
        CHECK(std::get<double>(std::get<JsonValue::Object>(payload.data).at("value").data)==5);
    }
}
void modal_touch_cancel_discards_pressed_key(){
    Fixture f; RenderFrame frame; frame.viewport.width=800; frame.viewport.height=480;
    CHECK(f.renderer.present(frame).ok()); f.renderer.entry_controls(ControlScheme::none,true);
    JsonValue payload; unsigned calls=0; auto d=dialog(true); d.input->kind=DialogInput::Kind::number;
    CHECK(f.renderer.show_dialog(d,[&](std::string,JsonValue result){payload=std::move(result);++calls;}).ok());
    entry::Config config; config.charset=entry::Charset::number; entry::Model model(config);
    const auto view=model.layout(800,480,false,0);
    auto cell=std::find_if(view.cells.begin(),view.cells.end(),[](const auto& k){return k.label=="5";});
    CHECK(cell!=view.cells.end());
    auto touch=event(InputEvent::Kind::pointer_down); touch.x=cell->box.x+cell->box.w/2; touch.y=cell->box.y+cell->box.h/2;
    CHECK(f.renderer.dialog_input(touch));
    CHECK(f.renderer.dialog_input(event(InputEvent::Kind::pointer_cancel)));
    touch.kind=InputEvent::Kind::pointer_up; CHECK(f.renderer.dialog_input(touch));
    CHECK(f.renderer.dialog_input(text("7"))); CHECK(f.renderer.dialog_input(key("Enter")));
    CHECK(f.renderer.dialog_input(event(InputEvent::Kind::activate))); CHECK(calls==1);
    CHECK(std::get<double>(std::get<JsonValue::Object>(payload.data).at("value").data)==7);
}
void overflowing_modal_prompt_is_a_separate_focus_stop(){
    Fixture f;
    RenderFrame frame;
    frame.viewport.width=640;
    frame.viewport.height=172;
    CHECK(f.renderer.present(frame).ok());
    auto definition=dialog();
    definition.text.clear();
    for(int line=0;line<30;++line) definition.text+="Read this instruction.\n";
    unsigned calls=0;
    JsonValue payload;
    CHECK(f.renderer.show_dialog(std::move(definition),[&](std::string,JsonValue result){
        ++calls;
        payload=std::move(result);
    }).ok());
    CHECK(f.renderer.dialog_input(event(InputEvent::Kind::focus_previous)));
    CHECK(f.renderer.dialog_input(event(InputEvent::Kind::activate)));
    CHECK(f.renderer.dialog_input(event(InputEvent::Kind::focus_next)));
    CHECK(calls==0);
    CHECK(f.renderer.dialog_input(key("Escape")));
    CHECK(calls==0);
    CHECK(f.renderer.dialog_input(event(InputEvent::Kind::focus_next)));
    CHECK(f.renderer.dialog_input(event(InputEvent::Kind::activate)));
    CHECK(calls==1);
    CHECK(std::get<std::string>(std::get<JsonValue::Object>(payload.data).at("choice").data)=="accept");
}
void modal_draft_can_be_reopened_with_directional_controls(){
    Fixture f;
    unsigned calls=0;
    JsonValue payload;
    CHECK(f.renderer.show_dialog(dialog(true),[&](std::string,JsonValue result){
        ++calls;
        payload=std::move(result);
    }).ok());
    CHECK(f.renderer.dialog_input(text("ab")));
    CHECK(f.renderer.dialog_input(key("Enter")));
    CHECK(f.renderer.dialog_input(event(InputEvent::Kind::focus_previous)));
    CHECK(f.renderer.dialog_input(event(InputEvent::Kind::activate)));
    CHECK(calls==0);
    CHECK(f.renderer.dialog_input(text("c")));
    CHECK(f.renderer.dialog_input(key("Enter")));
    CHECK(f.renderer.dialog_input(event(InputEvent::Kind::activate)));
    CHECK(calls==1);
    CHECK(std::get<std::string>(std::get<JsonValue::Object>(payload.data).at("value").data)=="abc");
}
void alarm_yields_dialog_and_editor_input_until_clear(){
    Fixture f; RenderFrame frame; frame.screen_instance_id=17; frame.focus_id="field";
    RenderNode field; field.id="field"; field.kind=PrimitiveKind::text_input; field.interaction.enabled=true;
    field.bounds={0,0,100,50}; field.clip=field.bounds; field.value=JsonValue("old"); frame.nodes.push_back(field);
    CHECK(f.renderer.present(frame).ok()); unsigned calls=0;
    CHECK(f.renderer.show_dialog(dialog(),[&](std::string,JsonValue){++calls;}).ok());
    RenderFrame alarm; alarm.screen_instance_id=frame.screen_instance_id; RenderNode backdrop; backdrop.id="~alarm.backdrop"; alarm.nodes.push_back(backdrop);
    CHECK(f.renderer.present(alarm).ok()); CHECK(!f.renderer.alarm_overlay_visible());
    CHECK(f.renderer.dialog_input(event(InputEvent::Kind::focus_next))); CHECK(calls==0);
    for (const auto *id : {"~alarm.panel", "~alarm.title", "~alarm.reason", "~alarm.unlock", "~alarm.home"}) {
        RenderNode node; node.id=id; alarm.nodes.push_back(node);
    }
    CHECK(f.renderer.present(alarm).ok()); CHECK(f.renderer.alarm_overlay_visible());
    CHECK(!f.renderer.dialog_input(event(InputEvent::Kind::activate))); CHECK(calls==0);
    std::vector<InputEvent> output; auto sink=[&](InputEvent e){output.push_back(std::move(e));};
    CHECK(!f.renderer.content_input(event(InputEvent::Kind::activate),sink)); CHECK(output.empty());
    CHECK(f.renderer.present(frame).ok()); CHECK(!f.renderer.alarm_overlay_visible());
    CHECK(f.renderer.dialog_input(event(InputEvent::Kind::activate))); CHECK(calls==1);
    CHECK(f.renderer.content_input(event(InputEvent::Kind::activate),sink));
    CHECK(f.renderer.content_input(text("new",InputEvent::EditMode::replace),sink));
    CHECK(f.renderer.present(alarm).ok());
    CHECK(!f.renderer.content_input(key("Enter"),sink)); CHECK(output.empty());
    CHECK(f.renderer.present(frame).ok()); CHECK(f.renderer.content_input(key("Enter"),sink));
    CHECK(output.size()==3); CHECK(output[1].text=="new");
}
void native_editor_stages_focus_replace_and_commit(){
    Fixture f;RenderFrame frame;frame.screen_instance_id=17;frame.plugin_session_id=4;frame.focus_id="field";frame.viewport.width=600;frame.viewport.height=450;frame.viewport.shape=Viewport::Shape::rect;
    RenderNode node;node.id="field";node.kind=PrimitiveKind::text_input;node.bounds={0,0,100,50};node.clip=node.bounds;node.interaction.enabled=true;node.value=JsonValue("old");node.max_length=4;frame.nodes.push_back(node);
    CHECK(f.renderer.present(frame).ok());CHECK(f.renderer.input_owner(17,4));CHECK(!f.renderer.input_owner(18,4));
    std::vector<InputEvent> output;auto sink=[&](InputEvent e){output.push_back(std::move(e));};
    CHECK(f.renderer.content_input(event(InputEvent::Kind::activate),sink));
    CHECK(f.renderer.content_input(text("new",InputEvent::EditMode::replace),sink));CHECK(output.empty());
    CHECK(f.renderer.content_input(key("Enter"),sink));CHECK(output.size()==3);
    CHECK(output[0].kind==InputEvent::Kind::focus&&output[0].node_id=="field");
    CHECK(output[1].kind==InputEvent::Kind::text&&output[1].text=="new"&&output[1].edit_mode==InputEvent::EditMode::replace);
    CHECK(output[2].kind==InputEvent::Kind::activate);
    CHECK(f.renderer.content_input(event(InputEvent::Kind::activate),sink));CHECK(f.renderer.content_input(key("Escape"),sink));CHECK(output.size()==3);
}
void content_touch_cancel_does_not_open_editor(){
    Fixture f; RenderFrame frame; frame.screen_instance_id=17; frame.viewport.width=600; frame.viewport.height=450;
    RenderNode node; node.id="field"; node.kind=PrimitiveKind::text_input; node.bounds={0,0,100,50};
    node.clip=node.bounds; node.interaction.enabled=true; node.value=JsonValue("old"); frame.nodes.push_back(node);
    CHECK(f.renderer.present(frame).ok()); std::vector<InputEvent> output;
    auto sink=[&](InputEvent e){output.push_back(std::move(e));};
    auto touch=event(InputEvent::Kind::pointer_down); touch.x=20; touch.y=20;
    f.renderer.content_input(touch,sink);
    f.renderer.content_input(event(InputEvent::Kind::pointer_cancel),sink);
    touch.kind=InputEvent::Kind::pointer_up; f.renderer.content_input(touch,sink);
    CHECK(!f.renderer.text_entry_active() && output.empty());
    touch.kind=InputEvent::Kind::pointer_down; f.renderer.content_input(touch,sink);
    touch.kind=InputEvent::Kind::pointer_up; f.renderer.content_input(touch,sink);
    CHECK(f.renderer.text_entry_active());
}
// Text entry screen: both modes end in the same focus + text(replace) + activate commit and cancel stages nothing.
struct EntryFixture {
    Fixture f;std::vector<InputEvent> output;std::function<void(InputEvent)> sink=[this](InputEvent e){output.push_back(std::move(e));};
    EntryFixture(ControlScheme scheme,bool touch,const std::string& initial="old",bool secret=false){
        f.renderer.entry_controls(scheme,touch);
        RenderFrame frame;frame.screen_instance_id=17;frame.plugin_session_id=4;frame.focus_id="field";frame.viewport.width=600;frame.viewport.height=450;frame.viewport.shape=Viewport::Shape::rect;
        RenderNode node;node.id="field";node.kind=PrimitiveKind::text_input;node.bounds={0,0,100,50};node.clip=node.bounds;node.interaction.enabled=true;node.value=JsonValue(initial);node.max_length=8;node.secret=secret;node.charset="password";node.a11y.label="Wi-Fi password";
        frame.nodes.push_back(node);f.renderer.present(frame);
    }
    bool send(InputEvent e){return f.renderer.content_input(std::move(e),sink);}
};
InputEvent toward(InputEvent::Direction direction){auto e=event(InputEvent::Kind::focus_move);e.direction=direction;return e;}
void entry_scan_mode_types_through_two_levels_and_commits(){
    for(auto scheme:{ControlScheme::encoder,ControlScheme::two_button}){
        EntryFixture t(scheme,false);
        CHECK(t.send(event(InputEvent::Kind::activate)));
        CHECK(t.send(event(InputEvent::Kind::activate)));  // select group "abc"
        CHECK(t.send(event(InputEvent::Kind::focus_next))); // a -> b
        CHECK(t.send(event(InputEvent::Kind::activate)));  // select "b", back to groups
        CHECK(t.send(event(InputEvent::Kind::focus_previous))); // wraps to Cancel
        CHECK(t.send(event(InputEvent::Kind::focus_previous))); // Done
        CHECK(t.output.empty());
        CHECK(t.send(event(InputEvent::Kind::activate)));
        CHECK(t.output.size()==3);
        CHECK(t.output[0].kind==InputEvent::Kind::focus&&t.output[0].node_id=="field");
        CHECK(t.output[1].kind==InputEvent::Kind::text&&t.output[1].text=="oldb"&&t.output[1].edit_mode==InputEvent::EditMode::replace);
        CHECK(t.output[2].kind==InputEvent::Kind::activate);
    }
}
void entry_scan_mode_cancel_stages_nothing(){
    EntryFixture t(ControlScheme::encoder,false);
    CHECK(t.send(event(InputEvent::Kind::activate)));
    CHECK(t.send(text("zz")));
    CHECK(t.send(event(InputEvent::Kind::focus_previous))); // Cancel
    CHECK(t.send(event(InputEvent::Kind::activate)));
    CHECK(t.output.empty());
    CHECK(!t.send(key("Escape"))); // the editor is closed again
}
void rejected_numeric_draft_reopens_in_scan_modes(){
    for (auto scheme : {ControlScheme::encoder, ControlScheme::two_button}) {
        Fixture f;
        f.renderer.entry_controls(scheme, false);
        RenderFrame frame; frame.screen_instance_id = 17; frame.focus_id = "field";
        RenderNode node; node.id = "field"; node.kind = PrimitiveKind::number_input;
        node.bounds = {0, 0, 100, 50}; node.clip = node.bounds; node.interaction.enabled = true;
        node.value = JsonValue(150.0); node.text = "999"; node.interaction.error_reason = "Out of range";
        frame.nodes.push_back(node);
        CHECK(f.renderer.present(frame).ok());
        std::vector<InputEvent> output;
        auto sink = [&](InputEvent e) { output.push_back(std::move(e)); };
        CHECK(f.renderer.content_input(event(InputEvent::Kind::activate), sink));
        CHECK(f.renderer.content_input(key("Enter"), sink));
        CHECK(output.size() == 3);
        CHECK(output[1].kind == InputEvent::Kind::text && output[1].text == "999");
        output.clear();
        CHECK(f.renderer.content_input(event(InputEvent::Kind::activate), sink));
        CHECK(f.renderer.content_input(event(InputEvent::Kind::back), sink));
        CHECK(output.empty());
    }
}
void entry_grid_mode_types_with_arrows_and_discards_on_back(){
    EntryFixture t(ControlScheme::cross,false);
    CHECK(t.send(event(InputEvent::Kind::activate)));
    CHECK(t.send(event(InputEvent::Kind::activate))); // ABC
    CHECK(t.send(toward(InputEvent::Direction::down))); // first letter row
    CHECK(t.send(event(InputEvent::Kind::activate)));
    CHECK(t.send(event(InputEvent::Kind::back)));
    CHECK(t.output.empty());
    CHECK(t.send(event(InputEvent::Kind::activate)));
    CHECK(t.send(event(InputEvent::Kind::activate)));
    CHECK(t.send(toward(InputEvent::Direction::up)));   // wraps to the bottom row, Esc is under column 0
    CHECK(t.send(event(InputEvent::Kind::activate)));
    CHECK(t.output.empty());
    CHECK(!t.send(key("Escape")));
    CHECK(t.send(event(InputEvent::Kind::activate)));
    CHECK(t.send(event(InputEvent::Kind::activate)));
    CHECK(t.send(toward(InputEvent::Direction::down)));
    CHECK(t.send(event(InputEvent::Kind::activate)));
    CHECK(t.send(key("Enter")));
    CHECK(t.output.size()==3&&t.output[1].text=="oldq"&&t.output[1].edit_mode==InputEvent::EditMode::replace);
}
void entry_touch_and_buttons_switch_between_modes(){
    EntryFixture t(ControlScheme::encoder,true);
    CHECK(t.send(event(InputEvent::Kind::activate))); // opened by the wheel: scan mode
    auto down=event(InputEvent::Kind::pointer_down);down.x=5;down.y=5;CHECK(t.send(down)); // touch: grid, draft kept
    CHECK(t.send(toward(InputEvent::Direction::down)));
    CHECK(t.send(event(InputEvent::Kind::activate))); // grid inserts q
    auto wheel=event(InputEvent::Kind::focus_next);wheel.source=InputEvent::Source::encoder;
    CHECK(t.send(wheel)); // wheel after touch: back to scan
    CHECK(t.send(key("Enter")));
    CHECK(t.output.size()==3&&t.output[1].text=="oldq");
}
void entry_secret_and_charset_limits_hold_in_both_modes(){
    EntryFixture t(ControlScheme::cross,false,"abcdefg",true);
    CHECK(t.send(event(InputEvent::Kind::activate)));
    CHECK(t.send(text("h")));      // eighth scalar fits
    CHECK(t.send(text("i")));      // the ninth is rejected
    CHECK(t.send(text("\xed\xa0\x80"))); // malformed UTF-8 rejected
    CHECK(t.send(key("Enter")));
    CHECK(t.output.size()==3&&t.output[1].text=="abcdefgh");
}
void recovery_fits_and_accepts_touch_at_center_of_each_display(){
    for(const auto dimensions:{std::pair<int,int>{172,640},{360,360},{600,450},{800,480}}){
        BoardProfile profile;profile.width=dimensions.first;profile.height=dimensions.second;
        Board board(profile);Volume store(board);AssetCache assets(store,1024);Diagnostics diagnostics;Renderer renderer(board,assets,diagnostics);
        unsigned activated=0;renderer.recovery("Choose an interface",{{"Use",[&]{++activated;}}});
        CHECK(staged_frame.nodes.size()==1);
        const auto bounds=staged_frame.nodes[0].bounds;
        CHECK(bounds.x>=0&&bounds.y>=0&&bounds.x+bounds.width<=profile.width&&bounds.y+bounds.height<=profile.height);
        CHECK(bounds.y+bounds.height<=216);
        auto down=event(InputEvent::Kind::pointer_down);down.x=profile.width/2;down.y=228;
        auto up=event(InputEvent::Kind::pointer_up);up.x=down.x;up.y=down.y;
        CHECK(renderer.recovery_input(down));CHECK(renderer.recovery_input(up));CHECK(activated==1);
    }
}
void recovery_scroll_does_not_activate_a_choice(){
    BoardProfile profile;profile.width=172;profile.height=640;
    Board board(profile);Volume store(board);AssetCache assets(store,1024);Diagnostics diagnostics;Renderer renderer(board,assets,diagnostics);
    unsigned activated=0;std::string message;for(int i=0;i<30;++i)message+="Diagnostic line\n";
    renderer.recovery(message,{{"Use",[&]{++activated;}}});
    CHECK(staged_frame.nodes.size()==1);const auto before=staged_frame.nodes[0];
    auto scroll=event(InputEvent::Kind::scroll);scroll.dy=80;
    CHECK(renderer.recovery_input(scroll));CHECK(activated==0);
    CHECK(staged_frame.nodes[0].clip.y==before.clip.y);
    CHECK(staged_frame.nodes[0].bounds.y<before.bounds.y);
}
void recovery_button_reader_preserves_choices(){
    BoardProfile profile;profile.width=172;profile.height=640;
    Board board(profile);Volume store(board);AssetCache assets(store,1024);Diagnostics diagnostics;Renderer renderer(board,assets,diagnostics);
    unsigned activated=0;std::string message;for(int i=0;i<30;++i)message+="Diagnostic line\n";
    renderer.recovery(message,{{"Use",[&]{++activated;}}});const double start=staged_frame.nodes[0].bounds.y;
    CHECK(renderer.recovery_input(event(InputEvent::Kind::focus_next))); // focus reading area after the action
    CHECK(renderer.recovery_input(event(InputEvent::Kind::activate))); // enter reading mode
    CHECK(activated==0);
    CHECK(renderer.recovery_input(event(InputEvent::Kind::focus_next)));
    CHECK(staged_frame.nodes[0].bounds.y<start);
    CHECK(renderer.recovery_input(event(InputEvent::Kind::back))); // two-button reverse
    CHECK(staged_frame.nodes[0].bounds.y==start);
    CHECK(renderer.recovery_input(event(InputEvent::Kind::activate))); // exit reading mode
    CHECK(renderer.recovery_input(event(InputEvent::Kind::focus_next)));
    CHECK(renderer.recovery_input(event(InputEvent::Kind::activate)));CHECK(activated==1);
}
void recovery_drag_tracks_its_pointer(){
    BoardProfile profile;profile.width=172;profile.height=640;
    Board board(profile);Volume store(board);AssetCache assets(store,1024);Diagnostics diagnostics;Renderer renderer(board,assets,diagnostics);
    unsigned activated=0;std::string message;for(int i=0;i<30;++i)message+="Diagnostic line\n";
    renderer.recovery(message,{{"Use",[&]{++activated;}}});const double start=staged_frame.nodes[0].bounds.y;
    auto down=event(InputEvent::Kind::pointer_down);down.id=1;down.x=80;down.y=150;
    auto move=event(InputEvent::Kind::pointer_move);move.id=2;move.x=80;move.y=100;
    CHECK(renderer.recovery_input(down));CHECK(renderer.recovery_input(move));CHECK(staged_frame.nodes[0].bounds.y==start);
    auto other_down=event(InputEvent::Kind::pointer_down);other_down.id=2;other_down.x=80;other_down.y=228;
    auto other_up=event(InputEvent::Kind::pointer_up);other_up.id=2;other_up.x=80;other_up.y=228;
    CHECK(renderer.recovery_input(other_down));CHECK(renderer.recovery_input(other_up));CHECK(activated==0);
    move.id=1;CHECK(renderer.recovery_input(move));CHECK(staged_frame.nodes[0].bounds.y<start);CHECK(activated==0);
    auto cancel=event(InputEvent::Kind::pointer_cancel);cancel.id=1;CHECK(renderer.recovery_input(cancel));
    const double stopped=staged_frame.nodes[0].bounds.y;move.y=80;CHECK(renderer.recovery_input(move));CHECK(staged_frame.nodes[0].bounds.y==stopped);
}
void short_status_uses_space_reserved_for_actions(){
    BoardProfile profile;profile.width=640;profile.height=172;
    Board board(profile);Volume store(board);AssetCache assets(store,1024);Diagnostics diagnostics;Renderer renderer(board,assets,diagnostics);
    std::string message;for(int i=0;i<20;++i)message+="Maintenance instructions\n";
    renderer.recovery(message,{{"Return",[]{}}});
    const Rect dialog=staged_frame.nodes[0].clip;
    renderer.recovery(message,{});
    const Rect notice=staged_frame.nodes[0].clip;
    CHECK(notice.height>=2*dialog.height-4);
    CHECK(notice.y>=22&&notice.y+notice.height<=profile.height);
    auto down=event(InputEvent::Kind::pointer_down);down.id=1;down.x=320;down.y=140;
    auto move=event(InputEvent::Kind::pointer_move);move.id=1;move.x=320;move.y=100;
    CHECK(renderer.recovery_input(down));CHECK(renderer.recovery_input(move));
    CHECK(staged_frame.nodes[0].bounds.y==notice.y-40);
}
void short_recovery_reads_directions_and_reaches_all_actions(){
    using Kind=InputEvent::Kind;
    BoardProfile profile;profile.width=640;profile.height=172;
    Board board(profile);Volume store(board);AssetCache assets(store,1024);Diagnostics diagnostics;Renderer renderer(board,assets,diagnostics);
    std::vector<int> actions;
    const auto open=[&]{
        renderer.recovery("No interface could be loaded.\nShow last error for details.\n"
                          "Check SD or interface flash.\nKeep existing files.\nRetry after checking.",
                          {{"Choose interface",[&]{actions.push_back(1);}},
                           {"Retry content recovery",[&]{actions.push_back(2);}},
                           {"Show last error",[&]{actions.push_back(3);}}});
    };
    open();
    const Rect clip=staged_frame.nodes.at(0).clip;
    CHECK(clip.height==70);
    const Rect hint=recovery_geometry(profile.width,profile.height,true).reading_hint;
    CHECK(hint.x>=clip.x+clip.width&&hint.x+hint.width<=profile.width);
    auto down=event(Kind::pointer_down);down.id=1;down.x=320;down.y=60;
    auto move=down;move.kind=Kind::pointer_move;move.y=10;
    auto up=move;up.kind=Kind::pointer_up;
    CHECK(renderer.recovery_input(down));CHECK(renderer.recovery_input(move));CHECK(renderer.recovery_input(up));
    const auto scrolled=staged_frame.nodes.at(0).bounds;
    CHECK(scrolled.y<clip.y);
    CHECK(scrolled.y+scrolled.height<=clip.y+clip.height);
    CHECK(actions.empty());
    for(const double y:{88.0,116.0,144.0}){
        down.y=y;up.y=y;
        CHECK(renderer.recovery_input(down));CHECK(renderer.recovery_input(up));
    }
    CHECK((actions==std::vector<int>{1,2,3}));
    actions.clear();
    open();
    for(int i=0;i<3;++i)CHECK(renderer.recovery_input(event(Kind::focus_next)));
    CHECK(renderer.recovery_input(event(Kind::activate)));
    for(int i=0;i<3;++i)CHECK(renderer.recovery_input(event(Kind::focus_next)));
    CHECK(staged_frame.nodes.at(0).bounds.y==scrolled.y);
    CHECK(actions.empty());
    CHECK(renderer.recovery_input(event(Kind::back)));
    CHECK(staged_frame.nodes.at(0).bounds.y>scrolled.y);
    CHECK(renderer.recovery_input(event(Kind::activate)));
    for(int i=0;i<3;++i){
        CHECK(renderer.recovery_input(event(Kind::focus_next)));
        CHECK(renderer.recovery_input(event(Kind::activate)));
    }
    CHECK((actions==std::vector<int>{1,2,3}));
}
void recovery_preserves_long_unicode_diagnostic(){
    BoardProfile profile;profile.width=360;profile.height=360;
    Board board(profile);Volume store(board);AssetCache assets(store,1024);Diagnostics diagnostics;Renderer renderer(board,assets,diagnostics);
    std::string message;for(int i=0;i<300;++i)message+="é";message+=" end";
    renderer.recovery(message,{{"Return",[]{}}});
    CHECK(staged_frame.nodes.size()==1);
    CHECK(staged_frame.nodes[0].text.has_value());
    CHECK(staged_frame.nodes[0].text->find(message)!=std::string::npos);
    std::string oversized(4095,'a');oversized+="é";oversized+=" tail";
    renderer.recovery(oversized,{{"Return",[]{}}});
    CHECK(staged_frame.nodes[0].text->find(std::string(4095,'a')+"\n[message truncated]")!=std::string::npos);
    CHECK(staged_frame.nodes[0].text->find("é")==std::string::npos);
}
int main(){alarm_yields_dialog_and_editor_input_until_clear();modal_ownership_and_reentrant_completion();composition_unicode_replacement_and_cancel();numeric_dialog_rejects_incomplete_and_out_of_range();modal_touch_keyboard_uses_shared_entry_geometry();modal_touch_cancel_discards_pressed_key();overflowing_modal_prompt_is_a_separate_focus_stop();modal_draft_can_be_reopened_with_directional_controls();native_editor_stages_focus_replace_and_commit();content_touch_cancel_does_not_open_editor();entry_scan_mode_types_through_two_levels_and_commits();entry_scan_mode_cancel_stages_nothing();rejected_numeric_draft_reopens_in_scan_modes();entry_grid_mode_types_with_arrows_and_discards_on_back();entry_touch_and_buttons_switch_between_modes();entry_secret_and_charset_limits_hold_in_both_modes();recovery_fits_and_accepts_touch_at_center_of_each_display();recovery_scroll_does_not_activate_a_choice();recovery_button_reader_preserves_choices();recovery_drag_tracks_its_pointer();short_status_uses_space_reserved_for_actions();short_recovery_reads_directions_and_reaches_all_actions();recovery_preserves_long_unicode_diagnostic();std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_interactions\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
