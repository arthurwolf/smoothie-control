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
Status Renderer::present(RenderFrame frame){static lv_obj_t surface;surface_=&surface;frame_=std::move(frame);recovery_visible_=false;return {};}
const lv_font_t* Renderer::font(const std::string&,const std::string&)const{return &lv_font_montserrat_14;}
Result<TextMetrics> Renderer::measure_text(const TextMeasureRequest& request){return Result<TextMetrics>::success({double(request.text.size()*7),14,11});}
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
int main(){modal_ownership_and_reentrant_completion();composition_unicode_replacement_and_cancel();numeric_dialog_rejects_incomplete_and_out_of_range();native_editor_stages_focus_replace_and_commit();std::cout<<"{\"type\":\"result\",\"suite\":\"firmware_interactions\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";}
