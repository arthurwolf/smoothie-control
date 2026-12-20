#include "alarm_overlay.hpp"
#include "sc_platform/renderer.hpp"
#include "sc_platform/recovery_geometry.hpp"
#include "sc_platform/sd_fonts.hpp"
#include <algorithm>
#include <cmath>
namespace smoothie_control::platform {
namespace {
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
int64_t Renderer::entry_clock_ms(){return esp_timer_get_time()/1000;}
entry::View Renderer::entry_view(){
    const auto& viewport=frame_->viewport;
    return entry_->layout(int(viewport.width),int(viewport.height),viewport.shape==Viewport::Shape::round,entry_clock_ms(),composition_text_);
}
void Renderer::reveal_expired(lv_timer_t* timer){
    auto* self=static_cast<Renderer*>(lv_timer_get_user_data(timer));
    self->reveal_timer_=nullptr; // a one-shot timer deletes itself after this callback
    self->invalidate();
}
void Renderer::drop_reveal_timer(){if(reveal_timer_){lv_timer_delete(reveal_timer_);reveal_timer_=nullptr;}}
void Renderer::arm_reveal_timer(){
    drop_reveal_timer();
    reveal_timer_=lv_timer_create(&Renderer::reveal_expired,entry::reveal_ms+20,this);
    if(reveal_timer_)lv_timer_set_repeat_count(reveal_timer_,1);
}
// The entry screen covers the whole viewport (the host round mask is applied afterwards), so the legacy editor
// panel drawn before this call is never visible. Every rectangle comes from entry::Model::layout.
void Renderer::paint_entry(lv_layer_t* layer){
    const auto view=entry_view();const auto ink=chrome();
#if CONFIG_SC_BOARD_WS_349_BAR
    // Include the counter even when it is currently empty. It appears near the length limit.
    entry_header_rows_=view.counter_box.y+view.counter_box.h;
#endif
    const bool multiline=entry_->config().charset==entry::Charset::multiline;
    const int width=frame_->viewport.width>0?int(frame_->viewport.width):360,height=frame_->viewport.height>0?int(frame_->viewport.height):360;
    auto bounds_of=[](const entry::Box& b){return lv_area_t{int32_t(b.x),int32_t(b.y),int32_t(b.x+b.w-1),int32_t(b.y+b.h-1)};};
    auto fill=[&](const entry::Box& b,const palette::Rgba& color,const palette::Rgba* border,int radius){
        auto area=bounds_of(b);lv_draw_rect_dsc_t box;lv_draw_rect_dsc_init(&box);
        box.bg_color=lv_color_hex(color.packed());box.bg_opa=LV_OPA_COVER;box.radius=radius;
        if(border){box.border_width=1;box.border_color=lv_color_hex(border->packed());}else box.border_width=0;
        lv_draw_rect(layer,&box,&area);
    };
    auto write=[&](const entry::Box& b,const std::string& text,const palette::Rgba& color,lv_text_align_t align,
                   int size=14,bool top_aligned=false){
        if(text.empty()||b.w<=0)return;
        const lv_font_t* face=sd_fonts::face(size);
        auto area=bounds_of(b);const int32_t pad=top_aligned?3:(b.h-face->line_height)/2;if(pad>0){area.y1+=pad;}
        lv_draw_label_dsc_t label;lv_draw_label_dsc_init(&label);label.text=text.c_str();label.text_local=1;label.font=face;
        label.color=lv_color_hex(color.packed());label.align=align;lv_draw_label(layer,&label,&area);
    };
    fill(entry::Box{0,0,width,height},ink.panel,nullptr,0);
    const bool small_round_number=frame_->viewport.shape==Viewport::Shape::round && std::min(width,height)>=160 &&
        std::min(width,height)<230 && entry_->config().charset==entry::Charset::number;
    write(view.title_box,view.title,ink.text,LV_TEXT_ALIGN_CENTER,small_round_number?12:14,view.title_box.h>22);
    fill(view.draft_box,ink.key,&ink.panel_border,4);
    auto inner=view.draft_box;inner.x+=6;inner.w=std::max(1,inner.w-12);
    write(inner,view.draft,ink.key_text,LV_TEXT_ALIGN_LEFT,14,multiline);
    write(view.counter_box,view.counter,ink.text,LV_TEXT_ALIGN_CENTER,small_round_number?12:14);
    write(view.hint_box,view.hint,ink.text,LV_TEXT_ALIGN_CENTER);
    for(const auto& cell:view.cells){
        fill(cell.box,cell.selected?ink.selected_fill:ink.key,cell.selected?&ink.selected_border:nullptr,3);
        write(cell.box,cell.label,cell.selected?ink.selected_text:ink.key_text,LV_TEXT_ALIGN_CENTER,multiline?12:14);
    }
}
bool Renderer::paint_editor(lv_layer_t* layer){
    if(!entry_)return false;
    paint_entry(layer);
    return true;
}
// Maps host input onto entry-model steps. Commit and cancel leave through `accept` / cancel_editor(); nothing is
// staged for the core until Done (single commit semantics, as the legacy keyboard).
bool Renderer::entry_input(const InputEvent& e,const std::function<void()>& accept,const std::function<void()>& cancel){
    auto& model=*entry_;const auto& config=model.config();const int64_t now=entry_clock_ms();
    const auto& viewport=frame_->viewport;
    model.set_viewport(int(viewport.width),int(viewport.height),viewport.shape==Viewport::Shape::round);
    auto step=[&](entry::Op op,const std::string& text={},size_t index=0){entry::Step s;s.op=op;s.text=text;s.index=index;s.now_ms=now;model.apply(s);};
    auto finish=[&](bool draft_only=false){
        if(model.outcome()==entry::Outcome::committed){drop_reveal_timer();accept();return true;}
        if(model.outcome()==entry::Outcome::cancelled){if(cancel)cancel();else cancel_editor();return true;}
        if(model.reveal_active(now))arm_reveal_timer();else drop_reveal_timer();
#if CONFIG_SC_BOARD_WS_349_BAR
        // The sequential controller needs a full-width prefix. Selection, shift,
        // page and mode changes still invalidate the whole keyboard.
        if(draft_only && surface_ && !refresh_requested_ && entry_header_rows_>0 &&
           entry_header_rows_<viewport.height && viewport.width==board_.profile().width){
            unchanged_rows_=0;
            const lv_area_t header{0,0,int32_t(viewport.width)-1,entry_header_rows_-1};
            lv_obj_invalidate_area(surface_,&header);
            refresh_requested_=true;
            return true;
        }
#else
        (void)draft_only;
#endif
        invalidate();return true;
    };
    using Kind=InputEvent::Kind;
    if(e.kind==Kind::composition_start){composing_=true;composition_text_.clear();invalidate();return true;}
    if(e.kind==Kind::composition_update){
        if(composing_&&e.text.size()<=4096&&entry::valid_text(e.text,config.max_length,config.charset))composition_text_=e.text;
        invalidate();return true;
    }
    if(e.kind==Kind::composition_end){
        // End carries the final text; an empty end cancels the preedit. Updates never enter the draft.
        if(composing_)step(e.edit_mode==InputEvent::EditMode::replace?entry::Op::replace:entry::Op::text,e.text);
        composing_=false;composition_text_.clear();return finish();
    }
    if(composing_)return true; // Enter, touch Done and text cannot commit preedit.
    // Touch plus wheel or buttons: the latest kind of input decides the mode; the draft is kept.
    const bool hybrid=entry_touch_&&(entry_scheme_==ControlScheme::encoder||entry_scheme_==ControlScheme::two_button);
    const bool from_buttons=e.source==InputEvent::Source::encoder||e.source==InputEvent::Source::button;
    const bool is_step=e.kind==Kind::focus_next||e.kind==Kind::focus_previous||e.kind==Kind::adjust||e.kind==Kind::activate;
    if(hybrid&&model.mode()==entry::Mode::grid&&from_buttons&&is_step){model.set_mode(entry::Mode::scan);invalidate();return true;}
    if(hybrid&&model.mode()==entry::Mode::scan&&e.kind==Kind::pointer_down){model.set_mode(entry::Mode::grid);pressed_key_.reset();invalidate();return true;}
    auto hit=[&]()->std::optional<size_t>{
        const auto view=entry_view();
        for(size_t i=0;i<view.cells.size();++i){const auto& b=view.cells[i].box;if(e.x>=b.x&&e.x<b.x+b.w&&e.y>=b.y&&e.y<b.y+b.h)return i;}
        return std::nullopt;
    };
    const bool grid=model.mode()==entry::Mode::grid;
    std::optional<entry::Op> op;size_t index=0;std::string text;
    if(e.kind==Kind::focus_next)op=entry::Op::next;
    else if(e.kind==Kind::focus_previous)op=entry::Op::previous;
    else if(e.kind==Kind::scroll)op=e.dy<0?entry::Op::previous:entry::Op::next;
    else if(e.kind==Kind::adjust)op=e.delta<0?entry::Op::previous:entry::Op::next;
    else if(e.kind==Kind::activate)op=entry::Op::select;
    else if(e.kind==Kind::focus_move){
        op=e.direction==InputEvent::Direction::up?entry::Op::up:e.direction==InputEvent::Direction::down?entry::Op::down:e.direction==InputEvent::Direction::left?entry::Op::left:entry::Op::right;
    }else if(e.kind==Kind::text){op=e.edit_mode==InputEvent::EditMode::replace?entry::Op::replace:entry::Op::text;text=e.text;}
    else if(e.kind==Kind::joystick){
        // Edge-triggered on the dominant axis: one step per push, not per sample.
        const bool vertical=std::abs(e.y)>=std::abs(e.x);const double axis=vertical?e.y:e.x;
        const int direction=std::abs(axis)>0.5?(vertical?(axis<0?1:2):(axis<0?3:4)):0;
        if(direction&&direction!=keyboard_joystick_direction_)op=direction==1?entry::Op::up:direction==2?entry::Op::down:direction==3?entry::Op::left:entry::Op::right;
        keyboard_joystick_direction_=direction;
    }else if(e.kind==Kind::key&&e.pressed){
        const bool reverse=std::find(e.modifiers.begin(),e.modifiers.end(),"shift")!=e.modifiers.end();
        if(e.key=="Tab")op=reverse?entry::Op::previous:entry::Op::next;
        else if(e.key=="ArrowUp")op=entry::Op::up;
        else if(e.key=="ArrowDown")op=entry::Op::down;
        else if(e.key=="ArrowLeft")op=entry::Op::left;
        else if(e.key=="ArrowRight")op=entry::Op::right;
        else if(e.key=="Backspace")op=entry::Op::backspace;
        else if(e.key=="Enter"){
            const bool explicit_commit = std::find(e.modifiers.begin(), e.modifiers.end(), "control") != e.modifiers.end();
            if(config.charset==entry::Charset::multiline&&!explicit_commit){op=entry::Op::text;text="\n";}
            else op=entry::Op::done;
        }
    }else if(e.kind==Kind::pointer_down){if(grid)pressed_key_=hit();}
    else if(e.kind==Kind::pointer_cancel)pressed_key_.reset();
    else if(e.kind==Kind::pointer_up){
        const auto key=hit();
        if(grid&&key&&pressed_key_&&*key==*pressed_key_){op=entry::Op::pick;index=*key;}
        pressed_key_.reset();
    }
    // Pointer tracking alone changes no visible state. Keep any reveal timer armed.
    if(!op)return true;
    step(*op,text,index);
    return finish(*op==entry::Op::text || *op==entry::Op::replace || *op==entry::Op::backspace);
}
void Renderer::cancel_editor(){drop_reveal_timer();entry_.reset();composing_=false;composition_text_.clear();editor_.reset();editor_result_={};host_entry_result_={};pressed_node_.reset();pressed_key_.reset();invalidate();}

Status Renderer::show_text_entry(entry::Config config, std::function<void(bool, std::string)> done) {
    if (recovery_visible_ || dialog_ || entry_ || !done)
        return Status::failure("editor_busy", "Another panel interaction is active");
    entry_.emplace(std::move(config));
    host_entry_result_ = std::move(done);
    invalidate();
    return {};
}

void Renderer::cancel_host_text_entry() {
    if (host_entry_result_) cancel_editor();
}

bool Renderer::content_input(const InputEvent& e,std::function<void(InputEvent)> output){
    if (alarm_overlay_visible()) return false;
    if(recovery_visible_)return recovery_input(e);
    if(host_entry_result_){
        const auto finish=[this](bool accepted){
            auto text=entry_->draft();
            auto done=std::move(host_entry_result_);
            cancel_editor();
            done(accepted,std::move(text));
        };
        if(e.kind==InputEvent::Kind::back||(e.kind==InputEvent::Kind::key&&e.pressed&&e.key=="Escape")){finish(false);return true;}
        return entry_input(e,[&]{finish(true);},[&]{finish(false);});
    }
    if(editor_){
        if(e.kind==InputEvent::Kind::back||(e.kind==InputEvent::Kind::key&&e.pressed&&e.key=="Escape")){cancel_editor();return true;}
        return entry_input(e,[this]{
            auto editor=std::move(*editor_);editor.draft=entry_->draft();auto result=std::move(editor_result_);cancel_editor();
            if(!result)return;
            InputEvent focus;focus.kind=InputEvent::Kind::focus;focus.node_id=editor.node_id;result(focus);
            InputEvent text;text.kind=InputEvent::Kind::text;text.text=std::move(editor.draft);text.edit_mode=InputEvent::EditMode::replace;result(text);
            InputEvent commit;commit.kind=InputEvent::Kind::activate;result(commit);
        });
    }
    const RenderNode* hit=nullptr;
    for(auto i=frame_->nodes.rbegin();i!=frame_->nodes.rend();++i)if(i->interaction.enabled&&contains(i->bounds,e.x,e.y)&&contains(i->clip,e.x,e.y)){hit=&*i;break;}
    const auto cancel_pointer = [&] {
        InputEvent cancel;
        cancel.kind = InputEvent::Kind::pointer_cancel;
        cancel.source = e.source;
        cancel.id = e.id;
        cancel.timestamp = e.timestamp;
        output(std::move(cancel));
    };
    auto row_key = [&](const RenderNode &list) -> std::optional<std::string> {
        const auto face=font(list.style.text_role.value_or("body"),frame_->theme_tokens?frame_->theme_tokens->id:std::string{});
        const auto index=size_t((e.y-list.bounds.y)/list_row_height(list,face->line_height+6));
        if(index>=list.list_items.size())return {};
        return list.list_items[index].key;
    };
    if(e.kind==InputEvent::Kind::pointer_down){
        pressed_row_key_=hit&&hit->kind==PrimitiveKind::list?row_key(*hit):std::nullopt;
        pressed_node_=hit?std::optional<std::string>{hit->id}:std::nullopt;pointer_x_=pointer_start_x_=e.x;pointer_y_=pointer_start_y_=e.y;dragging_=false;}
    if(e.kind==InputEvent::Kind::pointer_move&&pressed_node_){
        if(!dragging_&&std::hypot(e.x-pointer_start_x_,e.y-pointer_start_y_)>=10){dragging_=true;cancel_pointer();}
        if(dragging_){InputEvent scroll;scroll.kind=InputEvent::Kind::scroll;scroll.node_id=*pressed_node_;scroll.dx=pointer_x_-e.x;scroll.dy=pointer_y_-e.y;output(scroll);pointer_x_=e.x;pointer_y_=e.y;return true;}
    }
    if(e.kind==InputEvent::Kind::pointer_up&&dragging_){dragging_=false;pressed_node_.reset();return true;}
    if(e.kind==InputEvent::Kind::pointer_cancel)pressed_node_.reset();
    const RenderNode* edit=nullptr;
    if(e.kind==InputEvent::Kind::pointer_up){
        if(hit&&pressed_node_&&*pressed_node_==hit->id){
            if(hit->kind==PrimitiveKind::number_input||hit->kind==PrimitiveKind::text_input)edit=hit;
            if(hit->kind==PrimitiveKind::list){
                const auto key=row_key(*hit);
                const auto id=hit->id;
                cancel_pointer();
                if(key && key==pressed_row_key_){
                    InputEvent select;
                    select.kind=InputEvent::Kind::select_item;
                    select.node_id=id;
                    select.item_key=*key;
                    output(std::move(select));
                }
                pressed_node_.reset();
                pressed_row_key_.reset();
                return true;
            }
        }
        pressed_node_.reset();
    }
    if(e.kind==InputEvent::Kind::activate&&frame_->focus_id)for(const auto& node:frame_->nodes)
        if(node.id==*frame_->focus_id&&node.interaction.enabled&&(node.kind==PrimitiveKind::number_input||node.kind==PrimitiveKind::text_input))edit=&node;
    if(!edit)return false;
    Editor draft;draft.node_id=edit->id;draft.numeric=edit->kind==PrimitiveKind::number_input;draft.max_length=std::min<size_t>(edit->max_length.value_or(256),4096);draft.screen=frame_->screen_instance_id;draft.plugin=frame_->plugin_session_id;
    if(edit->value){if(auto text=std::get_if<std::string>(&edit->value->data))draft.draft=*text;
        if(auto number=std::get_if<double>(&edit->value->data)){char value[48];snprintf(value,sizeof(value),"%.8g",*number);draft.draft=value;}}
    if (edit->interaction.error_reason && edit->text)
        draft.draft = *edit->text;
    if(!valid_edit(draft.draft,draft.max_length,draft.numeric))return false;
    if(e.kind==InputEvent::Kind::pointer_up)cancel_pointer();
    entry::Config config;
    config.charset=entry::charset_from(edit->charset.value_or(std::string{}),draft.numeric);
    config.secret=edit->secret;config.max_length=draft.max_length;config.initial=draft.draft;
    config.title=edit->a11y.label.value_or(std::string{});
    // Opened by touch the grid keyboard is the natural face; buttons and wheels scan (derive_mode decides, never configuration).
    config.mode=entry::derive_mode(entry_scheme_,entry_touch_,e.kind==InputEvent::Kind::pointer_up);
    editor_=std::move(draft);editor_result_=std::move(output);entry_.emplace(std::move(config));
    keyboard_joystick_direction_=0;pressed_key_.reset();invalidate();return true;
}
bool Renderer::recovery_input(const InputEvent& e){
    if(!recovery_visible_)return false;
    if (recovery_list_) return recovery_list_input(e);
    if (e.kind == InputEvent::Kind::back && recovery_back_ && !recovery_reading_) {
        auto back = recovery_back_;
        back();
        return true;
    }
    const auto geometry=recovery_geometry(board_.profile().width,board_.profile().height,!recovery_choices_.empty());
    if(e.kind==InputEvent::Kind::scroll){scroll_recovery(e.dy);return true;}
    if(recovery_drag_pointer_ && (e.kind==InputEvent::Kind::pointer_down || e.kind==InputEvent::Kind::pointer_move || e.kind==InputEvent::Kind::pointer_up || e.kind==InputEvent::Kind::pointer_cancel)){
        if(e.id==*recovery_drag_pointer_){
            if(e.kind==InputEvent::Kind::pointer_move){scroll_recovery(recovery_drag_y_-e.y);recovery_drag_y_=e.y;}
            if(e.kind==InputEvent::Kind::pointer_up||e.kind==InputEvent::Kind::pointer_cancel)recovery_drag_pointer_.reset();
        }
        return true;
    }
    if(e.kind==InputEvent::Kind::pointer_down && e.x>=geometry.text.x && e.x<geometry.text.x+geometry.text.width && e.y>=geometry.text.y && e.y<geometry.text.y+geometry.text.height){
        recovery_drag_pointer_=e.id;recovery_drag_y_=e.y;pressed_choice_.reset();return true;
    }
    const bool next=e.kind==InputEvent::Kind::focus_next || (e.kind==InputEvent::Kind::adjust && e.delta>0) ||
        (e.kind==InputEvent::Kind::focus_move && (e.direction==InputEvent::Direction::down||e.direction==InputEvent::Direction::right));
    const bool previous=e.kind==InputEvent::Kind::focus_previous || (e.kind==InputEvent::Kind::adjust && e.delta<0) ||
        (e.kind==InputEvent::Kind::focus_move && (e.direction==InputEvent::Direction::up||e.direction==InputEvent::Direction::left));
    if(recovery_reading_){
        if(next||previous||e.kind==InputEvent::Kind::back){scroll_recovery((next?1:-1)*std::max(14.0,geometry.text.height/3));return true;}
        if(e.kind==InputEvent::Kind::activate && !recovery_choices_.empty()){recovery_reading_=false;invalidate();return true;}
    }
    const size_t count=recovery_choices_.size()+(recovery_scroll_limit_>0?1:0);
    if(!count)return true;
    if(next)recovery_selection_=(recovery_selection_+1)%count;
    if(previous)recovery_selection_=(recovery_selection_+count-1)%count;
    auto hit=[&]()->std::optional<size_t>{
        for(size_t i=0;i<recovery_choices_.size();++i){const auto box=geometry.choice(i);if(e.x>=box.x&&e.x<box.x+box.width&&e.y>=box.y&&e.y<box.y+box.height)return i;}
        return {};
    };
    if(e.kind==InputEvent::Kind::pointer_down)pressed_choice_=hit();
    if(e.kind==InputEvent::Kind::pointer_cancel)pressed_choice_.reset();
    bool activate=e.kind==InputEvent::Kind::activate;
    if(e.kind==InputEvent::Kind::pointer_up){auto index=hit();activate=index&&pressed_choice_&&*index==*pressed_choice_;if(activate)recovery_selection_=*index;pressed_choice_.reset();}
    if(activate && recovery_selection_==recovery_choices_.size()){recovery_reading_=true;invalidate();return true;}
    if(activate && recovery_selection_<recovery_choices_.size()){recovery_reading_=false;auto callback=recovery_choices_[recovery_selection_].second;if(callback)callback();}
    invalidate();return true;
}

bool Renderer::recovery_list_input(const InputEvent &event) {
    using Kind = InputEvent::Kind;
    using Direction = InputEvent::Direction;
    auto &list = *recovery_list_;
    const auto &profile = board_.profile();
    const auto geometry = recovery_list_geometry(profile.width, profile.height, profile.round_panel);
    const auto count = list.labels.size();
    const auto clamp_scroll = [&](double value) { return std::clamp(value, 0.0, geometry.scroll_limit(count)); };
    const auto contains = [&](const Rect &box) {
        return event.x >= box.x && event.x < box.x + box.width &&
               event.y >= box.y && event.y < box.y + box.height;
    };
    const auto hit = [&]() -> std::optional<std::size_t> {
        if (contains(geometry.back)) return count;
        if (!contains(geometry.list)) return {};
        const auto row = static_cast<std::size_t>((event.y - geometry.list.y + list.scroll) / geometry.row_step);
        if (row < count && contains(geometry.row(row, list.scroll))) return row;
        return {};
    };

    bool activate = event.kind == Kind::activate;
    const bool next = event.kind == Kind::focus_next || (event.kind == Kind::adjust && event.delta > 0) ||
        (event.kind == Kind::focus_move && (event.direction == Direction::down || event.direction == Direction::right));
    const bool previous = event.kind == Kind::focus_previous || (event.kind == Kind::adjust && event.delta < 0) ||
        (event.kind == Kind::focus_move && (event.direction == Direction::up || event.direction == Direction::left));
    if (next || previous) {
        list.selected = next ? (list.selected + 1) % (count + 1) : (list.selected + count) % (count + 1);
        if (list.selected < count) {
            const auto row = geometry.row(list.selected, 0);
            const auto top = row.y - geometry.list.y;
            list.scroll = clamp_scroll(std::clamp(list.scroll, std::min(top, top + row.height - geometry.list.height), top));
        }
    } else if (event.kind == Kind::scroll && std::isfinite(event.dy)) {
        list.scroll = clamp_scroll(list.scroll + event.dy);
    } else if (event.kind == Kind::pointer_down && !list.pointer && (contains(geometry.list) || contains(geometry.back))) {
        list.pointer = event.id;
        list.down_y = list.pointer_y = event.y;
        list.pressed = hit();
        list.dragging = false;
    } else if (list.pointer == event.id && event.kind == Kind::pointer_move) {
        if (std::abs(event.y - list.down_y) >= 5) list.dragging = true;
        if (list.dragging && list.pressed != count) list.scroll = clamp_scroll(list.scroll + list.pointer_y - event.y);
        list.pointer_y = event.y;
    } else if (list.pointer == event.id && (event.kind == Kind::pointer_cancel || event.kind == Kind::pointer_up)) {
        const auto released = hit();
        if (event.kind == Kind::pointer_up && !list.dragging && released && released == list.pressed) {
            list.selected = *released;
            activate = true;
        }
        list.pointer.reset();
        list.pressed.reset();
    }

    if (event.kind == Kind::back || (activate && list.selected == count)) {
        if (auto back = list.back) {
            // The callback stages its own replacement. Do not refresh the outgoing list in between.
            back();
            return true;
        }
    } else if (activate && list.selected < count) {
        if (auto open = list.open) open(list.selected, list.scroll);
    }
    invalidate();
    return true;
}
}
