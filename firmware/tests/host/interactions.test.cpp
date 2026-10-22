// Actual dialog/editor/gesture code; presentation and font measurement are
// explicit in-memory doubles. No rendering, raster decoding or hardware claim.
#include "sc_platform/renderer.hpp"
#include <iostream>
using namespace smoothie_control;
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(condition) do {++checks;if(!(condition)){std::cerr<<"FAIL "<<__func__<<":"<<__LINE__<<" " #condition "\n";std::exit(1);}}while(false)
namespace smoothie_control::platform {
Status Board::shutdown(){return {};}
Status SdSelect::shutdown(){return {};}
Status RevisionStore::unmount(){return {};}
Status Renderer::shutdown(){cancel_dialog();cancel_editor();return {};}
Status Renderer::stage_frame(RenderFrame frame){static lv_obj_t surface;surface_=&surface;frame_=std::move(frame);recovery_visible_=false;return {};}
Status Renderer::present(RenderFrame frame){return stage_frame(std::move(frame));}
const lv_font_t* Renderer::font(const std::string&,const std::string&)const{return &lv_font_montserrat_14;}
Result<TextMetrics> Renderer::measure_text(const TextMeasureRequest& request){return Result<TextMetrics>::success({double(request.text.size()*7),14,11,std::nullopt,std::nullopt});}
Result<AssetMetrics> Renderer::measure_asset(const AssetReference&){return Result<AssetMetrics>::failure(sc_error("test_boundary","Asset measurement is outside this interaction fixture"));}
}
struct Fixture {Board board{{}};RevisionStore store{board};AssetCache assets{store,1024};Diagnostics diagnostics;Renderer renderer{board,assets,diagnostics};Fixture(){renderer.present({});}};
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
void native_editor_stages_focus_replace_and_commit(){
    Fixture f;RenderFrame frame;frame.screen_instance_id=17;frame.plugin_session_id=4;frame.focus_id="field";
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
// Text entry screen: both modes end in the same focus + text(replace) + activate commit and cancel stages nothing.
struct EntryFixture {
    Fixture f;std::vector<InputEvent> output;std::function<void(InputEvent)> sink=[this](InputEvent e){output.push_back(std::move(e));};
    EntryFixture(ControlScheme scheme,bool touch,const std::string& initial="old",bool secret=false){
        f.renderer.entry_controls(scheme,touch);
        RenderFrame frame;frame.screen_instance_id=17;frame.plugin_session_id=4;frame.focus_id="field";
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
void entry_grid_mode_types_with_arrows_and_discards_on_back(){
    EntryFixture t(ControlScheme::cross,false);
    CHECK(t.send(event(InputEvent::Kind::activate)));
    CHECK(t.send(event(InputEvent::Kind::activate))); // first key of the grid is "1"
    CHECK(t.send(toward(InputEvent::Direction::down))); // q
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
    CHECK(t.output.size()==3&&t.output[1].text=="old1q"&&t.output[1].edit_mode==InputEvent::EditMode::replace);
}
void entry_touch_and_buttons_switch_between_modes(){
    EntryFixture t(ControlScheme::encoder,true);
    CHECK(t.send(event(InputEvent::Kind::activate))); // opened by the wheel: scan mode
    auto down=event(InputEvent::Kind::pointer_down);down.x=5;down.y=5;CHECK(t.send(down)); // touch: grid, draft kept
    CHECK(t.send(event(InputEvent::Kind::activate)));  // grid select appends "1" (scan would open a group)
    auto wheel=event(InputEvent::Kind::focus_next);wheel.source=InputEvent::Source::encoder;
    CHECK(t.send(wheel)); // wheel after touch: back to scan
    CHECK(t.send(key("Enter")));
    CHECK(t.output.size()==3&&t.output[1].text=="old1");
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
int main(){modal_ownership_and_reentrant_completion();composition_unicode_replacement_and_cancel();numeric_dialog_rejects_incomplete_and_out_of_range();native_editor_stages_focus_replace_and_commit();entry_scan_mode_types_through_two_levels_and_commits();entry_scan_mode_cancel_stages_nothing();entry_grid_mode_types_with_arrows_and_discards_on_back();entry_touch_and_buttons_switch_between_modes();entry_secret_and_charset_limits_hold_in_both_modes();std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_interactions\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
