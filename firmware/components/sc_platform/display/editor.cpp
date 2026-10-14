#include "sc_platform/renderer.hpp"
#include <cmath>
namespace smoothie_control::platform {
namespace {
void erase_character(std::string& text){
    if(text.empty())return;
    size_t offset=text.size()-1;
    while(offset&&(static_cast<unsigned char>(text[offset])&0xc0)==0x80)--offset;
    text.resize(offset);
}
// Reject malformed UTF-8, surrogate scalars and overlong sequences.
// Both drafts and the transient preedit are bounded before retaining input.
bool valid_edit(const std::string& text,size_t scalars,bool numeric){
    if(text.size()>4096)return false;
    size_t count=0;
    for(size_t i=0;i<text.size();){
        const auto first=static_cast<unsigned char>(text[i++]);uint32_t value=first;unsigned trailing=0;uint32_t minimum=0;
        if(first>=0xc2&&first<=0xdf){value=first&31;trailing=1;minimum=0x80;}
        else if(first>=0xe0&&first<=0xef){value=first&15;trailing=2;minimum=0x800;}
        else if(first>=0xf0&&first<=0xf4){value=first&7;trailing=3;minimum=0x10000;}
        else if(first>=0x80)return false;
        if(trailing>text.size()-i)return false;
        for(unsigned n=0;n<trailing;++n){auto byte=static_cast<unsigned char>(text[i++]);if((byte&0xc0)!=0x80)return false;value=(value<<6)|(byte&63);}
        if(value<minimum||value>0x10ffff||(value>=0xd800&&value<=0xdfff)||++count>scalars)return false;
        if(numeric&&!((value>='0'&&value<='9')||value=='.'||value=='-'||value=='+'||value=='e'||value=='E'))return false;
    }
    return true;
}
bool contains(const Rect& r,double x,double y){return x>=r.x&&y>=r.y&&x<r.x+r.width&&y<r.y+r.height;}
}
std::vector<std::string> Renderer::keyboard_keys()const{
    const bool numeric=editor_?editor_->numeric:(dialog_&&dialog_->input&&dialog_->input->kind==DialogInput::Kind::number);
    if(numeric)return {"1","2","3","4","5","6","7","8","9","0",".","-","+","e","Back","Done"};
    std::vector<std::string> keys;
    // Two character pages are explicit. UTF-8 pasted/input-device text also uses
    // this draft path; deleting always removes one complete code point.
    const std::string alphabet=keyboard_page_==0?"abcdefghijklmnopqrstuvwxyz":keyboard_page_==1?"ABCDEFGHIJKLMNOPQRSTUVWXYZ":"0123456789.,:/_-@+!?=()[]%";
    for(char ch:alphabet)keys.push_back(std::string(1,ch));
    keys.insert(keys.end(),{"Space","Back","Page","Done"});return keys;
}
void Renderer::paint_keyboard(lv_layer_t* layer){
    const auto keys=keyboard_keys();const size_t columns=6;
    for(size_t i=0;i<keys.size();++i){
        lv_area_t bounds{int32_t(62+(i%columns)*39),int32_t(152+(i/columns)*20),int32_t(98+(i%columns)*39),int32_t(170+(i/columns)*20)};
        lv_draw_rect_dsc_t box;lv_draw_rect_dsc_init(&box);box.bg_color=lv_color_hex(i==keyboard_selection_?0x3b5879:0x243447);box.bg_opa=LV_OPA_COVER;box.radius=2;
        box.border_width=i==keyboard_selection_?1:0;box.border_color=lv_color_hex(0xffffff);lv_draw_rect(layer,&box,&bounds);
        lv_draw_label_dsc_t label;lv_draw_label_dsc_init(&label);label.text=keys[i].c_str();label.text_local=1;label.font=&lv_font_montserrat_14;label.color=lv_color_hex(0xf1f5fa);lv_draw_label(layer,&label,&bounds);
    }
}
bool Renderer::keyboard_input(const InputEvent& incoming,std::string& draft,size_t limit,bool numeric,std::function<void()> accept){
    InputEvent e=incoming;
    if(e.kind==InputEvent::Kind::key&&e.pressed&&(e.key=="Tab"||e.key=="ArrowRight"||e.key=="ArrowDown"||e.key=="ArrowLeft"||e.key=="ArrowUp")){
        const bool reverse=e.key=="ArrowLeft"||e.key=="ArrowUp"||std::find(e.modifiers.begin(),e.modifiers.end(),"shift")!=e.modifiers.end();
        e.kind=reverse?InputEvent::Kind::focus_previous:InputEvent::Kind::focus_next;
    }
    limit=std::min<size_t>(limit,4096);
    auto edit=[&](const std::string& text,bool replace){
        if(text.size()>4096||(!replace&&text.size()>4096-std::min<size_t>(draft.size(),4096)))return;
        auto candidate=replace?text:draft+text;
        if(valid_edit(candidate,limit,numeric))draft=std::move(candidate);
    };
    auto append=[&](const std::string& text){edit(text,false);};
    if(e.kind==InputEvent::Kind::composition_start){composing_=true;composition_text_.clear();invalidate();return true;}
    if(e.kind==InputEvent::Kind::composition_update){
        if(composing_&&valid_edit(e.text,limit,numeric)&&e.text.size()<=4096-std::min<size_t>(draft.size(),4096))composition_text_=e.text;
        invalidate();return true;
    }
    if(e.kind==InputEvent::Kind::composition_end){
        // End carries the final text. An empty end cancels the preedit; updates
        // never enter the draft, so a committed sequence is appended only once.
        if(composing_)edit(e.text,e.edit_mode==InputEvent::EditMode::replace);
        composing_=false;composition_text_.clear();invalidate();return true;
    }
    if(composing_)return true; // Enter, touch Done and text cannot commit preedit.
    auto keys=keyboard_keys();keyboard_selection_=std::min(keyboard_selection_,keys.size()-1);
    if(e.kind==InputEvent::Kind::focus_next||e.kind==InputEvent::Kind::adjust)
        keyboard_selection_=(keyboard_selection_+keys.size()+(e.delta<0?-1:1))%keys.size();
    if(e.kind==InputEvent::Kind::focus_previous)keyboard_selection_=(keyboard_selection_+keys.size()-1)%keys.size();
    if(e.kind==InputEvent::Kind::joystick){
        const double axis=std::abs(e.y)>=std::abs(e.x)?e.y:e.x;
        const int direction=std::abs(axis)>0.5?(axis<0?-1:1):0;
        if(direction&&direction!=keyboard_joystick_direction_)keyboard_selection_=(keyboard_selection_+keys.size()+direction)%keys.size();
        keyboard_joystick_direction_=direction;
    }
    if(e.kind==InputEvent::Kind::text)edit(e.text,e.edit_mode==InputEvent::EditMode::replace);
    if(e.kind==InputEvent::Kind::key&&e.pressed){if(e.key=="Backspace")erase_character(draft);if(e.key=="Enter"){accept();return true;}}
    auto hit=[&]()->std::optional<size_t>{
        if(e.x<62||e.x>=296||e.y<152||e.y>=252)return {};
        auto index=size_t((e.y-152)/20)*6+size_t((e.x-62)/39);return index<keys.size()?std::optional<size_t>{index}:std::nullopt;
    };
    if(e.kind==InputEvent::Kind::pointer_down)pressed_key_=hit();
    if(e.kind==InputEvent::Kind::pointer_cancel)pressed_key_.reset();
    bool activate=e.kind==InputEvent::Kind::activate;
    if(e.kind==InputEvent::Kind::pointer_up){auto key=hit();activate=key&&pressed_key_&&*key==*pressed_key_;if(activate)keyboard_selection_=*key;pressed_key_.reset();}
    if(activate){const auto key=keys[keyboard_selection_];
        if(key=="Done"){accept();return true;}
        if(key=="Back")erase_character(draft);
        else if(key=="Page")keyboard_page_=(keyboard_page_+1)%3;
        else append(key=="Space"?" ":key);
    }
    invalidate();return true;
}
void Renderer::cancel_editor(){composing_=false;composition_text_.clear();editor_.reset();editor_result_={};keyboard_visible_=false;pressed_node_.reset();pressed_key_.reset();invalidate();}
bool Renderer::content_input(const InputEvent& e,std::function<void(InputEvent)> output){
    if(recovery_visible_)return recovery_input(e);
    if(editor_){
        if(e.kind==InputEvent::Kind::back||(e.kind==InputEvent::Kind::key&&e.pressed&&e.key=="Escape")){cancel_editor();return true;}
        return keyboard_input(e,editor_->draft,editor_->max_length,editor_->numeric,[this]{
            auto editor=std::move(*editor_);auto result=std::move(editor_result_);cancel_editor();
            if(!result)return;
            InputEvent focus;focus.kind=InputEvent::Kind::focus;focus.node_id=editor.node_id;result(focus);
            InputEvent text;text.kind=InputEvent::Kind::text;text.text=std::move(editor.draft);text.edit_mode=InputEvent::EditMode::replace;result(text);
            InputEvent commit;commit.kind=InputEvent::Kind::activate;result(commit);
        });
    }
    const RenderNode* hit=nullptr;
    for(auto i=frame_.nodes.rbegin();i!=frame_.nodes.rend();++i)if(i->interaction.enabled&&contains(i->bounds,e.x,e.y)&&contains(i->clip,e.x,e.y)){hit=&*i;break;}
    if(e.kind==InputEvent::Kind::pointer_down){pressed_node_=hit?std::optional<std::string>{hit->id}:std::nullopt;pointer_x_=pointer_start_x_=e.x;pointer_y_=pointer_start_y_=e.y;dragging_=false;}
    if(e.kind==InputEvent::Kind::pointer_move&&pressed_node_){
        if(!dragging_&&std::hypot(e.x-pointer_start_x_,e.y-pointer_start_y_)>=10){dragging_=true;InputEvent cancel;cancel.kind=InputEvent::Kind::pointer_cancel;cancel.id=e.id;output(cancel);}
        if(dragging_){InputEvent scroll;scroll.kind=InputEvent::Kind::scroll;scroll.node_id=*pressed_node_;scroll.dx=pointer_x_-e.x;scroll.dy=pointer_y_-e.y;output(scroll);pointer_x_=e.x;pointer_y_=e.y;return true;}
    }
    if(e.kind==InputEvent::Kind::pointer_up&&dragging_){dragging_=false;pressed_node_.reset();return true;}
    if(e.kind==InputEvent::Kind::pointer_cancel)pressed_node_.reset();
    const RenderNode* edit=nullptr;
    if(e.kind==InputEvent::Kind::pointer_up){
        if(hit&&pressed_node_&&*pressed_node_==hit->id){
            if(hit->kind==PrimitiveKind::number_input||hit->kind==PrimitiveKind::text_input)edit=hit;
            if(hit->kind==PrimitiveKind::list){
                const auto face=font(hit->style.text_role.value_or("body"),frame_.theme_tokens?frame_.theme_tokens->id:std::string{});
                auto row=size_t((e.y-hit->bounds.y)/(face->line_height+6));
                if(row<hit->list_items.size()){InputEvent cancel;cancel.kind=InputEvent::Kind::pointer_cancel;cancel.id=e.id;output(cancel);InputEvent select;select.kind=InputEvent::Kind::select_item;select.node_id=hit->id;select.item_key=hit->list_items[row].key;output(std::move(select));}
                pressed_node_.reset();return true; // stable-key selection stages; Activate commits separately
            }
        }
        pressed_node_.reset();
    }
    if(e.kind==InputEvent::Kind::activate&&frame_.focus_id)for(const auto& node:frame_.nodes)
        if(node.id==*frame_.focus_id&&node.interaction.enabled&&(node.kind==PrimitiveKind::number_input||node.kind==PrimitiveKind::text_input))edit=&node;
    if(!edit)return false;
    Editor draft;draft.node_id=edit->id;draft.numeric=edit->kind==PrimitiveKind::number_input;draft.max_length=std::min<size_t>(edit->max_length.value_or(256),4096);draft.screen=frame_.screen_instance_id;draft.plugin=frame_.plugin_session_id;
    if(edit->value){if(auto text=std::get_if<std::string>(&edit->value->data))draft.draft=*text;
        if(auto number=std::get_if<double>(&edit->value->data)){char value[48];snprintf(value,sizeof(value),"%.8g",*number);draft.draft=value;}}
    if(!valid_edit(draft.draft,draft.max_length,draft.numeric))return false;
    if(e.kind==InputEvent::Kind::pointer_up){InputEvent cancel;cancel.kind=InputEvent::Kind::pointer_cancel;cancel.id=e.id;output(cancel);}
    editor_=std::move(draft);editor_result_=std::move(output);keyboard_visible_=true;keyboard_page_=0;keyboard_selection_=0;keyboard_joystick_direction_=0;invalidate();return true;
}
bool Renderer::recovery_input(const InputEvent& e){
    if(!recovery_visible_)return false;
    if(recovery_choices_.empty())return true;
    if(e.kind==InputEvent::Kind::focus_next||e.kind==InputEvent::Kind::adjust)recovery_selection_=(recovery_selection_+recovery_choices_.size()+(e.delta<0?-1:1))%recovery_choices_.size();
    if(e.kind==InputEvent::Kind::focus_previous)recovery_selection_=(recovery_selection_+recovery_choices_.size()-1)%recovery_choices_.size();
    auto hit=[&]()->std::optional<size_t>{if(e.x<80||e.x>=280||e.y<216)return {};auto index=size_t((e.y-216)/28);return index<recovery_choices_.size()?std::optional<size_t>{index}:std::nullopt;};
    if(e.kind==InputEvent::Kind::pointer_down)pressed_choice_=hit();
    if(e.kind==InputEvent::Kind::pointer_cancel)pressed_choice_.reset();
    bool activate=e.kind==InputEvent::Kind::activate;
    if(e.kind==InputEvent::Kind::pointer_up){auto index=hit();activate=index&&pressed_choice_&&*index==*pressed_choice_;if(activate)recovery_selection_=*index;pressed_choice_.reset();}
    if(activate){auto callback=recovery_choices_[recovery_selection_].second;if(callback)callback();}
    invalidate();return true;
}
}
