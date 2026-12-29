#include <string_view>
#include "internal.hpp"
#include "reorder_draft.hpp"
#include "output_drafts.hpp"
#include "probe_preview.hpp"
#include "probe_review.hpp"
#include "probe_records.hpp"
#include "probe_preferences.hpp"
#include <smoothie_control/press_recognizer.hpp>
#include <smoothie_control/screen_compiler.hpp>
#include <smoothie_control/gesture_navigation.hpp>
#include "definition_cache.hpp"
#include "navigation_graph.hpp"
#include "frame_compose.hpp"
#include "scene_cache.hpp"
#include "connection_recovery.hpp"
#include "text_memo.hpp"
#include "motion_toast.hpp"
#include "alarm_overlay.hpp"
#include "overlay_interaction.hpp"
#include <type_traits>
namespace smoothie_control::detail {
namespace {
/** Animation clock rate (components-v0.1 section 10.1). Content requests (`animate`) and the scroll-more indicator request (`min(20, limits.max_animation_fps)` while the frame holds a `~more.*` decoration) combine by max. */
double animation_fps(const ScreenSession& s,const Limits& limits){
 if(s.checked_animations.lock()!=s.definitions){
  s.widget_fps=0;
  for(const auto& kv:*s.definitions)s.widget_fps=std::max(s.widget_fps,kv.second->widget->animate_fps.value_or(0));
  s.checked_animations=s.definitions;
 }
 const double fps=std::max(s.definition->animate_fps.value_or(0),s.widget_fps);
 return std::min(double(limits.max_animation_fps),std::max(fps,s.frame&&s.has_more?double(more_fps):0.0));
}
/** Whole-millisecond frame interval; the same integer rule on every platform. */
std::uint64_t frame_interval(double fps){return std::uint64_t(std::floor(1000/fps));}
/** Copy the settings tree once, then walk only the private copy. */
JsonValue with_setting(const JsonValue& root,const std::string& key,const JsonValue& value){
 JsonValue updated=root;
 JsonValue* node=&updated;
 std::size_t start=0;
 for(;;){
  if(!std::holds_alternative<Object>(node->data))node->data=Object{};
  const auto dot=key.find('.',start);
  auto& child=std::get<Object>(node->data)[key.substr(start,dot-start)];
  if(dot==std::string::npos){child=value;return updated;}
  node=&child;
  start=dot+1;
 }
}
enum class MachineDelivery { none, setpoint, zero, feed, flow, speed, live_z, home_z, homing, work_coordinate, tool_selection, stop, playback, status_refresh, console };
const char* machine_delivery_key(MachineDelivery delivery) {
 switch(delivery) {
 case MachineDelivery::setpoint:return "output_setpoint_delivery";
 case MachineDelivery::zero:return "output_zero_delivery";
 case MachineDelivery::feed:return "override_feed_delivery";
 case MachineDelivery::flow:return "override_flow_delivery";
 case MachineDelivery::speed:return "override_speed_delivery";
 case MachineDelivery::live_z:return "live_z_delivery";
 case MachineDelivery::home_z:return "home_z_delivery";
 case MachineDelivery::homing:return "homing_delivery";
 case MachineDelivery::work_coordinate:return "work_coordinate_delivery";
 case MachineDelivery::tool_selection:return "tool_selection_delivery";
 case MachineDelivery::stop:return "stop_delivery";
 case MachineDelivery::playback:return "playback_delivery";
 case MachineDelivery::status_refresh:return "status_refresh_delivery";
 case MachineDelivery::console:return "console_delivery";
 case MachineDelivery::none:return nullptr;
 }
 return nullptr;
}
bool session_delivery(MachineDelivery delivery) {
 return delivery!=MachineDelivery::none&&delivery!=MachineDelivery::setpoint&&delivery!=MachineDelivery::zero&&
        delivery!=MachineDelivery::stop&&delivery!=MachineDelivery::playback&&delivery!=MachineDelivery::status_refresh&&
        delivery!=MachineDelivery::console;
}
JsonValue playback_delivery(MachineIntent::Kind kind,const char* delivery) {
 const char* action=kind==MachineIntent::Kind::job_pause?"Pause":"Resume";
 return JsonValue(Object{{"action",JsonValue(action)},{"delivery",JsonValue(delivery)}});
}
MachineDelivery authored_session_delivery(const MachineIntent& intent) {
 if(intent.kind==MachineIntent::Kind::set_babystep)return MachineDelivery::live_z;
 if(intent.kind==MachineIntent::Kind::set_z_offset)return MachineDelivery::home_z;
 if(intent.kind==MachineIntent::Kind::home)return MachineDelivery::homing;
 if(intent.kind==MachineIntent::Kind::set_work_offset)return MachineDelivery::work_coordinate;
 if(intent.kind==MachineIntent::Kind::set_tool)return MachineDelivery::tool_selection;
 if(intent.kind!=MachineIntent::Kind::set_override)return MachineDelivery::none;
 const auto& target=intent.target;
 if(target=="feed")return MachineDelivery::feed;
 if(target=="flow")return MachineDelivery::flow;
 if(target=="speed")return MachineDelivery::speed;
 return MachineDelivery::none;
}
struct Pending {
 enum class Kind{machine,plugin,sound,dialog,screen_edit};
 RequestKey key;
 Kind kind;
 U32 owner=0;
 std::optional<std::string> node_id;
 std::uint64_t started_at=0;
 std::optional<JsonValue> draft_value{};
 std::optional<std::string> edit_value{};
 std::optional<std::string> base_interface_id{};
 std::optional<ContentPath> edit_path{};
 std::optional<MachineIntent::Kind> machine_intent{};
 std::string picked_path{};
 std::string output_row{};
 bool return_to_picker_caller=false;
 double picker_session{},picker_epoch{};
 std::uint64_t controller_epoch=0;
 MachineDelivery machine_delivery=MachineDelivery::none;
};
const char* screen_delivery_key(MachineIntent::Kind kind){
 if(kind==MachineIntent::Kind::probe_cycle)return "probe_cycle_delivery";
 if(kind==MachineIntent::Kind::job_list)return "job_list_delivery";
 if(kind==MachineIntent::Kind::job_select)return "job_select_delivery";
 if(kind==MachineIntent::Kind::job_move||kind==MachineIntent::Kind::job_delete)return "file_delivery";
 if(kind==MachineIntent::Kind::job_start)return "job_start_delivery";
 if(kind==MachineIntent::Kind::job_cancel)return "job_cancel_delivery";
 return nullptr;
}
struct Modal {RequestKey key;U32 owner=0;DialogDefinition dialog;std::optional<U32> plugin_session_id;};
struct Candidate {RequestKey key;ContentPath path;Action::NavigationMode mode;std::string interface_id;std::uint64_t started_at=0;std::shared_ptr<const ScreenDefinition> definition;ContentPath screen_path;std::map<ContentPath,ThemeTokens> themes;bool reset_stack=false;std::optional<RequestKey> completion_key;std::optional<U32> plugin_session_id,owner_plugin_session_id;std::optional<std::uint64_t> scene_revision;std::optional<U32> context_owner={};bool passive_context=false;std::map<std::string,std::string> arguments={};std::string content_sha256={};std::optional<U32> reload_owner={};bool followed_route_alias=false;/** CoreReloadScreen: an edit that changes behaviour replaces the screen instead of failing. */bool live_reload=false;/** Frame composition: the reply awaited is the frame document, and the package default frame a start request carries. */bool awaiting_frame=false;std::optional<ContentPath> start_frame={};};
constexpr std::uint64_t context_hold_ms=2000;
struct ContextHold {U32 owner;I32 contact;double x,y;std::uint64_t due;std::optional<std::string> focus;};
struct Model {/** Package default frame (CoreStart); a screen may name another or opt out with `none`. */std::optional<ContentPath> default_frame;std::optional<ContextHold> context_hold;std::set<I32> touch_contacts;std::optional<I32> consumed_touch;std::optional<FavoriteConfiguration> favorites;std::optional<GestureConfiguration> gesture_configuration;std::optional<GestureNavigation> gesture_navigation;U32 session_id=1;std::uint64_t timer_serial=0,next_request=1,next_instance=1,revision=0,last_time=0,generation=0,session_revision=0,machine_revision=0,host_revision=0;std::vector<ScreenSession> stack;std::optional<Candidate> candidate;Object session;std::map<U32,Object> plugin_state;std::map<U32,std::uint64_t> plugin_state_revisions;std::map<U32,Pending> pending;MotionToasts toasts;std::map<U32,MachineIntent> toast_intents;std::vector<Modal> modals;std::set<U32> retired,retired_plugins;// Event roots are immutable until replaced, including during failed transactions.
 using Root=std::shared_ptr<const JsonValue>;
 std::shared_ptr<const ProbeProgress> probing;
 std::uint64_t probe_geometry_revision=0,probe_material_revision=0;
 std::uint64_t probe_painted_at=0;
 std::optional<std::uint64_t> probe_paint_due;
 std::shared_ptr<const std::vector<ProbeRecord>> probe_history;
 Root probe_archive;
 Root machine=std::make_shared<const JsonValue>(),settings=machine,network=machine,live=machine;
 std::vector<Rect> toast_ink;
 AlarmInteraction alarm;
 HomeInteraction home;
 bool controller_required=false,controller_connected=false;
 LostPlayback lost;
 bool deferred_entry_lifecycle=false;
 std::uint64_t connection_epoch=0;
 unsigned output_draft_owners=0;
 std::optional<ScreenSession> connection_recovery;
 std::optional<RequestKey> connection_attempt;
 bool shutdown=false;std::optional<ScError> last_error;std::optional<std::string> interface_id;/** Resolved themes shared by every screen with the same package theme (a full token copy per screen exhausts small heaps). */std::map<std::string,std::shared_ptr<const ThemeTokens>> resolved_themes;};
// Idle ticks cannot fail or emit effects under these deliberately conservative
// conditions. Do not clone the complete screen graph merely to advance its clock.
bool has_change_triggers(const NodeDefinition& node){
 if(!node.on_change.empty())return true;
 for(const auto& child:node.children)if(has_change_triggers(child))return true;
 return false;
}
bool watches_changes(const ScreenSession& screen){
 if(screen.checked_triggers.lock()!=screen.definition){
  const auto& d=*screen.definition;
  screen.has_triggers=!d.on_change.empty()||has_change_triggers(d.root);
  for(const auto& variant:d.variants)if(has_change_triggers(variant.root)){screen.has_triggers=true;break;}
  screen.checked_triggers=screen.definition;
 }
 return screen.has_triggers;
}
bool idle_tick(const Model& model,const RuntimeConfig& config){
 if(model.probe_paint_due||model.alarm.confirming||model.toasts.active()||model.context_hold||model.candidate||!model.pending.empty())return false;
 if(model.stack.empty())return true;
 const auto& screen=model.stack.back();
 return screen.timers.empty()&&animation_fps(screen,config.limits)==0&&!watches_changes(screen);
}
/** The theme tokens `screen` draws with: the base theme, then the package themes its definition names. */
std::shared_ptr<const ThemeTokens> resolved_theme_of(const RuntimeConfig& config,const ScreenSession& screen,std::map<std::string,std::shared_ptr<const ThemeTokens>>& memo){
 const bool shareable=!screen.plugin_session_id;
 const std::string key=screen.interface_id+'\n'+(screen.definition->theme?*screen.definition->theme:std::string())+'\n'+std::to_string(config.viewport.width)+'x'+std::to_string(config.viewport.height)+(config.viewport.shape==Viewport::Shape::round?'r':'s')+std::to_string(config.viewport.density)+'/'+std::to_string(config.viewport.pixels_per_mm);
 if(shareable){auto found=memo.find(key);if(found!=memo.end())return found->second;}
 ThemeResolutionConfig theme_config;theme_config.base=config.theme;theme_config.limits=config.limits;if(screen.theme_chain)theme_config.parents=*screen.theme_chain;
 if(screen.definition->theme&&screen.theme_chain){auto t=screen.theme_chain->find(*screen.definition->theme);if(t!=screen.theme_chain->end())theme_config.package_theme=t->second;}
 auto resolved=std::make_shared<const ThemeTokens>(apply_size_class(resolve_theme(theme_config).tokens,config.viewport));
 if(shareable){if(memo.size()>=4)memo.clear();memo[key]=resolved;}
 return resolved;
}
class Transaction {
 Model& m_;const RuntimeConfig& config_;RuntimeConfig* writable_config_;std::uint64_t now_;std::size_t actions_=0;bool menu_home_transition_=false;bool transitioning_=false;std::optional<U32> action_plugin_scope_;
 /** Optional decoded-screen memo and dispatch tracer; owned by the runtime, outside the transactional model (definition_cache.hpp). */
 DefinitionCache* definitions_;DispatchProfile* profile_;
 /** Memo of text measurements, owned by the runtime like the definition cache (text_memo.hpp). */
 TextMeasureMemo* text_memo_;
 /** Scenes laid out ahead of time, owned by the runtime too (scene_cache.hpp). */
 PrelaidScenes* prelaid_;
public:
 std::vector<CoreEffect> effects;
 /** How much of the visible screen's retained scene this dispatch may have invalidated (scene_cache.hpp). */
 Invalidation invalidation=Invalidation::none;
 void mark(Invalidation level){invalidation=stronger(invalidation,level);}
 Transaction(Model& m,const RuntimeConfig& c,RuntimeConfig* writable,std::uint64_t now,DefinitionCache* definitions=nullptr,DispatchProfile* profile=nullptr,TextMeasureMemo* text_memo=nullptr,PrelaidScenes* prelaid=nullptr):m_(m),config_(c),writable_config_(writable),now_(now),definitions_(definitions),profile_(profile),text_memo_(text_memo),prelaid_(prelaid){}
 ScreenSession* current(){return m_.stack.empty()?nullptr:&m_.stack.back();}
 // One burst per visible owner and actual device, independent of row order.
 bool has_pending_step(U32 owner,const std::string& row,const RequestKey* except=nullptr)const{
  return std::any_of(m_.pending.begin(),m_.pending.end(),[&](const auto& entry){
   const auto& job=entry.second;
   if(job.owner!=owner||(except&&job.key==*except))return false;
   return row.empty()?job.machine_intent==MachineIntent::Kind::jog:job.output_row==row;
  });
 }
 // The visible Back button is not the only way out. Hardware Back,
 // bookmarks and live reload must not dismiss the owner of Stop.
 bool probe_owns_screen() const{
  if(!m_.controller_connected||m_.stack.empty())return false;
  const auto& screen=m_.stack.back();
  if(screen.path!="shared/machine-v1/probing/review.yaml"&&
     screen.path!="shared/machine-v1/probing/fit_probe.yaml")return false;
  if(std::any_of(m_.pending.begin(),m_.pending.end(),[&](const auto& job){
   return job.second.owner==screen.id&&job.second.machine_intent==MachineIntent::Kind::probe_cycle;
  }))return true;
  const auto routine=screen.path=="shared/machine-v1/probing/fit_probe.yaml"?
   std::string("fit_probe"):string(field(m_.session,"probe_routine"));
  if(!m_.probing||m_.probing->routine!=routine)return false;
  const auto* caps=machine_field("capabilities");
  const auto* fields=caps?object(*caps):nullptr;
  return fields&&(boolean(field(*fields,"probe_stop"))||boolean(field(*fields,"probe_discard"))||
                  boolean(field(*fields,"probe_reconcile")));
 }
 Result<void> probe_navigation_denied() const{
  return Result<void>::failure(sc_error("navigation_busy","Finish or discard the probe cycle before leaving"));
 }
 bool connection_blocked() const { return m_.controller_required && !m_.controller_connected; }
 bool recovery_local_setup() const {const auto capability=config_.capabilities.find("controller_recovery_local_setup");return capability!=config_.capabilities.end()&&capability->second;}
 std::string recovery_setup_error() const {const auto* live=object(*m_.live);const auto* setup=live?field(*live,"pi_recovery"):nullptr;const auto* status=setup?object(*setup):nullptr;return status?string(field(*status,"message")):std::string{};}
 void reset_pointer_state(ScreenSession& screen) {
  screen.input.capture.reset();
  screen.input.pressed_id.reset();
  screen.input.repeat_gate.reset();
  for(auto& edit:screen.text_edits){edit.second.composition.clear();edit.second.is_composing=false;}
 }
 /** True when the screen has no `requires`, or the expression is known and true against the live machine facts. */
 bool requires_met(const ScreenSession& s,const ScreenDefinition& d){if(!d.requires_)return true;auto parsed=parse_binding(*d.requires_,config_.limits);if(!parsed.ok)return false;BindingSnapshot snapshot{s.state,m_.session,*m_.machine,config_.capabilities,{}};auto value=evaluate_binding(parsed.value,snapshot,config_.limits);const auto* flag=std::get_if<bool>(&value.value.data);return value.known&&flag&&*flag;}
 /** Swap the capability placeholder in or out of one screen; true when its definition changed. */
 bool apply_requires(ScreenSession& s){const auto real=s.authored?s.authored:s.definition;if(!real->requires_)return false;const bool met=requires_met(s,*real);if(met&&s.authored){s.definition=s.authored;s.authored.reset();s.cache={};s.scene.reset();return true;}if(!met&&!s.authored){s.authored=s.definition;s.definition=capability_placeholder_screen();s.cache={};s.scene.reset();return true;}return false;}
 void sync_connection_recovery() {
  auto* active=current();
  if(!active||m_.shutdown)return;
  if(connection_blocked()){
   if(m_.connection_recovery && m_.connection_recovery->id==active->id)return;
   if(m_.candidate&&!m_.candidate->reset_stack){
    effects.emplace_back(Cancel{m_.candidate->key});
    if(m_.candidate->completion_key)
     effects.emplace_back(RequestCompleted{*m_.candidate->completion_key,Result<JsonValue>::failure(
      sc_error("controller_disconnected","Controller connection interrupted navigation"))});
    m_.candidate.reset();
   }
   for(const auto& modal:m_.modals){
    effects.emplace_back(Cancel{modal.key});
    effects.emplace_back(RequestCompleted{modal.key,Result<JsonValue>::failure(sc_error("controller_disconnected","Controller connection interrupted the dialog"))});
    m_.pending.erase(modal.key.request_id);
   }
   m_.modals.clear();
   m_.context_hold.reset();
   m_.touch_contacts.clear();
   m_.consumed_touch.reset();
   reset_pointer_state(*active);
   ScreenSession recovery;
   recovery.id=active->id;
   recovery.interface_id=active->interface_id;
   const auto capability=config_.capabilities.find("controller_recovery_host_setup");
   const auto local_setup=config_.capabilities.find("controller_recovery_local_setup");
   recovery.definition=connection_recovery_screen(capability!=config_.capabilities.end()&&capability->second,
    local_setup!=config_.capabilities.end()&&local_setup->second,m_.lost);
   recovery.input.focus_id=recovery.definition->initial_focus;
   recovery.lifecycle=ScreenLifecycle::visible;
   m_.connection_recovery=std::move(recovery);
   mark(Invalidation::scene);
  }else if(m_.connection_recovery){
   m_.connection_recovery.reset();
   reset_pointer_state(*active);
   active->scene.reset();
   active->frame.reset();
   mark(Invalidation::scene);
  }
 }
 // Recovery uses the same scroll windows, hit tests and focus reveal as
 // ordinary pages. Its action handler still permits only setup and reconnect.
 RoutedInput route_screen_input(ScreenSession& screen,const InputEvent& event){
  const auto* geometry=screen.scene&&screen.scene->frame==screen.frame?screen.scene->geometry.get():nullptr;
  auto routed=route_input(event,screen.input,*screen.frame,*screen.definitions,screen.id,
    geometry?&geometry->scroll_metrics:nullptr,screen.scroll,geometry?&geometry->focus_order:nullptr,
    geometry?&geometry->scroll_index:nullptr);
  using K=InputEvent::Kind;
  if(routed.state.focus_id&&(routed.explicit_focus||routed.state.focus_id!=screen.input.focus_id)&&
     event.kind!=K::pointer_down&&event.kind!=K::pointer_move&&event.kind!=K::pointer_up&&event.kind!=K::pointer_cancel)
   screen.reveal_id=routed.state.focus_id;
  if(routed.scroll)screen.follow_scroll=true;
  screen.input=routed.state;
  mark(Invalidation::interaction);
  return routed;
 }
 void apply_scroll(ScreenSession& screen,const RoutedInput& routed){
  if(!routed.scroll)return;
  auto& offset=screen.scroll[routed.scroll->node_id];
  offset.x+=routed.scroll->dx;
  offset.y+=routed.scroll->dy;
 }
 Result<void> recover_connection(const InputEvent& event) {
  if(!m_.connection_recovery||!m_.connection_recovery->frame)return Result<void>::success();
  auto& recovery=*m_.connection_recovery;
  auto routed=route_screen_input(recovery,event);
  apply_scroll(recovery,routed);
  if(routed.activate_id==recovery_setup_control_id && !m_.connection_attempt){
   const auto capability=config_.capabilities.find("controller_recovery_local_setup");
   if(capability!=config_.capabilities.end()&&capability->second)
    effects.emplace_back(SettingWrite{"pi_recovery.setup",true});
   return Result<void>::success();
  }
  if(routed.activate_id!=reconnect_control_id||m_.connection_attempt)return Result<void>::success();
  auto key=allocate();
  if(!key.ok)return Result<void>::failure(key.error);
  m_.connection_attempt=key.value;
  Origin origin;
  origin.service=Origin::Service::core;
  origin.session_id=key.value.session_id;
  origin.screen_instance_id=recovery.id;
  origin.node_id=reconnect_control_id;
  MachineIntent intent;
  intent.kind=MachineIntent::Kind::connect;
  effects.emplace_back(MachineRequestEffect{key.value,std::move(intent),std::move(origin),true});
  return Result<void>::success();
 }
 void remember_navigation(const ScreenSession& screen){
  if(!m_.gesture_navigation||screen.plugin_session_id)return;
  const auto meta=field(screen.definition->extensions,"smoothie:navigation");const auto mapping=meta?object(*meta):nullptr;
  std::optional<std::string> parent;bool utility=false;
  if(mapping){const auto p=field(*mapping,"parent");if(p&&std::holds_alternative<std::string>(p->data))parent=std::get<std::string>(p->data);const auto u=field(*mapping,"utility");utility=u&&std::holds_alternative<bool>(u->data)&&std::get<bool>(u->data);}
  utility=utility||screen.passive_context||utilities::transient(screen.path);
  m_.gesture_navigation->commit(screen.path,parent,utility);
 }
 void diag(ScError e){m_.last_error=e;effects.emplace_back(Diagnostic{std::move(e)});}
 void fail_candidate(ScError error){if(m_.candidate&&m_.candidate->completion_key)effects.emplace_back(RequestCompleted{*m_.candidate->completion_key,Result<JsonValue>::failure(error)});m_.candidate.reset();diag(std::move(error));}
 Result<void> plugin_scope(U32 id){if(!id||m_.retired_plugins.count(id))return Result<void>::failure(sc_error("permission_denied","Plugin scope invalid or retired"));if(!m_.plugin_state.count(id)){if(m_.plugin_state.size()+m_.retired_plugins.size()>=config_.limits.max_pending_effects)return Result<void>::failure(sc_error("limit_exceeded","Plugin scope capacity exhausted until package replacement"));m_.plugin_state.emplace(id,Object{});m_.plugin_state_revisions.emplace(id,0);}return Result<void>::success();}
 Result<RequestKey> allocate(){if(m_.next_request>4294967295ULL)return Result<RequestKey>::failure(sc_error("request_exhausted","Core request IDs exhausted"));return Result<RequestKey>::success({m_.session_id,U32(m_.next_request++)});}
 Result<RequestKey> next_key(Pending::Kind kind,std::optional<std::string> node={}){if(m_.pending.size()>=(config_.limits.max_pending_effects>4?(config_.limits.max_pending_effects-4)/2:0))return Result<RequestKey>::failure(sc_error("limit_exceeded","Pending capacity exceeded"));auto s=current();if(!s)return Result<RequestKey>::failure(sc_error("invalid_content","No action owner"));auto key=allocate();if(!key.ok)return key;Pending pending{key.value,kind,s->id,node,now_,std::nullopt,std::nullopt,std::nullopt,std::nullopt};if(node){auto draft=s->drafts.find(*node);if(draft!=s->drafts.end())pending.draft_value=draft->second;auto edit=s->text_edits.find(*node);if(edit!=s->text_edits.end())pending.edit_value=edit->second.draft;}m_.pending.emplace(key.value.request_id,std::move(pending));return key;}
 void cancel_owner(U32 owner,bool keep_plugin=false,bool suspending=false){for(auto i=m_.pending.begin();i!=m_.pending.end();){if(i->second.owner==owner&&!session_delivery(i->second.machine_delivery)&&!(suspending&&(i->second.machine_delivery==MachineDelivery::status_refresh||i->second.machine_intent==MachineIntent::Kind::job_list))&&!(keep_plugin&&i->second.kind==Pending::Kind::plugin)){effects.emplace_back(Cancel{i->second.key});if(i->second.kind==Pending::Kind::dialog)effects.emplace_back(RequestCompleted{i->second.key,Result<JsonValue>::failure(sc_error("canceled","Dialog owner left the visible screen"))});i=m_.pending.erase(i);}else ++i;}m_.modals.erase(std::remove_if(m_.modals.begin(),m_.modals.end(),[&](const Modal& d){return d.owner==owner;}),m_.modals.end());}
 void expire_output_drafts(const Object& incoming,bool replaced){
  auto* active=current();
  const bool pressing=active&&output_drafts::pressing_output(*active);
  if(!pressing&&!m_.output_draft_owners)return;
  const auto* previous=machine_field("interface_profile");
  const auto* next=field(incoming,"interface_profile");
  if(pressing&&(replaced||!previous||!next||!(*previous==*next))){
   reset_pointer_state(*active);
   m_.context_hold.reset();
   mark(Invalidation::interaction);
  }
  const auto* before=previous?object(*previous):nullptr;
  const auto* after=next?object(*next):nullptr;
  unsigned bit=1;
  for(const auto& target:output_drafts::targets){
   const unsigned mask=bit;
   bit<<=1;
   if(!(m_.output_draft_owners&mask)||(!replaced&&!output_drafts::changed(target,before,after)))continue;
   m_.output_draft_owners&=~mask;
   m_.session.erase(target.key);
   ++m_.session_revision;
   for(auto& page:m_.stack){
    page.cache.invalidate({"session"});
    if(!output_drafts::editor(page))continue;
    output_drafts::clear_editor(page,target.key);
    reset_pointer_state(page);
    if(&page==current())m_.context_hold.reset();
   }
   mark(Invalidation::scene);
  }
 }
 void invalidate_probe_settings(){
  ++m_.session_revision;
  for(auto& page:m_.stack)page.cache.invalidate({"session"});
  mark(Invalidation::scene);
 }
 void change_probe_owner(const JsonValue& incoming){
  if(probe_preferences::owner(incoming)==probe_preferences::owner(*m_.settings))return;
  // Controller-specific geometry drafts also expire with the profile.
  for(auto it=m_.session.begin();it!=m_.session.end();){
   if(it->first.compare(0,2,"p_")==0){
    bool owned=false;
    for(const auto& item:probe::catalogue){
     const auto prefix="p_"+std::string(item.key)+"_";
     if(it->first.compare(0,prefix.size(),prefix)==0){owned=true;break;}
    }
    if(owned){it=m_.session.erase(it);continue;}
   }
   ++it;
  }
  probe_preferences::restore(m_.session,incoming,string(field(m_.session,"probe_routine")));
  invalidate_probe_settings();
 }
 void probe_edit(const ScreenSession& screen,const std::string& key,const JsonValue& value){
  namespace prefs=probe_preferences;
  const auto routine=string(field(m_.session,"probe_routine"));
  if(!probe::find(routine)||screen.path.find("shared/machine-v1/probing/")!=0)return;
  if(key=="probe_routine"){
   prefs::restore(m_.session,*m_.settings,routine);
   invalidate_probe_settings();
   return;
  }
  if(screen.path!="shared/machine-v1/probing/"+routine+"_extra.yaml")return;
  const auto prefix="p_"+routine+"_";
  const bool reset=key=="probe_reset";
  if(reset){prefs::clear(m_.session,routine);invalidate_probe_settings();}
  else if(key!="probe_retry"&&(key.compare(0,prefix.size(),prefix)||!prefs::valid(key.substr(prefix.size()),value)))return;
  const auto owner=prefs::owner(*m_.settings);
  if(owner.empty())return;
  effects.emplace_back(SettingWrite{"probe.save",Object{{"owner",owner},{"routine","p_"+routine},
   {"values",prefs::read(m_.session,routine)},{"numeric",std::holds_alternative<double>(value.data)}}});
 }
 Result<void> setting_write(const std::string& key,const JsonValue& value,std::optional<Origin> origin={},bool direct_activation=false){JsonValue next=with_setting(*m_.settings,key,value);auto r=validate_json(next,config_.limits);if(!r.ok)return r;m_.settings=std::make_shared<const JsonValue>(std::move(next));m_.host_revision++;for(auto& s:m_.stack)s.cache.invalidate({"settings"});mark(Invalidation::scene);effects.emplace_back(SettingWrite{key,value,std::move(origin),direct_activation});return Result<void>::success();}
 Result<void> state_write(Action::Scope scope,const std::string& key,const JsonValue& value){auto s=current();if(!s)return Result<void>::failure(sc_error("invalid_content","No screen state owner"));auto& store=scope==Action::Scope::screen?s->state:m_.session;auto& revision=scope==Action::Scope::screen?s->state_revision:m_.session_revision;auto previous=revision;auto r=set_state(store,revision,key,value,config_.limits);if(!r.ok)return r;
  if(scope==Action::Scope::session)output_drafts::remember(m_.output_draft_owners,*s,key);
  if(previous!=revision){std::string path=(scope==Action::Scope::screen?"screen.":"session.")+key;if(scope==Action::Scope::screen)s->cache.invalidate({path});else for(auto& instance:m_.stack)instance.cache.invalidate({path});mark(Invalidation::scene);}return Result<void>::success();}
 Result<void> close_dialog(const std::string& id,const std::optional<JsonValue>& result){if(m_.modals.empty()||m_.modals.back().dialog.id!=id)return Result<void>::failure(sc_error("invalid_dialog_result","Not the current owned modal"));auto modal=m_.modals.back();if(action_plugin_scope_&&modal.plugin_session_id!=action_plugin_scope_)return Result<void>::failure(sc_error("permission_denied","Foreign plugin modal scope"));auto s=current();if(!s||modal.owner!=s->id)return Result<void>::failure(sc_error("permission_denied","Foreign modal owner"));if(!result&&!modal.dialog.cancelable)return Result<void>::failure(sc_error("invalid_dialog_result","Dialog cannot be canceled"));if(result){auto valid=validate_json(*result,config_.limits);if(!valid.ok)return valid;std::string choice;const JsonValue* input=nullptr;if(auto text=std::get_if<std::string>(&result->data))choice=*text;else if(auto o=object(*result)){choice=string(field(*o,"choice"));input=field(*o,"value");}bool found=false;for(const auto& c:modal.dialog.choices)if(c.id==choice)found=true;if(!found)return Result<void>::failure(sc_error("invalid_dialog_result","Unknown choice"));if(modal.dialog.input){const auto& schema=*modal.dialog.input;if(schema.kind==DialogInput::Kind::text){auto text=input?std::get_if<std::string>(&input->data):nullptr;std::size_t count=0;if(text)for(auto c:*text)if((static_cast<unsigned char>(c)&0xc0)!=0x80)count++;if(!text||count>schema.max_length.value_or(config_.limits.max_string_bytes))return Result<void>::failure(sc_error("invalid_dialog_result","Text input violates schema"));}else{auto n=input?std::get_if<double>(&input->data):nullptr;if(!n||*n<schema.min.value_or(-16777216)||*n>schema.max.value_or(16777216))return Result<void>::failure(sc_error("invalid_dialog_result","Number input violates schema"));}}}m_.modals.pop_back();m_.pending.erase(modal.key.request_id);effects.emplace_back(RequestCompleted{modal.key,Result<JsonValue>::success(result.value_or(JsonValue()))});mark(Invalidation::scene);return Result<void>::success();}
 Result<void> lifecycle(ScreenSession& screen,bool entering){bool previous=transitioning_;transitioning_=true;auto list=entering?screen.definition->on_enter:screen.definition->on_leave;auto r=run_actions(list);transitioning_=previous;return r;}
 std::optional<std::string> cached_source(const Candidate& candidate) const {
  if(!definitions_||candidate.passive_context)return {};
  return definitions_->peek_source_sha256(candidate.interface_id,candidate.path);
 }
 Result<void> navigate(const ContentPath& target,Action::NavigationMode mode,const std::map<std::string,std::string>& arguments={}){if(probe_owns_screen())return probe_navigation_denied();if(m_.candidate)return Result<void>::failure(sc_error("navigation_busy","A content load is pending"));if(std::size_t(mode)>1)return Result<void>::failure(sc_error("invalid_content","Invalid navigation mode"));auto p=normalize_content_path(target);if(!p.ok)return Result<void>::failure(p.error);if(mode==Action::NavigationMode::push&&m_.stack.size()>=config_.limits.max_navigation_depth)return Result<void>::failure(sc_error("limit_exceeded","Navigation stack full"));auto key=allocate();if(!key.ok)return Result<void>::failure(key.error);m_.candidate=Candidate{key.value,p.value,mode,m_.interface_id.value_or(""),now_,nullptr,ContentPath(),{},false,std::nullopt,std::nullopt,std::nullopt,std::nullopt};m_.candidate->arguments=arguments;if(current())m_.candidate->owner_plugin_session_id=current()->plugin_session_id;effects.emplace_back(ReadContent{key.value,p.value,config_.limits.max_document_bytes,m_.candidate->interface_id,arguments,cached_source(*m_.candidate)});return Result<void>::success();}
 Result<void> back(){if(!m_.modals.empty())return m_.modals.back().dialog.cancelable?close_dialog(m_.modals.back().dialog.id,{}):Result<void>::failure(sc_error("permission_denied","Modal captures Back"));if(probe_owns_screen())return probe_navigation_denied();if(m_.candidate){effects.emplace_back(Cancel{m_.candidate->key});fail_candidate(sc_error("canceled","Pending navigation canceled by Back"));return Result<void>::success();}if(m_.stack.size()<2)return Result<void>::failure(sc_error("at_root","No previous screen"));auto old=current();const bool passive=old->passive_context;auto r=passive?Result<void>::success():lifecycle(*old,false);if(!r.ok)return r;cancel_owner(old->id);m_.stack.pop_back();auto restored=current();restored->lifecycle=ScreenLifecycle::visible;remember_navigation(*restored);restored->input.capture.reset();restored->input.pressed_id.reset();restored->input.repeat_gate.reset();take_return_focus(*restored);if(!passive)r=lifecycle(*restored,true);mark(Invalidation::scene);return r;}
 /** A completed choice may name, in session.return_focus, the control the operator needs next; otherwise Back keeps the opener. */
 void take_return_focus(ScreenSession& restored){
  const auto wanted=m_.session.find("return_focus");
  if(wanted==m_.session.end())return;
  const auto* id=std::get_if<std::string>(&wanted->second.data);
  if(!id||id->empty())return;
  restored.input.focus_id=*id;
  restored.reveal_id=*id;
  state_write(Action::Scope::session,"return_focus",JsonValue(""));
 }
 struct EventEnv{std::optional<JsonValue> pointer;std::map<std::string,double> locals;};std::optional<EventEnv> event_env_;
 /** Event-time expression evaluation (pointer, delta and normal lookups); unknown or invalid expressions skip the action with a diagnostic. */
 std::optional<JsonValue> evaluated(const std::string& text,ScreenSession& s,std::vector<CoreEffect>& out_effects){BoundValue bound;auto parsed=parse_binding(text,config_.limits,BindingScope::event);if(!parsed.ok){bound.known=false;bound.reason=parsed.error;}else{BindingSnapshot snapshot{s.state,m_.session,*m_.machine,config_.capabilities,BindingClock{double(now_),double(now_)/1000,double(m_.revision)},*m_.settings,*m_.network,*m_.live,s.parameters,s.page};EvalContext context;context.theme=&config_.theme;if(event_env_){context.locals=&event_env_->locals;if(event_env_->pointer)context.pointer=&*event_env_->pointer;}bound=evaluate_binding(parsed.value,snapshot,config_.limits,context);}if(bound.known)return bound.value;auto error=bound.reason;error.message="Action skipped: "+error.message;out_effects.emplace_back(Diagnostic{error});return std::nullopt;}
 /** Action `if` guard (section 10.5): runs only when the event-scope expression is known boolean true; false, unknown or invalid skips silently. */
 bool guard_true(const std::string& text,ScreenSession& s){auto parsed=parse_binding(text,config_.limits,BindingScope::event);if(!parsed.ok)return false;BindingSnapshot snapshot{s.state,m_.session,*m_.machine,config_.capabilities,BindingClock{double(now_),double(now_)/1000,double(m_.revision)},*m_.settings,*m_.network,*m_.live,s.parameters,s.page};EvalContext context;context.theme=&config_.theme;if(event_env_){context.locals=&event_env_->locals;if(event_env_->pointer)context.pointer=&*event_env_->pointer;}auto bound=evaluate_binding(parsed.value,snapshot,config_.limits,context);return bound.known&&std::holds_alternative<bool>(bound.value.data)&&std::get<bool>(bound.value.data);}
 Result<void> run_actions(const std::vector<Action>& list,std::optional<std::string> node={},std::optional<U32> activation_owner={}){if(connection_blocked())return Result<void>::success();for(const auto& a:list){if(++actions_>config_.limits.max_actions_per_dispatch)return Result<void>::failure(sc_error("limit_exceeded","Action chain budget exceeded"));auto s=current();if(!s)return Result<void>::failure(sc_error("invalid_content","No action screen"));using K=Action::Kind;if((s->plugin_session_id||action_plugin_scope_)&&(a.kind==K::invoke_entry||a.kind==K::gesture||a.kind==K::machine_request||a.kind==K::run_plugin||a.kind==K::play_sound||a.kind==K::set_state||a.kind==K::set_setting||a.kind==K::start_timer||a.kind==K::cancel_timer))return Result<void>::failure(sc_error("permission_denied","Plugin-owned views must use authorized service operations for state, settings, machine, sound and plugin execution"));
 if(a.condition&&!guard_true(*a.condition,*s))continue;
 if(menu_home_transition_&&(a.kind==K::machine_request||a.kind==K::run_plugin))
  return Result<void>::failure(sc_error("permission_denied","Context menu navigation cannot issue machine or plugin actions"));
 switch(a.kind){case K::invoke_entry:{
 if(transitioning_)return Result<void>::failure(sc_error("navigation_busy","Configured entries during lifecycle actions"));
 const auto definition=node?s->definitions->find(*node):s->definitions->end();
 if(definition==s->definitions->end()||definition->second->kind!=PrimitiveKind::list)return Result<void>::failure(sc_error("action_unavailable","Configured entries require an active list"));
 const auto& list=*definition->second;auto selected=list.widget->selected_key;
 const auto draft=s->drafts.find(list.id);if(draft!=s->drafts.end()&&std::holds_alternative<std::string>(draft->second.data))selected=std::get<std::string>(draft->second.data);
 if(!selected&&!list.widget->items.empty())selected=list.widget->items.front().key;
 const ListItem* entry=nullptr;for(const auto& item:list.widget->items)if(item.key==selected){entry=&item;break;}
 if(s->passive_context&&entry&&utilities::screen.owns(s->path,list.id)){
  return select_screen_context(entry->key);
 }
 if(!entry||!entry->value)return Result<void>::failure(sc_error("action_unavailable","The selected configured entry has no valid action"));
 auto command=decode_gesture_action(*entry->value);if(!command.ok)return Result<void>::failure(command.error);auto invoked=gesture(command.value);if(!invoked.ok)return invoked;break;
 }case K::gesture:if(transitioning_)return Result<void>::failure(sc_error("navigation_busy","Lifecycle gesture recursion"));{auto r=gesture(a.gesture);if(!r.ok)return r;}break;case K::navigate:if(transitioning_)return Result<void>::failure(sc_error("navigation_busy","Lifecycle navigation recursion"));{
  if(a.expressions.empty()){
   auto r=navigate(a.target,a.mode,a.arguments);
   if(!r.ok)return r;
   break;
  }
  auto arguments=a.arguments;
  for(const auto& [name,expression]:a.expressions){
   auto value=evaluated(expression,*s,effects);
   const auto* argument=value?std::get_if<std::string>(&value->data):nullptr;
   if(!argument||argument->empty()||argument->size()>64||!valid_utf8(*argument))
    return Result<void>::failure(sc_error("invalid_content","Invalid evaluated navigation argument: "+name));
   arguments.emplace(name,*argument);
  }
  auto r=navigate(a.target,a.mode,arguments);
  if(!r.ok)return r;
 }break;case K::back:if(transitioning_)return Result<void>::failure(sc_error("navigation_busy","Lifecycle back recursion"));{auto r=back();if(!r.ok)return r;}break;case K::set_state:{JsonValue value=a.value;if(a.value_expr){auto v=evaluated(*a.value_expr,*s,effects);if(!v)break;value=*v;}auto r=state_write(a.scope,a.key,value);if(!r.ok)return r;
  if(a.scope==Action::Scope::session&&node&&!action_plugin_scope_)probe_edit(*s,a.key,value);
  break;}
 case K::set_setting:{JsonValue value=a.value;if(a.value_expr){auto v=evaluated(*a.value_expr,*s,effects);if(!v)break;value=*v;}Origin origin;origin.service=Origin::Service::core;origin.session_id=m_.session_id;origin.screen_instance_id=s->id;origin.node_id=node;auto r=setting_write(a.key,value,std::move(origin),activation_owner==s->id);if(!r.ok)return r;break;}
 case K::machine_request:{
  if(a.intent.kind==MachineIntent::Kind::move_absolute_xy&&activation_owner!=s->id){
   diag(sc_error("permission_denied","Absolute move requires direct operator activation"));
   break;
  }
  MachineIntent intent=a.intent;if(!a.expressions.empty()){auto patched=machine_intent_json(a.intent);auto& fields=std::get<Object>(patched.data);bool skipped=false;for(const auto& kv:a.expressions){auto v=evaluated(kv.second,*s,effects);if(!v){skipped=true;break;}set_intent_field(fields,kv.first,std::move(*v));}if(skipped)break;auto checked=decode_intent(patched,config_.limits);if(!checked.ok){auto error=checked.error;error.message="Action skipped: "+error.message;effects.emplace_back(Diagnostic{error});break;}intent=checked.value;}const bool absolute_move=intent.kind==MachineIntent::Kind::move_absolute_xy;
  if(intent.kind==MachineIntent::Kind::probe_cycle){
   const bool fitting=s->path=="shared/machine-v1/probing/fit_probe.yaml";
   const auto routine=fitting?std::string("fit_probe"):string(field(m_.session,"probe_routine"));
   const auto* caps=machine_field("capabilities");
   const auto* permissions=caps?object(*caps):nullptr;
   // Local dismissal of a stopped run remains possible after the
   // qualification provider withdraws permission. It cannot issue motion.
   const bool discard=intent.target=="discard"&&permissions&&boolean(field(*permissions,"probe_discard"));
   if(activation_owner!=s->id||!node||*node!="probe_"+intent.target||!a.expressions.empty()||
      (!fitting&&(s->path!="shared/machine-v1/probing/review.yaml"||!probe::find(routine)))||!permissions||
      (!discard&&(!boolean(field(*permissions,fitting?"probe_fit":"probing."+routine))||!boolean(field(*permissions,"probe_cycle"))))||
      !m_.controller_connected){
    diag(sc_error("permission_denied","Probing needs an eligible panel and direct activation"));
    break;
   }
   ProbeSelection selection;
   selection.session=U32(machine_number("session_id"));selection.routine=routine;
   if(intent.target!="review"){
    if(!m_.probing||m_.probing->routine!=routine||m_.probing->session!=selection.session)break;
    selection.run=m_.probing->run;
   }
   const auto prefix="p_"+routine+"_";
   for(const auto& item:m_.session){
    if(fitting||item.first.compare(0,prefix.size(),prefix))continue;
    const auto name=item.first.substr(prefix.size());
    if(auto v=std::get_if<double>(&item.second.data))selection.values[name]=*v;
    else if(auto v=std::get_if<bool>(&item.second.data))selection.options[name]=*v;
    else return Result<void>::failure(sc_error("invalid_content","Invalid probe setting"));
   }
   if(intent.target=="start"&&m_.probing&&
      (m_.probing->stage=="Index"||m_.probing->stage=="Change tool"))
    selection.values["checkpoint"]=double(m_.probing->contacts.size()/6);
   intent.selection=std::move(selection);
  }
  if(absolute_move){
   const auto awaiting=std::any_of(m_.pending.begin(),m_.pending.end(),[&](const auto& entry){
    return entry.second.machine_intent==MachineIntent::Kind::move_absolute_xy&&entry.second.owner==s->id;
   });
   if(awaiting){diag(sc_error("busy","An absolute move is already awaiting a result"));break;}
   auto state=state_write(Action::Scope::screen,"absolute_delivery",JsonValue("pending"));
   if(!state.ok)return state;
  }
  // Repeated steps may overlap. Only start a fresh result after all prior
  // replies for this screen have arrived. Never serialize input for feedback.
  std::string output_row;
  if(intent.kind==MachineIntent::Kind::set_output&&s->definition->state_defaults.count("output_requests")){
   output_row="id:"+intent.output_id;
   if(!has_pending_step(s->id,output_row)){
    Object rows;
    const auto* previous=field(s->state,"output_requests");
    const auto* devices=machine_field("device");
    if(previous&&object(*previous)&&devices&&object(*devices)){
     for(const auto& item:*object(*devices)){
      const auto name="id:"+item.first;
      if(const auto* value=field(*object(*previous),name))rows.emplace(name,*value);
     }
    }
    rows[output_row]="pending";
    auto state=state_write(Action::Scope::screen,"output_requests",JsonValue(std::move(rows)));
    if(!state.ok)return state;
   }
  }
  if(intent.kind==MachineIntent::Kind::jog&&s->definition->state_defaults.count("jog_delivery")&&
     !has_pending_step(s->id,{})){
   auto state=state_write(Action::Scope::screen,"jog_delivery",JsonValue("pending"));
   if(!state.ok)return state;
  }
  if(const auto* delivery=screen_delivery_key(intent.kind)){
   if(std::any_of(m_.pending.begin(),m_.pending.end(),[&](const auto& entry){
    return entry.second.machine_intent==intent.kind||
     (entry.second.machine_intent&&std::string(delivery)=="file_delivery"&&
      (*entry.second.machine_intent==MachineIntent::Kind::job_delete||*entry.second.machine_intent==MachineIntent::Kind::job_move));
   }))break;
   auto state=state_write(Action::Scope::screen,delivery,JsonValue("pending"));
   if(!state.ok)return state;
  }
  auto machine_delivery=MachineDelivery::none;
  if(intent.kind==MachineIntent::Kind::console_command&&s->definition->state_defaults.count("console_delivery"))
   machine_delivery=MachineDelivery::console;
  if(intent.kind==MachineIntent::Kind::set_output&&s->state.count("output_setpoint_delivery")&&
     s->state.count("output_zero_delivery")){
   machine_delivery=intent.value==0?MachineDelivery::zero:MachineDelivery::setpoint;
  }
  if(intent.kind==MachineIntent::Kind::stop&&s->definition->state_defaults.count("stop_delivery"))
   machine_delivery=MachineDelivery::stop;
  if((intent.kind==MachineIntent::Kind::job_pause||intent.kind==MachineIntent::Kind::job_resume)&&
     s->definition->state_defaults.count("playback_delivery"))
   machine_delivery=MachineDelivery::playback;
  // Asking which axes are referenced is a refresh the operator waits for as well.
  const bool refreshes=intent.kind==MachineIntent::Kind::refresh_status||(intent.kind==MachineIntent::Kind::query&&intent.query_kind=="homing");
  if(refreshes&&s->definition->state_defaults.count("status_refresh_delivery"))
   machine_delivery=MachineDelivery::status_refresh;
  if(activation_owner==s->id){
   const auto delivery=authored_session_delivery(intent);
   if(const auto* key=machine_delivery_key(delivery);key&&s->definition->session_defaults.count(key))
    machine_delivery=delivery;
  }
  if(const auto* key=machine_delivery_key(machine_delivery)){
   const bool shared=session_delivery(machine_delivery);
   const auto awaiting=std::any_of(m_.pending.begin(),m_.pending.end(),[&](const auto& entry){
    return (shared||entry.second.owner==s->id)&&entry.second.machine_delivery==machine_delivery;
   });
   // Preserve command admission for Stop and playback. Show the newest request's result.
   if(awaiting&&machine_delivery!=MachineDelivery::stop&&machine_delivery!=MachineDelivery::playback)break;
   if(machine_delivery==MachineDelivery::console){
    // The operator may have scrolled back to an older reply before sending.
    s->scroll.erase("terminal");
    auto written=state_write(Action::Scope::screen,"console_command_line",JsonValue(intent.text));
    if(!written.ok)return written;
    written=state_write(Action::Scope::screen,"console_reply",JsonValue(""));
    if(!written.ok)return written;
   }
   auto status=machine_delivery==MachineDelivery::playback?playback_delivery(intent.kind,"pending"):JsonValue("pending");
   auto state=state_write(shared?Action::Scope::session:Action::Scope::screen,key,status);
   if(!state.ok)return state;
  }
  auto key=next_key(Pending::Kind::machine,node);if(!key.ok)return Result<void>::failure(key.error);
  if(machine_delivery==MachineDelivery::stop)s->latest_stop_request=key.value;
  if(machine_delivery==MachineDelivery::playback)s->latest_playback_request=key.value;
  auto& pending=m_.pending.at(key.value.request_id);
  pending.machine_intent=intent.kind;
  if(intent.kind==MachineIntent::Kind::job_select){
   const auto mode=s->parameters.find("file_mode");
   pending.return_to_picker_caller=mode!=s->parameters.end()&&
    std::get<std::string>(mode->second.data)=="pick"&&m_.stack.size()>1;
   pending.picked_path=intent.path;
   pending.picker_session=machine_number("session_id");
   pending.picker_epoch=machine_number("connection_epoch");
  }
  pending.machine_delivery=machine_delivery;
  pending.output_row=std::move(output_row);
  pending.controller_epoch=m_.connection_epoch;
  if(config_.request_toasts&&m_.toasts.add(intent,now_)){m_.toast_intents[key.value.request_id]=intent;mark(Invalidation::interaction);}
  Origin origin;origin.service=Origin::Service::core;origin.session_id=key.value.session_id;origin.screen_instance_id=s->id;origin.node_id=node;effects.emplace_back(MachineRequestEffect{key.value,intent,origin,activation_owner==s->id});break;}
 case K::run_plugin:{auto key=next_key(Pending::Kind::plugin,node);if(!key.ok)return Result<void>::failure(key.error);effects.emplace_back(CorePluginRequest{key.value,PluginStart{a.plugin_id,a.entry,a.payload}});break;}
 case K::play_sound:{auto key=next_key(Pending::Kind::sound,node);if(!key.ok)return Result<void>::failure(key.error);effects.emplace_back(SoundRequest{key.value,a.asset,a.tone,s->interface_id});break;}
 case K::show_dialog:{
  DialogDefinition dialog=a.dialog;
  if(a.value_expr){
   auto value=evaluated(*a.value_expr,*s,effects);
   if(value){
    const auto* text=std::get_if<std::string>(&value->data);
    if(text&&!text->empty()&&text->size()<=config_.limits.max_string_bytes)dialog.text=*text;
   }
  }
  if(m_.modals.size()>=config_.limits.max_dialogs)return Result<void>::failure(sc_error("limit_exceeded","Modal capacity exceeded"));
  for(const auto& live:m_.modals)if(live.dialog.id==dialog.id)return Result<void>::failure(sc_error("limit_exceeded","Duplicate modal ID"));
  auto key=next_key(Pending::Kind::dialog,node);
  if(!key.ok)return Result<void>::failure(key.error);
  m_.modals.push_back({key.value,s->id,dialog,action_plugin_scope_?action_plugin_scope_:s->plugin_session_id});
  effects.emplace_back(PlatformDialog{key.value,std::move(dialog)});
  s->input.capture.reset();s->input.pressed_id.reset();s->input.repeat_gate.reset();
  mark(Invalidation::scene);
  break;
 }
 case K::start_timer:{if(!s->timers.count(a.key)&&s->timers.size()>=config_.limits.max_timers)return Result<void>::failure(sc_error("limit_exceeded","Timer table is full"));TimerEntry entry;entry.key=a.key;entry.delay_ms=std::uint64_t(a.delay_ms);entry.due_ms=now_+entry.delay_ms;entry.repeat=a.repeat;entry.serial=++m_.timer_serial;entry.then=a.then;s->timers[a.key]=std::move(entry);break;}
 case K::cancel_timer:s->timers.erase(a.key);break;
 case K::close_dialog:{auto r=close_dialog(a.dialog_id,a.result&&std::holds_alternative<std::nullptr_t>(a.result->data)?std::optional<JsonValue>{}:a.result);if(!r.ok)return r;break;}}
 }return Result<void>::success();}
 void stale(const RequestKey& key){if(!m_.retired.count(key.session_id)){m_.retired.insert(key.session_id);if(m_.retired.size()>32)m_.retired.erase(m_.retired.begin());diag(sc_error("stale_completion","Completion has no matching live core owner"));}}
 Result<void> settle(const RequestKey& key,const Result<JsonValue>& result,Pending::Kind kind){auto i=m_.pending.find(key.request_id);if(i==m_.pending.end()||!(i->second.key==key)||i->second.kind!=kind){stale(key);return Result<void>::success();}if(result.ok){auto valid=validate_json(result.value,config_.limits);if(!valid.ok)return valid;}auto pending=i->second;m_.pending.erase(i);for(auto& s:m_.stack)if(s.id==pending.owner&&pending.node_id){auto edit=s.text_edits.find(*pending.node_id);if(result.ok){auto draft=s.drafts.find(*pending.node_id);if(pending.draft_value&&draft!=s.drafts.end()&&draft->second==*pending.draft_value)s.drafts.erase(draft);if(edit!=s.text_edits.end()&&pending.edit_value){edit->second.committed=*pending.edit_value;if(edit->second.draft==*pending.edit_value)edit->second.rejected.reset();}}else if(edit!=s.text_edits.end()&&pending.edit_value&&edit->second.draft==*pending.edit_value)edit->second.rejected=result.error.message;mark(Invalidation::scene);}if(!result.ok)diag(result.error);return Result<void>::success();}
 /** Which frame (if any) wraps the screen a candidate just decoded: the screen's own `frame`, else the package default; plugin and read-only context screens never have one. */
 Result<std::optional<ContentPath>> frame_path_for(const Candidate& c){
  using Output=Result<std::optional<ContentPath>>;
  if(c.passive_context||c.plugin_session_id)return Output::success(std::nullopt);
  auto clean=validate_screen_document_has_no_outlet(*c.definition);if(!clean.ok)return Output::failure(clean.error);
  if(c.definition->frame){if(*c.definition->frame=="none")return Output::success(std::nullopt);auto named=normalize_content_path(*c.definition->frame);if(!named.ok)return Output::failure(named.error);return Output::success(std::optional<ContentPath>(named.value));}
  const auto& fallback=c.reset_stack?c.start_frame:m_.default_frame;
  return Output::success(fallback);
 }
 /** `page.*` for a new screen instance: constant while the instance lives (depth counts the stack including it). `title_bind` and `icon_bind` stay expressions: the evaluator runs them live (bindings.cpp). */
 Object page_for(const ScreenSession& s,std::size_t depth){
  const auto& d=*s.definition;
  Object page{{"title",JsonValue(d.title.value_or(""))},{"icon",JsonValue(d.icon.value_or(""))},{"id",JsonValue(d.id)},{"path",JsonValue(s.path)},{"depth",JsonValue(double(depth))},{"can_back",JsonValue(depth>1)},{"is_root",JsonValue(depth==1)},{"embedded",JsonValue(false)}};
  if(d.title_bind)page.emplace("title_bind",JsonValue(*d.title_bind));
  if(d.icon_bind)page.emplace("icon_bind",JsonValue(*d.icon_bind));
  return page;
 }
 Result<void> activate(std::shared_ptr<const ScreenDefinition> definition,const ContentPath& path,const std::string& revision,Action::NavigationMode mode,std::optional<U32> plugin={},bool passive_context=false,Object parameters={}){if(probe_owns_screen())return probe_navigation_denied();struct ScopeGuard{std::optional<U32>& scope;std::optional<U32> previous;~ScopeGuard(){scope=previous;}}scope_guard{action_plugin_scope_,action_plugin_scope_};if(plugin)action_plugin_scope_=plugin;if(m_.next_instance>4294967295ULL)return Result<void>::failure(sc_error("request_exhausted","Screen instance IDs exhausted"));if(mode==Action::NavigationMode::push&&m_.stack.size()>=config_.limits.max_navigation_depth)return Result<void>::failure(sc_error("limit_exceeded","Stack full"));auto old=current();if(old){if(!passive_context){auto r=lifecycle(*old,false);if(!r.ok)return r;cancel_owner(old->id,plugin.has_value(),mode==Action::NavigationMode::push);}old->lifecycle=mode==Action::NavigationMode::replace?ScreenLifecycle::disposed:ScreenLifecycle::suspended;old->input.capture.reset();old->input.pressed_id.reset();old->input.repeat_gate.reset();for(auto& edit:old->text_edits){edit.second.composition.clear();edit.second.is_composing=false;}if(mode==Action::NavigationMode::replace)m_.stack.pop_back();}ScreenSession s;s.id=U32(m_.next_instance++);s.path=path;s.interface_id=revision;s.definition=std::move(definition);s.state=s.definition->state_defaults;s.input.focus_id=s.definition->initial_focus;s.lifecycle=ScreenLifecycle::visible;s.plugin_session_id=plugin;s.passive_context=passive_context;s.parameters=std::move(parameters);s.page=page_for(s,m_.stack.size()+1);
 for(const auto& kv:s.definition->session_defaults)if(!field(m_.session,kv.first)){auto seeded=set_state(m_.session,m_.session_revision,kv.first,kv.second,config_.limits);if(!seeded.ok)return seeded;}
 apply_requires(s);
 m_.stack.push_back(std::move(s));remember_navigation(*current());mark(Invalidation::scene);if(passive_context)return Result<void>::success();
 if(connection_blocked()){m_.deferred_entry_lifecycle=true;return Result<void>::success();}
 return lifecycle(*current(),true);}
 Result<void> adopt_plugin(std::shared_ptr<const ScreenDefinition> definition,U32 id,std::uint64_t revision,std::map<ContentPath,ThemeTokens> themes={}){auto existing=std::find_if(m_.stack.begin(),m_.stack.end(),[&](const ScreenSession& s){return s.plugin_session_id==id;});if(existing!=m_.stack.end()){existing->definition=std::move(definition);existing->cache={};existing->scene_revision=revision;existing->theme_chain=std::make_shared<const std::map<ContentPath,ThemeTokens>>(std::move(themes));existing->resolved_theme.reset();existing->input.capture.reset();existing->input.pressed_id.reset();existing->input.repeat_gate.reset();existing->drafts.clear();existing->text_edits.clear();if(&*existing==current())mark(Invalidation::scene);return Result<void>::success();}auto r=activate(std::move(definition),"",m_.interface_id.value_or(""),Action::NavigationMode::push,id);if(!r.ok)return r;current()->scene_revision=revision;current()->theme_chain=std::make_shared<const std::map<ContentPath,ThemeTokens>>(std::move(themes));current()->resolved_theme.reset();return Result<void>::success();}
 bool observe_context_touch(const InputEvent& event,ScreenSession& screen){
  using K=InputEvent::Kind;
  if(event.source!=InputEvent::Source::touch)return false;
  if(event.kind==K::select_item&&m_.consumed_touch)return true;
  if(event.kind==K::pointer_up||event.kind==K::pointer_cancel){
   m_.touch_contacts.erase(event.id);
   if(m_.context_hold&&m_.context_hold->contact==event.id)m_.context_hold.reset();
   if(m_.consumed_touch==event.id){m_.consumed_touch.reset();return true;}
  }else if(event.kind==K::pointer_down){
   const bool first=m_.touch_contacts.empty();
   if(m_.touch_contacts.size()<16)m_.touch_contacts.insert(event.id);
   m_.context_hold.reset();
   if(first&&!screen.passive_context&&!screen.plugin_session_id&&!m_.candidate&&m_.modals.empty()&&allows_context_hold(event,*screen.frame,*screen.definitions))
    m_.context_hold=ContextHold{screen.id,event.id,event.x,event.y,event.timestamp+context_hold_ms,screen.input.focus_id};
  }else if(m_.context_hold&&(event.kind==K::scroll||
    (event.kind==K::pointer_move&&event.id==m_.context_hold->contact&&std::hypot(event.x-m_.context_hold->x,event.y-m_.context_hold->y)>8))){
   m_.context_hold.reset();
  }
  return m_.consumed_touch==event.id;
 }
 bool ai_edit_available(const ScreenSession& screen)const{
  const auto capability=config_.capabilities.find("screen_ai_edit");
  return capability!=config_.capabilities.end()&&capability->second&&!screen.content_sha256.empty()&&!is_gesture_utility(screen.path);
 }
 Result<void> open_screen_context(){
  auto origin=current();
  if(!origin||origin->passive_context||origin->plugin_session_id||m_.candidate||!m_.modals.empty())return Result<void>::success();
  Array rows{Object{{"key","home"},{"text","Home"}},Object{{"key","machine_status"},{"text","Machine status"}}};
  if(ai_edit_available(*origin))rows.emplace_back(Object{{"key","ai_edit"},{"text","Edit screen with AI…"}});
  if(auto shortcut=screen_shortcut(*origin->definition,config_.limits);shortcut&&shortcut->path!=origin->path)
   rows.emplace_back(Object{{"key","shortcut"},{"text",shortcut->label}});
  auto written=state_write(Action::Scope::session,"screen_context_entries",rows);
  if(!written.ok)return written;
  auto result=navigate(utilities::screen.path,Action::NavigationMode::push);
  if(result.ok){m_.candidate->context_owner=origin->id;m_.candidate->passive_context=true;}
  return result;
 }
 Result<void> select_screen_context(const std::string& choice){
  if(m_.candidate||m_.stack.size()<2)return Result<void>::success();
  const auto& origin=m_.stack[m_.stack.size()-2];
  if(choice=="ai_edit"&&ai_edit_available(origin)){
   OpenScreenAiEditor edit{m_.session_id,origin.id,origin.interface_id,origin.path,origin.content_sha256,origin.parameters};
   auto restored=back();
   if(restored.ok)effects.emplace_back(std::move(edit));
   return restored;
  }
  if(choice=="home"){
   auto restored=back();
   if(!restored.ok||!m_.gesture_navigation||m_.gesture_navigation->home()==origin.path)return restored;
   GestureAction home;home.kind=GestureAction::Kind::home;
   auto result=gesture(home);
   if(result.ok&&m_.candidate)m_.candidate->context_owner=current()->id;
   return result;
  }
  ContentPath path;
  if(choice=="machine_status")path=utilities::status.path;
  else if(choice=="shortcut"){
   const auto shortcut=screen_shortcut(*origin.definition,config_.limits);
   if(shortcut&&shortcut->path!=origin.path)path=shortcut->path;
  }
  if(path.empty())return Result<void>::success();
  auto result=navigate(path,Action::NavigationMode::replace);
  if(result.ok){m_.candidate->context_owner=current()->id;m_.candidate->passive_context=true;}
  return result;
 }
 Result<void> publish_reorder(const ReorderDraft* draft){
  auto state=state_write(Action::Scope::session,"gesture_reorder",draft?JsonValue(draft->state()):JsonValue());
  if(!state.ok)return state;
  return state_write(Action::Scope::session,"gesture_reorder_entries",draft?draft->rows():Array{});
 }

 Result<void> reorder(const GestureAction& action,const ScreenSession& screen){
  using O=GestureAction::ReorderOperation;
  const auto operation=action.reorder_operation;
  auto unavailable=[&](const std::string& message){
   diag(sc_error("action_unavailable",message));
   return Result<void>::success();
  };
  if(operation==O::open){
   const NodeDefinition* node=nullptr;
   if(screen.input.focus_id){
    auto found=screen.definitions->find(*screen.input.focus_id);
    if(found!=screen.definitions->end())node=found->second.get();
   }
   const auto collection=reorder_collection(node,*screen.definitions);
   if(!collection)return unavailable("Reordering requires a list or a sibling group of buttons with unique stable identifiers");
   const ReorderDraft draft(screen.id,*collection);
   auto saved=publish_reorder(&draft);
   if(!saved.ok)return saved;
   return navigate(utilities::reorder.path,Action::NavigationMode::push);
  }
  auto draft=ReorderDraft::restore(field(m_.session,"gesture_reorder"));
  if(!utilities::reorder.matches(screen.path)||!draft)return unavailable("There is no active reorder session");
  if(operation==O::select){
   if(!draft->select(action.reorder_id))return unavailable("The selected entry is no longer in this list");
   return publish_reorder(&*draft);
  }
  if(operation==O::move_up||operation==O::move_down){
   if(!draft->move(operation==O::move_up))return unavailable("The selected entry cannot move farther in that direction");
   return publish_reorder(&*draft);
  }
  if(operation!=O::save&&operation!=O::cancel)return unavailable("Unknown reorder operation");
  const auto origin=std::find_if(m_.stack.begin(),m_.stack.end(),[&](const auto& page){return draft->belongs_to(page.id);});
  if(origin==m_.stack.end()||origin==m_.stack.end()-1)return unavailable("The originating screen is no longer available");
  const auto depth=std::size_t(origin-m_.stack.begin())+1;
  while(m_.stack.size()>depth){
   auto restored=back();
   if(!restored.ok)return restored;
  }
  const auto* page=current();
  if(!page||!draft->belongs_to(page->id))return unavailable("The originating screen could not be restored");
  if(operation==O::save){
   auto key=next_key(Pending::Kind::screen_edit);
   if(!key.ok)return Result<void>::failure(key.error);
   auto& pending=m_.pending.at(key.value.request_id);
   pending.base_interface_id=page->interface_id;
   pending.edit_path=page->path;
   effects.emplace_back(ScreenEdit{key.value,page->interface_id,page->path,draft->edit(page->definition->id)});
  }
  return publish_reorder(nullptr);
 }

 Result<void> gesture(const GestureAction& action){
  using K=GestureAction::Kind;auto s=current();
  if(!validate_gesture_action(action))return Result<void>::failure(sc_error("invalid_content","Invalid gesture action"));
  if(!s||action.kind==K::none)return Result<void>::success();
  if(action.kind==K::screen_context_menu)return open_screen_context();
  auto unavailable=[&](const std::string& message){diag(sc_error("action_unavailable",message));return Result<void>::success();};
  if(!m_.modals.empty())return unavailable("Close the current dialog before using a special press");
  const bool favorite_screen=action.kind==K::open_screen&&utilities::favorites.matches(s->path);
  const bool reorder_internal=action.kind==K::reorder&&action.reorder_operation!=GestureAction::ReorderOperation::open;
  if(is_gesture_utility(s->path)&&!reorder_internal&&action.kind!=K::history_back&&action.kind!=K::context_menu&&action.kind!=K::favorites&&action.kind!=K::gesture_help&&action.kind!=K::item_help&&action.kind!=K::machine_controls&&action.kind!=K::brightness){
   const auto context=field(m_.session,"gesture_origin");const auto fields=context?object(*context):nullptr;const auto instance=fields?number(field(*fields,"instance_id")):-1;
   const auto found=std::find_if(m_.stack.begin(),m_.stack.end(),[&](const auto& screen){return double(screen.id)==instance;});
   if(found==m_.stack.end()||found==m_.stack.end()-1)return unavailable("The originating screen is no longer available");
   const auto index=std::size_t(found-m_.stack.begin());while(m_.stack.size()-1>index){auto restored=back();if(!restored.ok)return restored;}s=current();if(!s)return Result<void>::success();
  }
  if(action.kind==K::reorder)return reorder(action,*s);
  if(action.kind==K::history_back)return m_.stack.size()<2&&!m_.candidate?unavailable("There is no previous screen in history"):back();
  if(action.kind==K::run_macro){
   const auto extension=s->definition->extensions.find("smoothie:gestures");
   const auto fields=extension==s->definition->extensions.end()?nullptr:object(extension->second);
   const auto macros_value=fields?field(*fields,"macros"):nullptr;const auto macros=macros_value?object(*macros_value):nullptr;
   const auto authored=macros?field(*macros,action.macro_id):nullptr;
   if(!authored)return unavailable("The chosen macro is not configured on this screen");
   const auto decoded=decode_actions(authored,config_.limits);if(!decoded.ok)return unavailable("The chosen macro is invalid: "+decoded.error.message);
   return run_actions(decoded.value,s->input.focus_id);
  }
  if(action.kind==K::brightness_presets){
   const auto settings=object(*m_.settings);const auto display_value=settings?field(*settings,"display"):nullptr;const auto display=display_value?object(*display_value):nullptr;
   const auto brightness=display?field(*display,"brightness"):nullptr;std::size_t index=0;
   if(brightness)for(std::size_t i=0;i<action.values.size();++i)if(*brightness==JsonValue(action.values[i])){index=(i+1)%action.values.size();break;}
   return setting_write("display.brightness",JsonValue(action.values[index]));
  }
  if(action.kind==K::home||action.kind==K::parent||action.kind==K::previous_screen||action.kind==K::open_screen){
   std::optional<std::string> target;
   if(action.kind==K::open_screen)target=action.path;
   else if(m_.gesture_navigation){if(action.kind==K::home)target=m_.gesture_navigation->home();else if(action.kind==K::parent)target=m_.gesture_navigation->parent(s->path,action.levels);else target=m_.gesture_navigation->previous();}
   if(!target||*target==s->path)return unavailable(action.kind==K::parent?"This screen has no declared parent at that level":"No other screen is available");
   // Favorites dismisses its launcher above. Keep the originating screen so Back restores its context.
   return navigate(*target,favorite_screen?Action::NavigationMode::push:Action::NavigationMode::replace);
  }
  const auto target=utilities::destination(action.kind);
  if(!target.empty()){
   if(!is_gesture_utility(s->path)){
    const NodeDefinition* node=nullptr;if(s->input.focus_id){auto found=s->definitions->find(*s->input.focus_id);if(found!=s->definitions->end())node=found->second.get();}
    auto origin=state_write(Action::Scope::session,"gesture_origin",Object{{"path",s->path},{"instance_id",double(s->id)},{"focus_id",s->input.focus_id?JsonValue(*s->input.focus_id):JsonValue()},{"label",node?node->a11y.label.value_or(node->text.value_or(s->definition->title.value_or(s->definition->id))):s->definition->title.value_or(s->definition->id)},{"help",node?node->a11y.description.value_or("No help is available for this item."):"No help is available for this item."}});
    if(!origin.ok)return origin;
    auto entries=state_write(Action::Scope::session,"context_entries",context_entries(*s->definition,node,config_.limits,*s->definitions));if(!entries.ok)return entries;
   }
   if(action.kind==K::favorites){
    Array rows;for(const auto& entry:m_.favorites.value_or(FavoriteConfiguration{}).entries)rows.emplace_back(Object{{"key",entry.id},{"text",entry.label},{"value",encode_gesture_action(entry.action)}});
    auto entries=state_write(Action::Scope::session,"favorite_entries",rows);if(!entries.ok)return entries;
    auto count=state_write(Action::Scope::session,"favorite_count",double(rows.size()));if(!count.ok)return count;
   }
   if(action.kind==K::gesture_help){
    const auto configuration=m_.gesture_configuration.value_or(GestureConfiguration{});
    // Hardware capability takes precedence over scheme inference on panels
    // whose wheel or arrow controls have no dedicated Back button.
    const auto back=config_.capabilities.find("input_back");
    const bool has_back=back==config_.capabilities.end()?(config_.controls==ControlScheme::encoder||config_.controls==ControlScheme::cross):back->second;
    const auto rows=gesture_help_rows(configuration,has_back);
    auto entries=state_write(Action::Scope::session,"gesture_help_entries",rows);if(!entries.ok)return entries;
    auto preview=state_write(Action::Scope::session,"gesture_help_preview",rows.empty()?JsonValue():*field(*object(rows.front()),"value"));if(!preview.ok)return preview;
   }
   return navigate(target,Action::NavigationMode::push);
  }
  if(action.kind==K::first||action.kind==K::last){
   if(s->input.focus_id){const auto focused=s->definitions->find(*s->input.focus_id);if(focused!=s->definitions->end()&&focused->second->kind==PrimitiveKind::list&&!focused->second->widget->items.empty()){const auto& items=focused->second->widget->items;s->drafts[*s->input.focus_id]=JsonValue(action.kind==K::first?items.front().key:items.back().key);mark(Invalidation::scene);return Result<void>::success();}}
   if(!s->frame)return unavailable("There are no focusable entries");
   const auto order=focus_order(*s->frame,*s->definitions);
   if(order.empty())return unavailable("There are no focusable entries");
   s->input={};s->input.focus_id=action.kind==K::first?order.front():order.back();s->reveal_id=s->input.focus_id;mark(Invalidation::interaction);return Result<void>::success();
  }
  if(action.kind==K::increment){
   if(!s->input.focus_id)return unavailable("Remembered increments are available only for a focused numeric input");
   auto focused=s->definitions->find(*s->input.focus_id);if(focused==s->definitions->end()||focused->second->kind!=PrimitiveKind::number_input)return unavailable("Remembered increments are available only for a focused numeric input");
   auto key=next_key(Pending::Kind::screen_edit,focused->first);if(!key.ok)return Result<void>::failure(key.error);
   auto& pending=m_.pending.at(key.value.request_id);pending.base_interface_id=s->interface_id;pending.edit_path=s->path;
   effects.emplace_back(ScreenEdit{key.value,s->interface_id,s->path,ScreenCustomization{s->definition->id,focused->first,std::nullopt,ScreenCustomization::Change{ScreenCustomization::Kind::increment,action.value,{}}}});return Result<void>::success();
  }
  if(s->input.focus_id){const auto id=*s->input.focus_id;auto found=s->definitions->find(id);
   if(found!=s->definitions->end()){
    if(action.kind==K::revert_edit){s->drafts.erase(id);s->text_edits.erase(id);mark(Invalidation::scene);return Result<void>::success();}
    if(action.kind==K::reset_default&&(found->second->kind==PrimitiveKind::number_input||found->second->kind==PrimitiveKind::text_input||found->second->kind==PrimitiveKind::toggle||found->second->kind==PrimitiveKind::list)&&found->second->widget->value&&(std::holds_alternative<std::string>(found->second->widget->value->data)||std::holds_alternative<double>(found->second->widget->value->data)||std::holds_alternative<bool>(found->second->widget->value->data))){s->drafts[id]=*found->second->widget->value;s->text_edits.erase(id);mark(Invalidation::scene);return Result<void>::success();}
   }
  }
  return unavailable("This action is not available for the focused item");
 
 }
 Result<void> handle(const CoreEvent& event){return std::visit([&](const auto& e)->Result<void>{using E=std::decay_t<decltype(e)>;
 if constexpr(std::is_same_v<E,CoreStart>){if(probe_owns_screen())return probe_navigation_denied();if(e.interface_id.empty()||m_.session_id==4294967295U)return Result<void>::failure(sc_error("request_exhausted","Package revision/session invalid or exhausted"));auto p=normalize_content_path(e.entry_screen);if(!p.ok)return Result<void>::failure(p.error);if(m_.candidate){effects.emplace_back(Cancel{m_.candidate->key});fail_candidate(sc_error("canceled","Candidate superseded by package selection"));}auto r=navigate(p.value,Action::NavigationMode::replace);if(!r.ok)return r;m_.candidate->interface_id=e.interface_id;m_.candidate->reset_stack=true;if(e.frame){auto frame_path=normalize_content_path(*e.frame);if(!frame_path.ok)return Result<void>::failure(frame_path.error);m_.candidate->start_frame=frame_path.value;}m_.candidate->owner_plugin_session_id.reset();std::get<ReadContent>(effects.back()).interface_id=e.interface_id;return Result<void>::success();}
 else if constexpr(std::is_same_v<E,CoreNavigate>){auto r=connection_blocked()?Result<void>::failure(sc_error("controller_disconnected","Restore the controller connection before navigating")):navigate(e.target,e.mode);if(e.key){if(r.ok&&m_.candidate)m_.candidate->completion_key=e.key;else if(!r.ok){effects.emplace_back(RequestCompleted{*e.key,Result<JsonValue>::failure(r.error)});return Result<void>::success();}}return r;}
 else if constexpr(std::is_same_v<E,CoreReloadEditedScreen>){
  const auto* screen=current();
  if(e.session_id!=m_.session_id||!screen||screen->id!=e.screen_instance_id||screen->plugin_session_id||screen->passive_context||!m_.modals.empty())
   return Result<void>::failure(sc_error("edit_stale","The edited screen is no longer the active origin"));
  std::map<std::string,std::string> arguments;
  for(const auto& [name,value]:screen->parameters)arguments.emplace(name,std::get<std::string>(value.data));
  auto requested=navigate(screen->path,Action::NavigationMode::replace,arguments);
  if(requested.ok){m_.candidate->reload_owner=screen->id;m_.candidate->completion_key=e.key;}
  return requested;
 }
 else if constexpr(std::is_same_v<E,CoreReloadScreen>){
  // Host live reload (compiled-screens plan Task 4.6): the displayed screen's source or a dependency changed.
  const auto* screen=current();
  if(e.session_id!=m_.session_id||!screen||screen->id!=e.screen_instance_id||screen->plugin_session_id||screen->passive_context||!m_.modals.empty()||m_.candidate)
   return Result<void>::failure(sc_error("reload_stale","The changed screen is no longer the displayed screen"));
  std::map<std::string,std::string> arguments;
  for(const auto& [name,value]:screen->parameters)arguments.emplace(name,std::get<std::string>(value.data));
  auto requested=navigate(screen->path,Action::NavigationMode::replace,arguments);
  if(requested.ok){m_.candidate->reload_owner=screen->id;m_.candidate->live_reload=true;}
  return requested;
 }
 else if constexpr(std::is_same_v<E,ContentLoaded>||std::is_same_v<E,ScreenReady>||std::is_same_v<E,ThemeReady>){
 // ScreenReady/ThemeReady carry content the host already decoded (compiled packs on the device); ContentLoaded carries bytes.
 if(!m_.candidate||!(m_.candidate->key==e.key)){stale(e.key);return Result<void>::success();}auto& c=*m_.candidate;if(c.context_owner&&(!current()||current()->id!=*c.context_owner||!m_.modals.empty())){fail_candidate(sc_error("canceled","Screen context origin is no longer active"));return Result<void>::success();}if(c.path!=e.path)return Result<void>::failure(sc_error("invalid_content","Content reply path mismatch"));if(!c.definition){Result<std::shared_ptr<const ScreenDefinition>> d=Result<std::shared_ptr<const ScreenDefinition>>::failure(sc_error("invalid_content","A theme reply arrived for a screen read"));
 if constexpr(std::is_same_v<E,ContentLoaded>){bool reused=false;d=load_screen(c.passive_context?nullptr:definitions_,c.interface_id,e.path,e.bytes,config_.limits,config_.registry,&reused,config_.prune_unreachable_variants&&!c.passive_context?&config_.viewport:nullptr,c.passive_context?nullptr:e.adaptive_pack.get());if(profile_)profile_->mark(reused?"core_definition_reused":"core_decode");}
 else if constexpr(std::is_same_v<E,ScreenReady>){if(e.definition)d=Result<std::shared_ptr<const ScreenDefinition>>::success(e.definition);else d=Result<std::shared_ptr<const ScreenDefinition>>::failure(sc_error("invalid_content","Screen reply holds no definition"));if(profile_)profile_->mark("core_definition_ready");}
 if(!d.ok){fail_candidate(d.error);return Result<void>::success();}if(c.passive_context&&!passive_context_screen(*d.value,c.path==utilities::screen.path)){fail_candidate(sc_error("action_unavailable","The context destination could not be verified as read-only"));return Result<void>::success();}
 auto alias=screen_route_alias(*d.value,config_.limits);
 if(!alias.ok){fail_candidate(alias.error);return Result<void>::success();}
 if(alias.value){
  // A relocation (no fixed arguments, shared destination) forwards the caller's arguments; a fixed-argument alias takes none.
  const bool relocation=alias.value->arguments.empty();
  if(c.followed_route_alias||c.passive_context||c.plugin_session_id||c.reload_owner||
     (!relocation&&!c.arguments.empty())||alias.value->target==c.path){
   fail_candidate(sc_error("invalid_content","Invalid or chained screen route alias"));
   return Result<void>::success();
  }
  auto key=allocate();if(!key.ok)return Result<void>::failure(key.error);
  c.key=key.value;
  c.path=std::move(alias.value->target);
  if(!relocation)c.arguments=std::move(alias.value->arguments);
  c.followed_route_alias=true;
  effects.emplace_back(ReadContent{c.key,c.path,config_.limits.max_document_bytes,c.interface_id,c.arguments,cached_source(c)});
  return Result<void>::success();
 }
 auto resolved=resolve_screen_arguments(*d.value,c.arguments);
 if(!resolved.ok){fail_candidate(resolved.error);return Result<void>::success();}
 c.arguments=std::move(resolved.value);
 const auto ai_edit=config_.capabilities.find("screen_ai_edit");
 const auto verify_sources=config_.capabilities.find("verify_screen_sources");
 if(!c.passive_context&&((ai_edit!=config_.capabilities.end()&&ai_edit->second)||(verify_sources!=config_.capabilities.end()&&verify_sources->second))){if constexpr(std::is_same_v<E,ContentLoaded>)c.content_sha256=sha256(e.bytes);else if constexpr(std::is_same_v<E,ScreenReady>)c.content_sha256=e.source_sha256.value_or("");}
 c.definition=std::move(d.value);c.screen_path=c.path;{auto frame_path=frame_path_for(c);if(!frame_path.ok){fail_candidate(frame_path.error);return Result<void>::success();}if(frame_path.value){auto key=allocate();if(!key.ok)return Result<void>::failure(key.error);c.key=key.value;c.path=*frame_path.value;c.awaiting_frame=true;effects.emplace_back(ReadContent{c.key,c.path,config_.limits.max_document_bytes,c.interface_id,std::nullopt,std::nullopt});return Result<void>::success();}}if(c.definition->theme){auto key=allocate();if(!key.ok)return Result<void>::failure(key.error);c.key=key.value;c.path=*c.definition->theme;effects.emplace_back(ReadContent{c.key,c.path,config_.limits.max_document_bytes,c.interface_id,std::nullopt,std::nullopt,true});return Result<void>::success();}}
 else if(c.awaiting_frame){
 Result<ScreenDefinition> frame=Result<ScreenDefinition>::failure(sc_error("invalid_content","A theme reply arrived for a frame read"));
 if constexpr(std::is_same_v<E,ContentLoaded>)frame=decode_screen_bytes(e.bytes,config_.limits,c.path,config_.registry,config_.prune_unreachable_variants?&config_.viewport:nullptr);
 else if constexpr(std::is_same_v<E,ScreenReady>){if(e.definition)frame=Result<ScreenDefinition>::success(*e.definition);}
 if(!frame.ok){fail_candidate(frame.error);return Result<void>::success();}
 auto valid=validate_frame_document(frame.value);if(!valid.ok){fail_candidate(valid.error);return Result<void>::success();}
 auto composed=compose_screen_with_frame(*c.definition,frame.value);if(!composed.ok){fail_candidate(composed.error);return Result<void>::success();}
 c.definition=std::make_shared<const ScreenDefinition>(std::move(composed.value));c.awaiting_frame=false;c.path=c.screen_path;
 if(c.definition->theme){auto key=allocate();if(!key.ok)return Result<void>::failure(key.error);c.key=key.value;c.path=*c.definition->theme;effects.emplace_back(ReadContent{c.key,c.path,config_.limits.max_document_bytes,c.interface_id,std::nullopt,std::nullopt,true});return Result<void>::success();}}
 else{Result<ThemeTokens> theme=Result<ThemeTokens>::failure(sc_error("invalid_content","A screen reply arrived for a theme read"));
 if constexpr(std::is_same_v<E,ContentLoaded>)theme=decode_theme(e.bytes,config_.limits,c.path);
 else if constexpr(std::is_same_v<E,ThemeReady>){auto bounded=preflight_theme(e.theme,config_.limits);theme=bounded.ok?Result<ThemeTokens>::success(e.theme):Result<ThemeTokens>::failure(bounded.error);}
 if(!theme.ok){fail_candidate(theme.error);return Result<void>::success();}c.themes[c.path]=theme.value;if(theme.value.extends){if(c.themes.count(*theme.value.extends)||c.themes.size()>=config_.limits.max_theme_depth){fail_candidate(sc_error("invalid_theme","Screen theme cycle/depth exceeded"));return Result<void>::success();}auto key=allocate();if(!key.ok)return Result<void>::failure(key.error);c.key=key.value;c.path=*theme.value.extends;effects.emplace_back(ReadContent{c.key,c.path,config_.limits.max_document_bytes,c.interface_id,std::nullopt,std::nullopt,true});return Result<void>::success();}}
 auto candidate=std::move(c);m_.candidate.reset();if(candidate.plugin_session_id){auto adopted=adopt_plugin(std::move(candidate.definition),*candidate.plugin_session_id,candidate.scene_revision.value_or(1),std::move(candidate.themes));if(adopted.ok&&candidate.completion_key)effects.emplace_back(RequestCompleted{*candidate.completion_key,Result<JsonValue>::success({})});return adopted;}if(candidate.reset_stack){if(auto old=current()){auto leave=lifecycle(*old,false);if(!leave.ok)return leave;}for(const auto& instance:m_.stack)cancel_owner(instance.id);
 for(auto i=m_.pending.begin();i!=m_.pending.end();){
  if(session_delivery(i->second.machine_delivery)){
   effects.emplace_back(Cancel{i->second.key});
   i=m_.pending.erase(i);
  }else ++i;
 }
 m_.controller_required=requires_controller_connection(*candidate.definition);
 m_.deferred_entry_lifecycle=false;
 if(m_.connection_attempt){effects.emplace_back(Cancel{*m_.connection_attempt});m_.connection_attempt.reset();}
 m_.connection_recovery.reset();
 m_.stack.clear();m_.session_id++;m_.next_request=1;m_.session.clear();m_.session_revision=0;m_.output_draft_owners=0;m_.plugin_state.clear();m_.plugin_state_revisions.clear();m_.retired_plugins.clear();m_.interface_id=candidate.interface_id;m_.default_frame=candidate.start_frame;m_.gesture_navigation=GestureNavigation(candidate.screen_path);if(definitions_)definitions_->retain_revision(candidate.interface_id);}Object parameters;
 for(auto& [name,value]:candidate.arguments)parameters.emplace(name,std::move(value));
 if(candidate.reload_owner){
  const auto finish_reload=[&](Result<JsonValue> outcome){
   if(!outcome.ok)diag(outcome.error);
   if(candidate.completion_key)effects.emplace_back(RequestCompleted{*candidate.completion_key,std::move(outcome)});
   return Result<void>::success();
  };
  auto* active=current();
  if(!active||active->id!=*candidate.reload_owner||!m_.modals.empty()){
   return finish_reload(Result<JsonValue>::failure(sc_error("edit_stale","The edited screen changed while reloading")));
  }
  const bool in_place=screen_edit_preserves_behavior(*active->definition,*candidate.definition,config_.limits);
  if(!in_place&&!candidate.live_reload){
   return finish_reload(Result<JsonValue>::failure(sc_error("edit_reload_conflict","The saved screen changed incompatibly during reload")));
  }
  if(in_place){
  active->definition=std::move(candidate.definition);active->cache={};active->scene.reset();
  active->content_sha256=std::move(candidate.content_sha256);
  active->resolved_theme.reset();active->theme_chain=std::make_shared<const std::map<ContentPath,ThemeTokens>>(std::move(candidate.themes));
  active->input.capture.reset();active->input.pressed_id.reset();active->input.repeat_gate.reset();
  mark(Invalidation::scene);return finish_reload(Result<JsonValue>::success({}));
  }
  // A live reload whose edit changes behaviour: replace the screen (lifecycle and state start again).
 }
 menu_home_transition_=candidate.context_owner.has_value()&&!candidate.passive_context;auto result=activate(std::move(candidate.definition),candidate.screen_path,candidate.interface_id,candidate.mode,candidate.owner_plugin_session_id,candidate.passive_context,std::move(parameters));if(result.ok&&current()){current()->content_sha256=std::move(candidate.content_sha256);current()->theme_chain=std::make_shared<const std::map<ContentPath,ThemeTokens>>(std::move(candidate.themes));current()->resolved_theme.reset();if(candidate.completion_key)effects.emplace_back(RequestCompleted{*candidate.completion_key,Result<JsonValue>::success({})});}return result;}
 else if constexpr(std::is_same_v<E,ContentFailed>){if(m_.candidate&&m_.candidate->key==e.key){fail_candidate(e.error);}else stale(e.key);}
 else if constexpr(std::is_same_v<E,ViewportChanged>){
  auto r=validate_viewport(e.viewport);if(!r.ok)return r;
  const auto& was=writable_config_->viewport;
  if(writable_config_->prune_unreachable_variants&&(was.width!=e.viewport.width||was.height!=e.viewport.height||was.shape!=e.viewport.shape||was.density!=e.viewport.density))
   return Result<void>::failure(sc_error("invalid_config","Viewport size, shape and density are fixed while unreachable variants are pruned"));
  const bool geometry_changed=!same_viewport(was,e.viewport);
  if(geometry_changed){
   m_.alarm.input.cancel();
   m_.home.input.cancel();
  }
  writable_config_->viewport=e.viewport;
  if(m_.connection_recovery)reset_pointer_state(*m_.connection_recovery);
  for(auto& s:m_.stack){
   s.input.capture.reset();s.input.pressed_id.reset();s.input.repeat_gate.reset();
   if(geometry_changed){s.reveal_id=s.input.focus_id;s.resolved_theme.reset();}
   for(auto& kv:s.text_edits){kv.second.composition.clear();kv.second.is_composing=false;}
  }
  mark(Invalidation::scene);
 }
 else if constexpr(std::is_same_v<E,ThemeChanged>){auto bounded=preflight_theme(e.tokens,config_.limits);if(!bounded.ok){diag(bounded.error);return Result<void>::success();}auto r=validate_theme(theme_json(e.tokens),config_.limits);if(!r.ok)diag(r.error);else{writable_config_->theme=r.value;m_.resolved_themes.clear();if(m_.connection_recovery)m_.connection_recovery->resolved_theme.reset();for(auto& screen:m_.stack)screen.resolved_theme.reset();if(text_memo_)text_memo_->clear();mark(Invalidation::scene);}}
 else if constexpr(std::is_same_v<E,ControlsChanged>){if(std::size_t(e.scheme)>std::size_t(ControlScheme::two_button))return Result<void>::failure(sc_error("invalid_config","Unknown control scheme"));writable_config_->controls=e.scheme;mark(Invalidation::scene);}
 else if constexpr(std::is_same_v<E,InputAvailabilityChanged>){auto touch=writable_config_->capabilities.find("input_touch");auto keyboard=writable_config_->capabilities.find("input_keyboard");if(touch==writable_config_->capabilities.end()||keyboard==writable_config_->capabilities.end())return Result<void>::failure(sc_error("invalid_config","Input availability capabilities must be declared at startup"));touch->second=e.touch;keyboard->second=e.keyboard;++m_.host_revision;for(auto& screen:m_.stack){screen.cache.invalidate({"capabilities"});apply_requires(screen);}if(m_.connection_recovery)m_.connection_recovery->cache.invalidate({"capabilities"});mark(Invalidation::scene);}
 else if constexpr(std::is_same_v<E,CoreMachineSnapshot>){
  auto bounded=preflight_machine(e.snapshot,config_.limits);
  if(!bounded.ok)return bounded;
  const bool connected=e.snapshot.connection_state==MachineSnapshot::ConnectionState::connected;
  const bool changed_session=m_.controller_connected&&connected&&machine_number("session_id")!=e.snapshot.session_id;
  // A replacement file can leave Pause at exactly the same coordinates.
  // Its predecessor's press and delivery receipt must not follow it.
  const auto* previous_job=machine_field("job");
  const auto* job=previous_job?object(*previous_job):nullptr;
  const auto previous_path=job?string(field(*job,"path")):std::string{};
  const bool changed_file=previous_path!=e.snapshot.job.path.value_or("")||
   (previous_path.empty()&&job&&string(field(*job,"reported_name"))!=e.snapshot.job.reported_name.value_or(""));
  if(changed_file||changed_session||connected!=m_.controller_connected){
   for(auto& screen:m_.stack){
    if(screen.state.count("playback_delivery")||screen.state.count("cancel_path")){
     screen.input.capture.reset();
     screen.input.pressed_id.reset();
     screen.input.repeat_gate.reset();
     if(&screen==current())m_.context_hold.reset();
    }
    // File changes keep Stop available. A receipt belongs only to the original connection.
    if(screen.latest_stop_request&&(changed_session||connected!=m_.controller_connected)){
     auto reset=set_state(screen.state,screen.state_revision,"stop_delivery",JsonValue("uncertain"),config_.limits);
     if(!reset.ok)return reset;
     screen.latest_stop_request.reset();
     screen.cache.invalidate({"screen.stop_delivery"});
     mark(Invalidation::scene);
    }
    if(!screen.latest_playback_request)continue;
    auto cleared=set_state(screen.state,screen.state_revision,"playback_delivery",JsonValue(Object{}),config_.limits);
    if(!cleared.ok)return cleared;
    screen.latest_playback_request.reset();
    screen.cache.invalidate({"screen.playback_delivery"});
    mark(Invalidation::scene);
   }
  }
  if(changed_session||connected!=m_.controller_connected){
   m_.alarm.cancel_confirmation();
   m_.home.close();
   if(changed_session)++m_.connection_epoch;
   // Preserve the dirty rectangles until the next paint erases the old controller's notices.
   if(m_.toasts.active()||!m_.toast_intents.empty()){
    m_.toasts=MotionToasts{};
    m_.toast_intents.clear();
    mark(Invalidation::interaction);
   }
   m_.context_hold.reset();
   for(auto& screen:m_.stack){
    reset_pointer_state(screen);
    for(const auto* key:{"jog_delivery","probe_cycle_delivery","output_requests"}){
     const auto* previous=field(screen.state,key);
     if(!previous)continue;
     auto next=*previous;
     auto retire=[](JsonValue& value){
      if(value==JsonValue("pending")||value==JsonValue("acknowledged"))value="uncertain";
     };
     if(auto* rows=std::get_if<Object>(&next.data)){
      for(auto& row:*rows)retire(row.second);
     }else retire(next);
     if(next==*previous)continue;
     auto status=set_state(screen.state,screen.state_revision,key,next,config_.limits);
     if(!status.ok)return status;
     screen.cache.invalidate({std::string("screen.")+key});
     mark(Invalidation::scene);
    }
   }
  }
  if(m_.home.select){
   for(const auto& axis:m_.home.axes){
    const auto& axes=e.snapshot.configured_axes;
    if(!axes||!axes->count(axis.first)||axes->at(axis.first)!=axis.second){
     m_.home.close();mark(Invalidation::scene);break;
    }
   }
  }
  if(m_.home.select&&(!connected||e.snapshot.machine_state!="Idle")){m_.home.close();mark(Invalidation::scene);}
  const bool fresh_home_idle=m_.alarm.home.observe(connected,e.snapshot,now_);
  if(connected && (e.snapshot.machine_state=="Alarm" || e.snapshot.machine_state.rfind("Alarm:",0)==0)){
   std::vector<std::pair<std::string,std::string>> identity;for(const auto& item:e.snapshot.alarms)identity.emplace_back(item.code,item.message);
   if(!m_.alarm.active||m_.alarm.state!=e.snapshot.machine_state||m_.alarm.identity!=identity){m_.alarm.cancel_confirmation();}
   m_.alarm.state=e.snapshot.machine_state;m_.alarm.identity=std::move(identity);
   if(!m_.alarm.active){m_.alarm.confirming=false;m_.alarm.input.focus=0;m_.alarm.input.pressed=-1;m_.context_hold.reset();m_.touch_contacts.clear();m_.consumed_touch.reset();for(auto& screen:m_.stack)reset_pointer_state(screen);}
   m_.alarm.active=true;
   const auto reason=e.snapshot.alarms.empty()?std::string():e.snapshot.alarms.back().message;
   if(reason!=m_.alarm.reason)m_.alarm.confirming=false;
   m_.alarm.reason=reason;
  }else if(connected && e.snapshot.machine_state!="unknown" && !e.snapshot.machine_state.empty()){
   if(e.snapshot.machine_state!="Idle")m_.alarm.home.cancel();
   else if(fresh_home_idle){m_.home.axes.clear();if(e.snapshot.configured_axes)for(const auto& item:*e.snapshot.configured_axes)if(item.first.size()==1&&std::string("XYZABC").find(item.first)!=std::string::npos&&!item.second.empty())m_.home.axes.push_back(item);}
   m_.alarm.active=false;m_.alarm.confirming=false;m_.alarm.input.cancel();m_.alarm.reason.clear();m_.alarm.state.clear();m_.alarm.identity.clear();
  }
  if(m_.controller_connected&&!connected){m_.alarm.home.cancel();++m_.connection_epoch;if(m_.alarm.active){m_.alarm.input.focus=1;m_.alarm.confirming=false;m_.alarm.input.cancel();}}
  if(connected)m_.lost={};
  else if(m_.controller_connected)m_.lost=lost_playback(machine_text("machine_state"),machine_field("job"),machine_field("capabilities"));
  auto value=machine_json(e.snapshot);
  std::get<Object>(value.data)["connection_epoch"]=double(m_.connection_epoch);
  auto valid=validate_json(value,config_.limits);
  if(!valid.ok)return valid;
  expire_output_drafts(std::get<Object>(value.data),changed_session||connected!=m_.controller_connected);
  // Keep the latest actual observation in the model. Only delay painting
  // a steady travel update, never controller handling or a safety change.
  m_.probe_paint_due.reset();
  const bool travelling=connected&&!changed_session&&m_.probing&&e.snapshot.probing&&
    probe_preview::moving_within_leg(*m_.probing,*e.snapshot.probing);
  if(connected&&!changed_session&&current()&&current()->path=="shared/machine-v1/probing/review.yaml"&&
     e.snapshot.machine_state=="Run"&&machine_text("machine_state")=="Run"&&e.snapshot.alarms.empty()&&
     e.snapshot.probe.value_or("")==machine_text("probe")&&
     !m_.alarm.active&&!m_.connection_recovery&&travelling){
   const auto* previous=machine_field("capabilities");
   const auto& caps=std::get<Object>(value.data).at("capabilities");
   if(previous&&*previous==caps&&boolean(field(std::get<Object>(caps.data),"probe_stop"))){
    // Full map and bore paints can exceed 150 ms in S3 emulation.
    const auto fps=std::clamp(double(config_.limits.max_animation_fps),1.,4.);
    const auto due=m_.probe_painted_at+frame_interval(fps);
    if(now_<due)m_.probe_paint_due=due;
   }
  }
  m_.machine=std::make_shared<const JsonValue>(std::move(value));
  m_.probe_history=connected&&e.snapshot.probe_history?
   std::make_shared<const std::vector<ProbeRecord>>(*e.snapshot.probe_history):nullptr;
  if(connected&&e.snapshot.probing){
   const auto& incoming=*e.snapshot.probing;
   const bool changed=!m_.probing||!probe_preview::same_geometry(*m_.probing,incoming);
   if(changed){
    ++m_.probe_geometry_revision;
    if(!travelling||!probe_preview::inside_leg(incoming))++m_.probe_material_revision;
   }
   // The typed state also owns the manual indexing and exchange checkpoints.
   if(changed||m_.probing->stage!=incoming.stage||m_.probing->review!=incoming.review)
    m_.probing=std::make_shared<const ProbeProgress>(incoming);
  }else if(m_.probing){
   ++m_.probe_geometry_revision;++m_.probe_material_revision;
   m_.probing.reset();
  }
  m_.controller_connected=connected;
  ++m_.machine_revision;
  if(m_.alarm.home.take_ready(connected,e.snapshot.machine_state=="Idle",now_)){
   m_.home.open();mark(Invalidation::scene);
  }
  for(auto& screen:m_.stack)screen.cache.invalidate({"machine"});
  for(auto& screen:m_.stack)if(apply_requires(screen))mark(Invalidation::scene);
  if(m_.connection_recovery)m_.connection_recovery->cache.invalidate({"machine"});
  if(!m_.probe_paint_due)mark(Invalidation::scene);
  if(connected&&m_.deferred_entry_lifecycle&&current()){
   m_.deferred_entry_lifecycle=false;
   return lifecycle(*current(),true);
  }
 }
 else if constexpr(std::is_same_v<E,HostRootChanged>){Model::Root* root=e.root=="settings"?&m_.settings:e.root=="network"?&m_.network:e.root=="live"?&m_.live:nullptr;if(!root)return Result<void>::failure(sc_error("invalid_content","Unknown host root"));auto r=validate_json(e.value,config_.limits);if(!r.ok)return r;if(!std::holds_alternative<Object>(e.value.data))return Result<void>::failure(sc_error("invalid_content","Host root must be an object"));if(e.root=="settings"){
  change_probe_owner(e.value);
  // Archive rows are private to History. Avoid copying up to 80 old
  // reports and points into every binding snapshot and animation frame.
  auto settings=std::get<Object>(e.value.data);
  auto archive=settings.extract("probe_archive");
  m_.probe_archive=archive.empty()?nullptr:std::make_shared<const JsonValue>(std::move(archive.mapped()));
  *root=std::make_shared<const JsonValue>(std::move(settings));
  for(auto& screen:m_.stack)if(screen.path=="shared/machine-v1/probing/history.yaml")screen.probe_live_revision.reset();
 }else *root=std::make_shared<const JsonValue>(e.value);
 m_.host_revision++;for(auto& s:m_.stack)s.cache.invalidate({e.root});if(m_.connection_recovery)m_.connection_recovery->cache.invalidate({e.root});mark(Invalidation::scene);for(const auto& refusal:e.rejected)diag(sc_error("setting_rejected",refusal.key+": "+refusal.message));}
 else if constexpr(std::is_same_v<E,MeasurementsChanged>){if(!valid_time(e.generation)||e.generation<m_.generation)return Result<void>::failure(sc_error("invalid_content","Measurement generation regressed"));m_.generation=e.generation;if(text_memo_)text_memo_->clear();mark(Invalidation::scene);}
 else if constexpr(std::is_same_v<E,CoreMachineCompleted>){
  if(m_.connection_attempt&&*m_.connection_attempt==e.key){
   m_.connection_attempt.reset();
   if(m_.connection_recovery){
    auto& recovery=*m_.connection_recovery;
    recovery.state["failure"]=e.result.ok?JsonValue(""):JsonValue(e.result.error.message);
    ++recovery.state_revision;
    recovery.cache.invalidate({"screen.failure"});
    mark(Invalidation::scene);
   }
   return Result<void>::success();
  }
  auto pending=m_.pending.find(e.key.request_id);
  const bool current_unlock=m_.controller_connected&&pending!=m_.pending.end()&&pending->second.key==e.key&&
   pending->second.controller_epoch==m_.connection_epoch&&pending->second.machine_intent==MachineIntent::Kind::unlock;
  if(current_unlock&&pending->second.node_id==std::optional<std::string>("~alarm.home_unlock"))
   m_.alarm.home.reply(e.result.ok&&e.delivery_state==DeliveryState::acknowledged,now_);
  if(m_.alarm.home.take_ready(m_.controller_connected,machine_text("machine_state")=="Idle",now_)){m_.home.open();mark(Invalidation::scene);}
  const bool refresh_after_unlock=current_unlock&&e.result.ok&&e.delivery_state==DeliveryState::acknowledged;
  if(refresh_after_unlock&&m_.pending.size()+1<config_.limits.max_pending_effects){auto refresh_key=allocate();if(!refresh_key.ok)return Result<void>::failure(refresh_key.error);MachineIntent intent;intent.kind=MachineIntent::Kind::refresh_status;Pending refresh{refresh_key.value,Pending::Kind::machine,0,std::string("~alarm.refresh"),now_};refresh.machine_intent=intent.kind;m_.pending.emplace(refresh_key.value.request_id,std::move(refresh));Origin origin;origin.service=Origin::Service::core;origin.session_id=refresh_key.value.session_id;if(current())origin.screen_instance_id=current()->id;origin.node_id="~alarm.refresh";effects.emplace_back(MachineRequestEffect{refresh_key.value,std::move(intent),std::move(origin),false});}
  if(pending!=m_.pending.end()&&pending->second.key==e.key){
   // A reply belongs to the screen that issued it, including while a detour covers it.
   const auto owner=std::find_if(m_.stack.begin(),m_.stack.end(),[&](const auto& screen){return screen.id==pending->second.owner;});
   const auto record_delivery=[&](const char* key,const JsonValue& value){
    if(owner==m_.stack.end())return Result<void>::success();
    auto state=set_state(owner->state,owner->state_revision,key,value,config_.limits);
    if(state.ok){
     owner->cache.invalidate({std::string("screen.")+key});
     mark(Invalidation::scene);
    }
    return state;
   };
   if(const auto it=m_.toast_intents.find(e.key.request_id);it!=m_.toast_intents.end()){m_.toasts.answered(it->second,e.result.ok,machine_number("timestamp"),now_);m_.toast_intents.erase(it);mark(Invalidation::interaction);}
   const bool same_controller=pending->second.controller_epoch==m_.connection_epoch;
   const char* outcome=!same_controller?"uncertain":
                       e.result.ok&&e.delivery_state==DeliveryState::acknowledged?"acknowledged":
                       e.delivery_state==DeliveryState::not_sent?"not_sent":"uncertain";
   const auto tracked=pending->second.machine_delivery;
   if(tracked==MachineDelivery::console&&same_controller&&e.result.ok&&e.delivery_state==DeliveryState::acknowledged){
    // A reply may arrive while the operator is already editing another line.
    if(owner!=m_.stack.end()){
     const auto submitted=string(field(owner->state,"console_command_line"));
     const auto draft=owner->drafts.find("console_text");
     if(!submitted.empty()&&string(field(owner->state,"console_text"))==submitted&&
        (draft==owner->drafts.end()||draft->second==JsonValue(submitted))){
      auto cleared=record_delivery("console_text",JsonValue(""));
      if(!cleared.ok)return cleared;
      owner->drafts.erase("console_text");
      owner->text_edits.erase("console_text");
     }
    }
    const auto* fields=object(e.result.value);
    if(fields){
     const auto reply=string(field(*fields,"console_reply"));
     if(reply.size()<=768){
      auto saved=record_delivery("console_reply",JsonValue(reply));
      if(!saved.ok)return saved;
     }
    }
   }
   if(const auto* key=machine_delivery_key(tracked)){
    const char* delivery=outcome;
    if(session_delivery(tracked)){
     auto state=state_write(Action::Scope::session,key,JsonValue(delivery));
     if(!state.ok)return state;
    }else{
     if(owner!=m_.stack.end()&&(tracked!=MachineDelivery::stop||owner->latest_stop_request==e.key)&&
        (tracked!=MachineDelivery::playback||owner->latest_playback_request==e.key)){
      auto status=tracked==MachineDelivery::playback
       ?playback_delivery(pending->second.machine_intent.value(),delivery):JsonValue(delivery);
      // Keep the last successful reply through failed refreshes. The receipt is
      // local to this screen and link, and never changes reported axis state.
      if(tracked==MachineDelivery::status_refresh&&owner->definition->state_defaults.count("status_refresh_reply")){
       if(!m_.controller_connected||pending->second.controller_epoch!=m_.connection_epoch)status=JsonValue("uncertain");
       else if(e.result.ok&&e.delivery_state==DeliveryState::acknowledged){
        auto saved=record_delivery("status_refresh_reply",JsonValue(Object{
         {"epoch",double(m_.connection_epoch)},{"at",double(now_)}}));
        if(!saved.ok)return saved;
       }
      }
      auto state=record_delivery(key,status);
      if(!state.ok)return state;
     }
    }
   }
   if(pending->second.machine_intent){
    const auto intent=*pending->second.machine_intent;
    const auto& row=pending->second.output_row;
    if(owner!=m_.stack.end()&&(!row.empty()||
       (intent==MachineIntent::Kind::jog&&owner->definition->state_defaults.count("jog_delivery")))){
     // A later acknowledgement cannot mask a lost reply or a refused step.
     const auto* statuses=field(owner->state,"output_requests");
     const auto* rows=statuses?object(*statuses):nullptr;
     const auto prior=row.empty()?string(field(owner->state,"jog_delivery")):
                      rows?string(field(*rows,row)):std::string{};
     const std::string_view reply=outcome;
     const auto result=prior=="uncertain"||reply=="uncertain"?"uncertain":
       prior=="not_sent"||reply=="not_sent"?"not_sent":
       has_pending_step(owner->id,row,&e.key)?"pending":"acknowledged";
     if(row.empty()){
      auto state=record_delivery("jog_delivery",JsonValue(result));
      if(!state.ok)return state;
     }else if(rows&&rows->count(row)){
      auto next=*rows;
      next[row]=result;
      auto state=record_delivery("output_requests",JsonValue(std::move(next)));
      if(!state.ok)return state;
     }
    }
    const auto* key=intent==MachineIntent::Kind::move_absolute_xy?"absolute_delivery":screen_delivery_key(intent);
    if(key){
     const char* delivery=outcome;
     if(same_controller&&(intent==MachineIntent::Kind::job_select||intent==MachineIntent::Kind::job_move||intent==MachineIntent::Kind::job_delete)&&!e.result.ok){
      const auto& code=e.result.error.code;
      if(code=="permission_denied")delivery="denied";
      else if(code=="malformed_response")delivery="unreadable";
      else if(code=="timeout")delivery="timeout";
      else if(code=="command_rejected")delivery="rejected";
     }
     if(same_controller&&intent==MachineIntent::Kind::job_list&&!e.result.ok){
      const auto& code=e.result.error.code;
      delivery=code=="permission_denied"?"denied":code=="timeout"?"timeout":"unreadable";
     }
     auto state=record_delivery(key,JsonValue(delivery));
     if(!state.ok)return state;
    }
   }
  }
  // Only the live caller may receive a successful selection. A late reply
  // must never pop an unrelated screen or a modal on a new connection.
  if(pending!=m_.pending.end()&&pending->second.key==e.key&&!pending->second.picked_path.empty()&&
     current()&&current()->id==pending->second.owner&&!m_.candidate&&m_.modals.empty()&&
     m_.controller_connected&&pending->second.picker_session==machine_number("session_id")&&
     pending->second.picker_epoch==machine_number("connection_epoch")&&
     e.result.ok&&e.delivery_state==DeliveryState::acknowledged){
   const bool return_to_caller=pending->second.return_to_picker_caller;
   auto saved=state_write(Action::Scope::session,"job_path",JsonValue(pending->second.picked_path));
   auto done=settle(e.key,e.result,Pending::Kind::machine);
   if(!done.ok||!saved.ok)return done.ok?saved:done;
   return return_to_caller?back():done;
  }
  return settle(e.key,e.result,Pending::Kind::machine);
 }
 else if constexpr(std::is_same_v<E,CoreScreenEditCompleted>){auto found=m_.pending.find(e.key.request_id);if(found==m_.pending.end()||!(found->second.key==e.key)||found->second.kind!=Pending::Kind::screen_edit){stale(e.key);return Result<void>::success();}const auto pending=found->second;m_.pending.erase(found);if(!e.result.ok){diag(e.result.error);mark(Invalidation::scene);return Result<void>::success();}const auto& commit=e.result.value;if(commit.interface_id.empty()||!pending.base_interface_id||!pending.edit_path||commit.path!=*pending.edit_path||(!commit.changed&&commit.interface_id!=*pending.base_interface_id))return Result<void>::failure(sc_error("stale_completion","Screen edit commit metadata does not match its request"));auto active=current();if(!active||active->id!=pending.owner||active->path!=*pending.edit_path||m_.interface_id!=pending.base_interface_id)return Result<void>::failure(sc_error("stale_completion","The edited screen changed before its edit was applied"));if(!commit.changed){mark(Invalidation::scene);return Result<void>::success();}/* In place (same id) on a device; a new working revision in the browser. The definition cache is keyed by the bytes' digest, so the replace navigation decodes the edited source. */m_.interface_id=commit.interface_id;
 std::map<std::string,std::string> arguments;
 for(const auto& [name,value]:active->parameters)arguments.emplace(name,std::get<std::string>(value.data));
 return navigate(active->path,Action::NavigationMode::replace,arguments);}
 else if constexpr(std::is_same_v<E,PluginFinished>)return settle(e.key,e.result,Pending::Kind::plugin);
 else if constexpr(std::is_same_v<E,SoundCompleted>)return settle(e.key,e.result,Pending::Kind::sound);
 else if constexpr(std::is_same_v<E,PluginScene>){auto reject=[&](ScError error){diag(error);if(e.key)effects.emplace_back(RequestCompleted{*e.key,Result<JsonValue>::failure(error)});return Result<void>::success();};if(connection_blocked())return reject(sc_error("controller_disconnected","Restore the controller connection before opening a plugin screen"));if(m_.candidate)return reject(sc_error("navigation_busy","A content/theme load is pending"));auto scope=plugin_scope(e.session_id);if(!scope.ok)return reject(scope.error);auto bounded=preflight_screen(e.screen,config_.limits);if(!bounded.ok)return reject(bounded.error);auto d=validate_screen(screen_json(e.screen),config_.limits,config_.registry);if(!d.ok)return reject(d.error);auto existing=std::find_if(m_.stack.begin(),m_.stack.end(),[&](const ScreenSession& s){return s.plugin_session_id==e.session_id;});auto revision=e.scene_revision.value_or(existing==m_.stack.end()?1:existing->scene_revision.value_or(0)+1);if(!valid_time(revision)||revision==0||(existing!=m_.stack.end()&&revision<=existing->scene_revision.value_or(0)))return reject(sc_error("stale_completion","Plugin scene revision did not advance"));if(d.value.theme){if(m_.candidate)return reject(sc_error("navigation_busy","A content/theme load is pending"));auto key=allocate();if(!key.ok)return Result<void>::failure(key.error);Candidate candidate;candidate.key=key.value;candidate.path=*d.value.theme;candidate.mode=Action::NavigationMode::push;candidate.interface_id=m_.interface_id.value_or("");candidate.started_at=now_;candidate.definition=std::make_shared<const ScreenDefinition>(std::move(d.value));candidate.plugin_session_id=e.session_id;candidate.scene_revision=revision;candidate.completion_key=e.key;effects.emplace_back(ReadContent{candidate.key,candidate.path,config_.limits.max_document_bytes,candidate.interface_id,std::nullopt,std::nullopt,true});m_.candidate=std::move(candidate);return Result<void>::success();}auto adopted=adopt_plugin(std::make_shared<const ScreenDefinition>(std::move(d.value)),e.session_id,revision);if(!adopted.ok)return adopted;if(e.key)effects.emplace_back(RequestCompleted{*e.key,Result<JsonValue>::success({})});}
 else if constexpr(std::is_same_v<E,CorePluginAction>){auto scope=plugin_scope(e.plugin_session_id);if(!scope.ok)return scope;if(e.action.kind!=Action::Kind::navigate&&e.action.kind!=Action::Kind::back&&e.action.kind!=Action::Kind::show_dialog&&e.action.kind!=Action::Kind::close_dialog)return Result<void>::failure(sc_error("permission_denied","Plugin core action must use authorized navigation/dialog lane"));auto bounded=preflight_action(e.action,config_.limits);if(!bounded.ok)return bounded;JsonValue actions(Array{action_json(e.action)});auto valid=validate_json(actions,config_.limits);if(!valid.ok)return valid;auto decoded=decode_actions(&actions,config_.limits);if(!decoded.ok)return Result<void>::failure(decoded.error);action_plugin_scope_=e.plugin_session_id;auto r=run_actions(decoded.value);action_plugin_scope_.reset();if(!r.ok)return r;if(e.action.kind==Action::Kind::navigate&&m_.candidate){m_.candidate->completion_key=e.key;m_.candidate->owner_plugin_session_id=e.plugin_session_id;}else effects.emplace_back(RequestCompleted{e.key,Result<JsonValue>::success({})});}
 else if constexpr(std::is_same_v<E,CorePluginStateRequest>){if(std::size_t(e.operation)>1||e.state_key.empty()||e.state_key=="__proto__"||e.state_key=="prototype"||e.state_key=="constructor"||e.state_key.size()>config_.limits.max_string_bytes||!valid_utf8(e.state_key))return Result<void>::failure(sc_error("invalid_content","Invalid plugin state operation/key"));auto scope=plugin_scope(e.plugin_session_id);if(!scope.ok)return scope;auto i=m_.plugin_state.find(e.plugin_session_id);if(e.operation==PluginStateRequest::Operation::set){if(!e.value)return Result<void>::failure(sc_error("invalid_content","State write needs value"));auto& revision=m_.plugin_state_revisions[e.plugin_session_id];auto r=set_state(i->second,revision,e.state_key,*e.value,config_.limits);if(!r.ok)return r;}auto value=field(i->second,e.state_key);effects.emplace_back(RequestCompleted{e.key,Result<JsonValue>::success(value?*value:JsonValue())});}
 else if constexpr(std::is_same_v<E,PluginScopeRetired>){if(!m_.retired_plugins.count(e.plugin_session_id)&&m_.retired_plugins.size()>=config_.limits.max_pending_effects)return Result<void>::failure(sc_error("limit_exceeded","Retired plugin scope capacity exceeded"));m_.retired_plugins.insert(e.plugin_session_id);if(m_.candidate&&(m_.candidate->plugin_session_id==e.plugin_session_id||m_.candidate->owner_plugin_session_id==e.plugin_session_id)){effects.emplace_back(Cancel{m_.candidate->key});fail_candidate(sc_error("canceled","Plugin candidate owner retired"));}for(auto i=m_.modals.begin();i!=m_.modals.end();){if(i->plugin_session_id==e.plugin_session_id){effects.emplace_back(Cancel{i->key});effects.emplace_back(RequestCompleted{i->key,Result<JsonValue>::failure(sc_error("canceled","Plugin dialog owner retired"))});m_.pending.erase(i->key.request_id);i=m_.modals.erase(i);}else ++i;}auto visible=current()?current()->id:0;for(const auto& s:m_.stack)if(s.plugin_session_id==e.plugin_session_id)cancel_owner(s.id);m_.stack.erase(std::remove_if(m_.stack.begin(),m_.stack.end(),[&](const ScreenSession& s){return s.plugin_session_id==e.plugin_session_id;}),m_.stack.end());m_.plugin_state.erase(e.plugin_session_id);m_.plugin_state_revisions.erase(e.plugin_session_id);if(auto s=current()){s->lifecycle=ScreenLifecycle::visible;s->input.capture.reset();s->input.pressed_id.reset();s->input.repeat_gate.reset();if(s->id!=visible){auto enter=lifecycle(*s,true);if(!enter.ok)return enter;}}mark(Invalidation::scene);}
 else if constexpr(std::is_same_v<E,DialogFailed>){auto modal=std::find_if(m_.modals.begin(),m_.modals.end(),[&](const Modal& d){return d.key==e.key&&d.dialog.id==e.dialog_id;});if(modal==m_.modals.end()){stale(e.key);return Result<void>::success();}m_.modals.erase(modal);m_.pending.erase(e.key.request_id);effects.emplace_back(RequestCompleted{e.key,Result<JsonValue>::failure(e.error)});diag(e.error);mark(Invalidation::scene);}
 else if constexpr(std::is_same_v<E,DialogResult>){if(m_.modals.empty()||!(m_.modals.back().key==e.key)||m_.modals.back().dialog.id!=e.dialog_id)return Result<void>::failure(sc_error("invalid_dialog_result","Unmatched dialog result"));return close_dialog(e.dialog_id,std::holds_alternative<std::nullptr_t>(e.result.data)?std::optional<JsonValue>{}:std::optional<JsonValue>{e.result});}
 else if constexpr(std::is_same_v<E,CoreGesture>){
  if(connection_blocked()&&!e.configuration&&!e.favorites)return Result<void>::success();
  if(e.favorites){if(!validate_favorite_configuration(*e.favorites))return Result<void>::failure(sc_error("invalid_content","Invalid favorites configuration"));m_.favorites=*e.favorites;}
  if(e.configuration){const auto& configuration=*e.configuration;PressRecognizer recognizer;bool valid=configuration.version==1&&recognizer.configure(configuration.timing);
   for(const auto& button:configuration.bindings){if(std::size_t(button.first)>=std::size_t(PressButton::count))valid=false;for(const auto& binding:button.second)if(binding.first==PressGesture::single||std::size_t(binding.first)>std::size_t(PressGesture::triple)||!validate_gesture_action(binding.second))valid=false;}
   if(!valid)return Result<void>::failure(sc_error("invalid_content","Invalid gesture configuration"));
   m_.gesture_configuration=configuration;
  }return (connection_blocked()||m_.alarm.active)?Result<void>::success():gesture(e.action);
 }
 else if constexpr(std::is_same_v<E,CoreInput>){if(m_.home.select)return home_input(e.event);if(m_.alarm.active)return alarm_input(e.event);if(e.event.kind==InputEvent::Kind::pointer_down)m_.toasts.pointer(e.event.x,e.event.y);if(connection_blocked())return recover_connection(e.event);event_env_.reset();auto s=current();if(!s||!s->frame)return Result<void>::success();if(observe_context_touch(e.event,*s))return Result<void>::success();if(!m_.modals.empty())return e.event.kind==InputEvent::Kind::back||(e.event.kind==InputEvent::Kind::key&&e.event.key=="Escape"&&e.event.pressed&&!e.event.repeat)?back():Result<void>::success();if(e.event.kind==InputEvent::Kind::pointer_cancel)for(auto& item:s->text_edits){item.second.composition.clear();item.second.is_composing=false;}if(s->plugin_session_id)effects.emplace_back(CorePluginInput{*s->plugin_session_id,s->scene_revision.value_or(s->frame->revision),e.event});auto routed=route_screen_input(*s,e.event);if(routed.back){if(probe_owns_screen())return Result<void>::success();auto id=s->input.focus_id;if(id){auto edit=s->text_edits.find(*id);if(edit!=s->text_edits.end()&&(edit->second.draft!=edit->second.committed||edit->second.is_composing||edit->second.rejected)){auto canceled=edit_text(edit->second,"cancel","",config_.limits.max_string_bytes,config_.limits.max_string_bytes);if(!canceled.ok)return Result<void>::failure(canceled.error);canceled.value.rejected.reset();edit->second=std::move(canceled.value);s->drafts.erase(*id);auto definition=s->definitions->find(*id);if(definition!=s->definitions->end()){auto authored=definition->second->events.find("cancel");if(authored!=definition->second->events.end()){auto actions=authored->second;return run_actions(actions,*id);}}return Result<void>::success();}}return back();}if(routed.pointer){const auto& p=*routed.pointer;auto n=s->definitions->find(p.node_id);EventEnv env;env.pointer=JsonValue(Object{{"x",p.x},{"y",p.y},{"u",p.u},{"v",p.v},{"dx",p.dx},{"dy",p.dy},{"pressed",p.pressed}});env.locals={{"w",p.width},{"h",p.height}};event_env_=std::move(env);if(n!=s->definitions->end()){const char* phase=p.phase==PointerRoute::Phase::press?"press":p.phase==PointerRoute::Phase::drag?"drag":"release";auto found=n->second->events.find(phase);std::vector<Action> list=found==n->second->events.end()?std::vector<Action>{}:found->second;std::string id=n->first;auto r=run_actions(list,id);event_env_.reset();if(!r.ok)return r;}else event_env_.reset();}
 if(routed.surface_adjust){const auto& a=*routed.surface_adjust;auto n=s->definitions->find(a.first);double w=0,h=0;for(const auto& rendered:s->frame->nodes)if(rendered.id==a.first){w=rendered.bounds.width;h=rendered.bounds.height;}EventEnv env;env.locals={{"delta",a.second},{"w",w},{"h",h}};event_env_=std::move(env);if(n!=s->definitions->end()){auto found=n->second->events.find("adjust");std::vector<Action> list=found==n->second->events.end()?std::vector<Action>{}:found->second;std::string id=n->first;auto r=run_actions(list,id);event_env_.reset();if(!r.ok)return r;}else event_env_.reset();}
 // Publish the selected draft before authored change actions evaluate their bindings.
 if(routed.select){if(e.event.kind!=InputEvent::Kind::select_item)s->reveal_id=routed.select->first;s->drafts[routed.select->first]=JsonValue(routed.select->second);auto selected_draft=state_write(Action::Scope::screen,"draft_"+routed.select->first,JsonValue(routed.select->second));if(!selected_draft.ok)return selected_draft;
  // Cursor movement in these built-in lists waits for activation. A direct row selection still invokes the row.
  const auto& list_id=routed.select->first;
  const auto selected=s->definitions->find(list_id);
  const bool confirm_row=(utilities::reorder.owns(s->path,list_id))||
      (s->passive_context&&utilities::screen.owns(s->path,list_id))||
      (selected!=s->definitions->end()&&selected->second->events.count("submit"));
  const bool cursor_only=e.event.kind!=InputEvent::Kind::select_item&&confirm_row;
  if(!cursor_only&&selected!=s->definitions->end()){auto found=selected->second->events.find("change");if(found!=selected->second->events.end()){auto actions=found->second;const std::string node_id=selected->first;auto changed=run_actions(actions,node_id);if(!changed.ok)return changed;s=current();if(!s)return Result<void>::success();}}}
 apply_scroll(*s,routed);if(routed.adjust){auto n=s->definitions->find(routed.adjust->first);if(n!=s->definitions->end()){auto draft=s->drafts.find(n->first);JsonValue previous=draft!=s->drafts.end()?draft->second:n->second->kind==PrimitiveKind::list?JsonValue(n->second->widget->selected_key.value_or("")):n->second->widget->value.value_or(JsonValue());for(const auto& rendered:s->frame->nodes)if(rendered.id==n->first){if(n->second->kind==PrimitiveKind::list&&rendered.selected_key)previous=JsonValue(*rendered.selected_key);else if(rendered.value)previous=*rendered.value;}auto r=adjust_value(*n->second,previous,routed.adjust->second);if(!r.ok)return Result<void>::failure(r.error);if(!std::holds_alternative<std::nullptr_t>(r.value.data))s->drafts[n->first]=r.value;}}
 // Selecting help changes inert illustration data, never the described action.
 if(utilities::help.matches(s->path)&&(routed.select||routed.adjust)){
  auto definition=s->definitions->find(utilities::help.list);auto draft=s->drafts.find(utilities::help.list);
  if(definition!=s->definitions->end()&&draft!=s->drafts.end())for(const auto& item:definition->second->widget->items)if(item.key==string(&draft->second)&&item.value){auto r=state_write(Action::Scope::session,"gesture_help_preview",*item.value);if(!r.ok)return r;break;}
 }
 if(routed.text){auto n=s->definitions->find(routed.text->first);if(n!=s->definitions->end()&&(n->second->kind==PrimitiveKind::text_input||n->second->kind==PrimitiveKind::number_input)){auto i=s->text_edits.find(n->first);TextDraft text;if(i!=s->text_edits.end())text=i->second;else{for(const auto& rendered:s->frame->nodes)if(rendered.id==n->first&&rendered.value&&!std::holds_alternative<std::nullptr_t>(rendered.value->data))text.committed=scalar_text(*rendered.value);text.draft=text.committed;}const auto& input=routed.text->second;std::string kind=input.kind==InputEvent::Kind::text&&input.edit_mode==InputEvent::EditMode::replace?"replace":input.kind==InputEvent::Kind::composition_start?"composition_start":input.kind==InputEvent::Kind::composition_update?"composition_update":input.kind==InputEvent::Kind::composition_end?(input.edit_mode==InputEvent::EditMode::replace?"composition_replace":"composition_end"):input.kind==InputEvent::Kind::key?"backspace":"append";auto r=edit_text(text,kind,input.text,n->second->widget->max_length.value_or(config_.limits.max_string_bytes),config_.limits.max_string_bytes);if(!r.ok)return Result<void>::failure(r.error);// Numeric fields can start with a displayed zero. Canonicalize only the
 // integer prefix of an edit, before strict validation. Never rewrite a PIN,
 // a text field, an exponent, fractional precision or an active composition.
 if(n->second->kind==PrimitiveKind::number_input&&!r.value.is_composing){
  auto& draft=r.value.draft;
  const std::size_t start=!draft.empty()&&draft.front()=='-'?1:0;
  auto first=start;
  while(first+1<draft.size()&&draft[first]=='0'&&draft[first+1]>='0'&&draft[first+1]<='9')++first;
  draft.erase(start,first-start);
 }
 s->text_edits[n->first]=r.value;if(n->second->kind==PrimitiveKind::text_input)s->drafts[n->first]=JsonValue(r.value.draft);}}
 if(routed.activate_id){auto n=s->definitions->find(*routed.activate_id);if(n!=s->definitions->end()){auto edit=s->text_edits.find(n->first);if(edit!=s->text_edits.end()&&edit->second.is_composing)return Result<void>::success();if(edit!=s->text_edits.end()&&n->second->kind==PrimitiveKind::number_input){auto numeric=commit_number(edit->second.draft,*n->second);if(!numeric.ok){edit->second.rejected=numeric.error.message;diag(numeric.error);return Result<void>::success();}s->drafts[n->first]=JsonValue(numeric.value);}if(n->second->kind==PrimitiveKind::toggle){JsonValue value=n->second->widget->value.value_or(JsonValue());for(const auto& rendered:s->frame->nodes)if(rendered.id==n->first&&rendered.value)value=*rendered.value;auto toggled=adjust_value(*n->second,value,1);if(!toggled.ok)return Result<void>::failure(toggled.error);s->drafts[n->first]=toggled.value;}
  // The layout selects the first visible item on initial focus and when a
  // refreshed list loses its old key. Submit exactly what the operator sees.
  if(n->second->kind==PrimitiveKind::list&&n->second->events.count("submit")){
   const auto& nodes=s->frame->nodes;
   auto visible=std::find_if(nodes.begin(),nodes.end(),[&](const auto& item){return item.id==n->first;});
   if(visible==nodes.end()||!visible->selected_key)return Result<void>::success();
   s->drafts[n->first]=JsonValue(*visible->selected_key);
  }
  auto draft=s->drafts.find(n->first);bool has_draft=draft!=s->drafts.end();if(has_draft){auto r=state_write(Action::Scope::screen,"draft_"+n->first,draft->second);if(!r.ok)return r;}U32 owner=s->id;std::string node_id=n->first;auto authored=n->second->events.find((routed.submit||n->second->kind==PrimitiveKind::list)&&n->second->events.count("submit")?"submit":has_draft?"change":"activate");std::vector<Action> action_list=authored==n->second->events.end()?std::vector<Action>{}:authored->second;if(n->second->kind==PrimitiveKind::canvas||n->second->kind==PrimitiveKind::svg){EventEnv env;double w=0,h=0;for(const auto& rendered:s->frame->nodes)if(rendered.id==node_id){w=rendered.bounds.width;h=rendered.bounds.height;}env.locals={{"w",w},{"h",h}};
  if(e.event.kind==InputEvent::Kind::pointer_up&&routed.pointer&&routed.pointer->node_id==node_id){
   const auto& pointer=*routed.pointer;
   env.pointer=JsonValue(Object{{"x",pointer.x},{"y",pointer.y},{"u",pointer.u},{"v",pointer.v},
                                {"dx",pointer.dx},{"dy",pointer.dy},{"pressed",pointer.pressed}});
  }
  event_env_=std::move(env);}
  const bool numeric_commit=has_draft&&n->second->kind==PrimitiveKind::number_input;
  std::optional<std::string> value_binding;
  if(has_draft&&(n->second->kind==PrimitiveKind::number_input||n->second->kind==PrimitiveKind::text_input)){
   const auto bound=n->second->bindings.find("value");
   if(bound!=n->second->bindings.end())value_binding=bound->second;
  }
  const auto first_effect=effects.size();
  auto committed=run_actions(action_list,node_id,!has_draft&&!routed.submit?std::optional<U32>{owner}:std::nullopt);
  event_env_.reset();if(!committed.ok)return committed;
  bool submitted_binding=false;
  if(value_binding&&(effects.size()>first_effect||numeric_commit)){
   const auto binding=parse_binding(*value_binding,config_.limits);
   if(binding.ok){
    const auto paths=dependencies(binding.value);
    submitted_binding=std::any_of(effects.begin()+first_effect,effects.end(),[&](const auto& effect){
     const auto* write=std::get_if<SettingWrite>(&effect);
     return write&&paths.count("settings."+write->key);
    });
    // A numeric editor can commit directly to the same state as a slider or
    // step buttons. Only release the overlay for an unconditional write back
    // to its own value. Keep unsubmitted edits and unrelated actions intact.
    if(numeric_commit&&action_list.size()==1&&effects.size()==first_effect){
     const auto& write=action_list.front();
     if(write.kind==Action::Kind::set_state&&!write.condition&&
        write.value_expr&&*write.value_expr=="screen.draft_"+node_id){
      const auto path=(write.scope==Action::Scope::screen?"screen.":"session.")+write.key;
      submitted_binding=paths.count(path)!=0;
     }
    }
   }
  }
  for(auto& live:m_.stack)if(live.id==owner){
   if(submitted_binding){
    live.drafts.erase(node_id);
    live.text_edits.erase(node_id);
    mark(Invalidation::scene);
   }else if(m_.pending.empty()){
    auto active_edit=live.text_edits.find(node_id);
    if(active_edit!=live.text_edits.end()){
     active_edit->second.committed=active_edit->second.draft;
     active_edit->second.rejected.reset();
    }
   }
   break;
  }
 }}
 }
 else if constexpr(std::is_same_v<E,Tick>){
  if(m_.probe_paint_due&&now_>=*m_.probe_paint_due)mark(Invalidation::scene);
  if(m_.alarm.confirming&&now_>=m_.alarm.confirm_until){m_.alarm.confirming=false;mark(Invalidation::interaction);}
  if(m_.context_hold&&m_.context_hold->due<=now_){
   const auto hold=*m_.context_hold;m_.context_hold.reset();
   auto screen=current();
   if(screen&&screen->id==hold.owner&&!m_.candidate&&m_.modals.empty()){
    m_.consumed_touch=hold.contact;
    screen->input.capture.reset();screen->input.pressed_id.reset();screen->input.focus_id=hold.focus;
    mark(Invalidation::interaction);
    auto opened=open_screen_context();if(!opened.ok)return opened;
   }
  }
  if(m_.candidate&&now_-m_.candidate->started_at>=config_.limits.request_timeout_ms){effects.emplace_back(Cancel{m_.candidate->key});auto error=sc_error("timeout","Content load timed out");error.retryable=true;fail_candidate(error);}for(auto i=m_.pending.begin();i!=m_.pending.end();){if(i->second.kind!=Pending::Kind::machine&&now_-i->second.started_at>=config_.limits.request_timeout_ms){auto pending=i->second;auto key=pending.key;effects.emplace_back(Cancel{key});i=m_.pending.erase(i);m_.modals.erase(std::remove_if(m_.modals.begin(),m_.modals.end(),[&](const Modal& d){return d.key==key;}),m_.modals.end());auto error=sc_error("timeout","Owned request timed out");error.retryable=true;if(pending.kind==Pending::Kind::dialog)effects.emplace_back(RequestCompleted{key,Result<JsonValue>::failure(error)});for(auto& screen:m_.stack)if(screen.id==pending.owner&&pending.node_id){auto edit=screen.text_edits.find(*pending.node_id);if(edit!=screen.text_edits.end()&&pending.edit_value&&edit->second.draft==*pending.edit_value)edit->second.rejected=error.message;}diag(error);mark(Invalidation::scene);}else ++i;}
  // Timers fire only for the visible screen, oldest due first (ties by key), each at most once per tick; overdue repeats keep their phase and coalesce.
  if(auto top=current(); top&&!m_.shutdown&&!connection_blocked()&&!top->timers.empty()){std::vector<TimerEntry> due;for(const auto& kv:top->timers)if(kv.second.due_ms<=now_)due.push_back(kv.second);std::sort(due.begin(),due.end(),[](const TimerEntry& a,const TimerEntry& b){return a.due_ms!=b.due_ms?a.due_ms<b.due_ms:a.key<b.key;});const auto top_id=top->id;for(const auto& t:due){auto live=current();if(!live||live->id!=top_id)break;auto found=live->timers.find(t.key);if(found==live->timers.end()||found->second.serial!=t.serial)continue;if(t.repeat){found->second.due_ms=t.due_ms+t.delay_ms*((now_-t.due_ms)/t.delay_ms+1);found->second.serial=++m_.timer_serial;}else live->timers.erase(found);mark(Invalidation::scene);auto fired=run_actions(t.then);if(!fired.ok)return fired;}}
  if(m_.toasts.active()&&m_.toasts.update(machine_text("machine_state"),machine_number("timestamp"),now_))mark(Invalidation::interaction);
  // Animation clock (components-v0.1 section 10.1): rebuild the visible frame at most once per frame interval.
  if(auto top=current(); top&&!m_.shutdown&&!connection_blocked()){const double fps=animation_fps(*top,config_.limits);if(fps>0&&(!top->animate_at||now_-*top->animate_at>=frame_interval(fps)))mark(Invalidation::interaction);}}
 else if constexpr(std::is_same_v<E,Shutdown>){if(!m_.shutdown){if(m_.connection_attempt){effects.emplace_back(Cancel{*m_.connection_attempt});m_.connection_attempt.reset();}for(const auto& kv:m_.pending){effects.emplace_back(Cancel{kv.second.key});if(kv.second.kind==Pending::Kind::dialog)effects.emplace_back(RequestCompleted{kv.second.key,Result<JsonValue>::failure(sc_error("canceled","Runtime shut down during dialog"))});}if(m_.candidate){effects.emplace_back(Cancel{m_.candidate->key});fail_candidate(sc_error("canceled","Runtime shut down during navigation"));}for(auto& s:m_.stack)s.lifecycle=ScreenLifecycle::closing;m_.pending.clear();m_.modals.clear();m_.candidate.reset();m_.shutdown=true;}}
 return Result<void>::success();},event.data);}
 Result<void> home_input(const InputEvent& event){
  RenderFrame frame;frame.viewport=config_.viewport;const auto boxes=m_.home.draw(frame);
  auto hit=[&](){for(std::size_t i=0;i<boxes.size();++i){const auto& r=boxes[i];if(event.x>=r.x&&event.x<r.x+r.width&&event.y>=r.y&&event.y<r.y+r.height)return int(i);}return -1;};
  const auto transition = m_.home.input.handle(event, hit(), int(boxes.size()));
  if (transition.moved) mark(Invalidation::interaction);
  if (transition.back) { m_.home.close(); mark(Invalidation::scene); return Result<void>::success(); }
  const int action = transition.action;
  if(action<0)return Result<void>::success();
  if(std::size_t(action)>=m_.home.axes.size()){m_.home.close();mark(Invalidation::scene);return Result<void>::success();}
  if(m_.pending.size()>=(config_.limits.max_pending_effects>4?(config_.limits.max_pending_effects-4)/2:0))return Result<void>::failure(sc_error("limit_exceeded","Pending capacity exceeded"));
  auto key=allocate();if(!key.ok)return Result<void>::failure(key.error);MachineIntent intent;intent.kind=MachineIntent::Kind::home;intent.axes={m_.home.axes[action].second};Pending pending{key.value,Pending::Kind::machine,0,std::string("~home.axis"),now_};pending.machine_intent=intent.kind;m_.pending.emplace(key.value.request_id,std::move(pending));Origin origin;origin.service=Origin::Service::core;origin.session_id=key.value.session_id;if(current())origin.screen_instance_id=current()->id;origin.node_id="~home.axis";effects.emplace_back(MachineRequestEffect{key.value,std::move(intent),std::move(origin),true});m_.home.close();mark(Invalidation::scene);return Result<void>::success();
 }
 bool unlock_pending()const{
  return std::any_of(m_.pending.begin(),m_.pending.end(),[](const auto& entry){
   return entry.second.machine_intent==MachineIntent::Kind::unlock;
  });
 }
 Result<void> alarm_input(const InputEvent& event){
  const auto geometry=alarm_geometry(config_.viewport);
  const auto contains=[&](const Rect& r){return event.x>=r.x&&event.x<r.x+r.width&&event.y>=r.y&&event.y<r.y+r.height;};
  const int hit = contains(geometry.unlock) ? 0 : contains(geometry.home) ? 1 : -1;
  const bool local_setup=!m_.controller_connected&&recovery_local_setup();
  const auto transition = m_.alarm.input.handle(event, hit, m_.controller_connected||local_setup ? 2 : 0);
  if (transition.back) m_.alarm.cancel_confirmation();
  if (transition.moved || transition.back) mark(Invalidation::interaction);
  const int action = transition.action;
  if(action<0)return Result<void>::success();
  if(!m_.controller_connected&&action==0){if(local_setup)effects.emplace_back(SettingWrite{"pi_recovery.setup",true});return Result<void>::success();}
  // Home and Unlock share one unlock operation, even though their next screens differ.
  if(m_.controller_connected&&unlock_pending())return Result<void>::success();
  if(action==1&&m_.controller_connected){
   if(m_.alarm.home.waiting())return Result<void>::success();
   if(!m_.alarm.home.confirm(now_)){
    m_.alarm.confirming=false;
    mark(Invalidation::interaction);
    return Result<void>::success();
   }
  }
  if(action==0)m_.alarm.home.cancel();
  const std::string alarm_node=action==0?"~alarm.unlock":m_.controller_connected?"~alarm.home_unlock":"~alarm.reconnect";
  for(const auto& entry:m_.pending)if(entry.second.kind==Pending::Kind::machine&&entry.second.node_id==alarm_node)return Result<void>::success();
  if(action==0&&(!m_.alarm.confirming||now_>m_.alarm.confirm_until)){m_.alarm.confirming=true;m_.alarm.confirm_until=now_+8000;mark(Invalidation::interaction);return Result<void>::success();}
  m_.alarm.confirming=false;mark(Invalidation::interaction);
  if(m_.pending.size()>=(config_.limits.max_pending_effects>4?(config_.limits.max_pending_effects-4)/2:0))return Result<void>::failure(sc_error("limit_exceeded","Pending capacity exceeded"));
  auto key=allocate();if(!key.ok)return Result<void>::failure(key.error);
  if(action==1&&m_.controller_connected)m_.alarm.home.submitted(now_,std::uint64_t(machine_number("timestamp")));
  MachineIntent intent;intent.kind=m_.controller_connected?MachineIntent::Kind::unlock:MachineIntent::Kind::connect;
  Pending pending{key.value,Pending::Kind::machine,0,alarm_node,now_};pending.machine_intent=intent.kind;
  pending.controller_epoch=m_.connection_epoch;
  m_.pending.emplace(key.value.request_id,std::move(pending));
  Origin origin;origin.service=Origin::Service::core;origin.session_id=key.value.session_id;
  if(current())origin.screen_instance_id=current()->id;
  origin.node_id=action==0?"~alarm.unlock":m_.controller_connected?"~alarm.home":"~alarm.reconnect";
  effects.emplace_back(MachineRequestEffect{key.value,std::move(intent),std::move(origin),true});
  return Result<void>::success();
 }
 /** Fields of the machine snapshot the toasts follow. */
 const JsonValue* machine_field(const char* name)const{auto* o=std::get_if<Object>(&m_.machine->data);if(!o)return nullptr;auto i=o->find(name);return i==o->end()?nullptr:&i->second;}
 std::string machine_text(const char* name)const{auto* v=machine_field(name);auto* t=v?std::get_if<std::string>(&v->data):nullptr;return t?*t:std::string();}
 double machine_number(const char* name)const{auto* v=machine_field(name);auto* n=v?std::get_if<double>(&v->data):nullptr;return n?*n:0;}
 void settle_triggers(){auto s=current();if(!s||m_.shutdown||connection_blocked()||!watches_changes(*s))return;auto error=settle_change_triggers(*s,config_,[&]{return BindingSnapshot{s->state,m_.session,*m_.machine,config_.capabilities,BindingClock{double(now_),double(now_)/1000,double(m_.revision)},*m_.settings,*m_.network,*m_.live,s->parameters,s->page};},[&](Action::Scope scope,const std::string& key,const JsonValue& value){return state_write(scope,key,value);},[&]{return ++actions_<=config_.limits.max_actions_per_dispatch;});if(error)diag(std::move(*error));}
 /** Resolves the screen's theme once; a theme or package change resets it (ThemeChanged, adoption). */
 void resolve_screen_theme(ScreenSession& s){
  if(!s.resolved_theme)s.resolved_theme=resolved_theme_of(config_,s,m_.resolved_themes);
 }
 /** Produces the next frame of the visible screen, from its retained scene when that is still valid. */
 Result<void> render_screen(ScreenSession& s){
  DispatchProfile render_profile(true);
  if(s.path=="shared/machine-v1/probing/history.yaml"&&!s.authored&&
      (s.probe_live_revision!=m_.machine_revision||s.probe_draft_revision!=s.state_revision)){
   auto data=probe_records::page(m_.probe_history.get(),s.state,m_.probe_archive.get());
   auto updated=set_state(s.state,s.state_revision,"records",std::move(data),config_.limits);
   if(!updated.ok)return updated;
   s.probe_live_revision=m_.machine_revision;s.probe_draft_revision=s.state_revision;
   s.cache.invalidate({"screen.records"});
  }else if(s.path.find("shared/machine-v1/probing/")==0 && !s.authored &&
     (s.probe_draft_revision!=m_.session_revision||
      (s.path=="shared/machine-v1/probing/review.yaml"&&s.probe_live_revision!=m_.probe_geometry_revision))){
   const auto* spec=probe::find(string(field(m_.session,"probe_routine")));
   if(spec){
    const std::string path="shared/machine-v1/probing/"+std::string(spec->key);
    if(s.path==path+".yaml"||s.path==path+"_geometry.yaml"||s.path=="shared/machine-v1/probing/review.yaml"){
     const bool live=s.path=="shared/machine-v1/probing/review.yaml"&&m_.probing&&m_.probing->routine==spec->key;
     if(live&&s.probe_view&&s.probe_view->revision==m_.probe_material_revision&&
        s.probe_draft_revision==m_.session_revision&&s.probe_view_state==s.state_revision&&
        s.state_revision<9007199254740991ULL&&probe_preview::update_travel(s.state,*s.probe_view,*m_.probing)){
      ++s.state_revision;
     }else{
      probe_preview::View view;
      auto preview=live?probe_preview::observed(*spec,m_.session,*m_.probing,&view):probe_preview::nominal(*spec,m_.session);
      auto updated=set_state(s.state,s.state_revision,"preview",std::move(preview),config_.limits);
      if(!updated.ok)return updated;
      view.revision=m_.probe_material_revision;
      s.probe_view=view.scale>0?std::make_shared<const probe_preview::View>(view):nullptr;
     }
     s.probe_live_revision=m_.probe_geometry_revision;
     if(s.path=="shared/machine-v1/probing/review.yaml"&&s.probe_draft_revision!=m_.session_revision){
      auto summary=set_state(s.state,s.state_revision,"probe_summary",probe_review::summary(*spec,m_.session),config_.limits);
      if(!summary.ok)return summary;
      s.cache.invalidate({"screen.probe_summary"});
     }
     s.probe_view_state=s.state_revision;
     s.cache.invalidate({"screen.preview"});
     s.probe_draft_revision=m_.session_revision;
    }
   }
  }
  m_.revision++;
  std::set<std::string> busy;
  for(const auto& kv:m_.pending)if(kv.second.owner==s.id&&kv.second.node_id)busy.insert(*kv.second.node_id);
  s.cache.invalidate({"time"});
  render_profile.mark("render_config");
  resolve_screen_theme(s);
  render_profile.mark("render_theme");
  const SceneEnvironment environment{config_,m_.revision,m_.generation,double(now_),m_.session_id,m_.session_revision,m_.machine_revision,m_.host_revision,busy,
   [&]{return BindingSnapshot{s.state,m_.session,*m_.machine,config_.capabilities,BindingClock{double(now_),double(now_)/1000,double(m_.revision)},*m_.settings,*m_.network,*m_.live,s.parameters,s.page};},text_memo_,prelaid_};
  auto scene=produce_scene(s,environment,invalidation);
  render_profile.mark("render_scene");
  if(!scene.ok)return Result<void>::failure(scene.error);
  if(s.frame&&press_target_changed(s.input,*s.frame,scene.value.frame)){
   m_.context_hold.reset();
   s.input.capture.reset();s.input.pressed_id.reset();
   scene=produce_scene(s,environment,Invalidation::scene);
   if(!scene.ok)return Result<void>::failure(scene.error);
  }
  s.reveal_id.reset();s.follow_scroll=false;commit_scene(s,scene.value);
  if(animation_fps(s,config_.limits)>0)s.animate_at=now_;
  render_profile.mark("render_order");
  if(m_.home.select){RenderFrame shown=*s.frame;shown.nodes.clear();m_.home.draw(shown);effects.emplace_back(Render{std::move(shown)});}
  else if(m_.alarm.active){RenderFrame shown=*s.frame;shown.nodes.clear();append_alarm_overlay(shown,m_.alarm.reason,m_.alarm.confirming,m_.controller_connected,m_.alarm.input.focus,m_.alarm.home.confirming(),unlock_pending(),recovery_local_setup(),recovery_setup_error());effects.emplace_back(Render{std::move(shown)});}
  else if(m_.toasts.active()||!m_.toast_ink.empty()){
   RenderFrame shown=*s.frame;
   m_.toasts.append(shown,now_,m_.toast_ink,config_.limits.max_dirty_regions);
   effects.emplace_back(Render{std::move(shown)});
  }else effects.emplace_back(Render{s.frame});
  for(auto& e:scene.value.diagnostics)effects.emplace_back(Diagnostic{std::move(e)});
  render_profile.mark("render_effect");
  return Result<void>::success();
 }
 Result<void> render(){
  sync_connection_recovery();
  auto* s=m_.connection_recovery?&*m_.connection_recovery:current();
  const bool needs_frame=invalidation!=Invalidation::none&&!m_.shutdown;
  if(needs_frame&&m_.revision>=9007199254740991ULL)return Result<void>::failure(sc_error("request_exhausted","Frame revision exhausted"));
  if(needs_frame&&!s){RenderFrame empty;empty.revision=++m_.revision;empty.viewport=config_.viewport;empty.theme_tokens=std::make_shared<const ThemeTokens>(config_.theme);empty.dirty_regions.push_back({0,0,config_.viewport.width,config_.viewport.height});if(m_.home.select)m_.home.draw(empty);else if(m_.alarm.active)append_alarm_overlay(empty,m_.alarm.reason,m_.alarm.confirming,m_.controller_connected,m_.alarm.input.focus,m_.alarm.home.confirming(),unlock_pending(),recovery_local_setup(),recovery_setup_error());effects.emplace_back(Render{std::move(empty)});}
  if(needs_frame&&s){
   m_.probe_paint_due.reset();
   if(m_.probing&&s->path=="shared/machine-v1/probing/review.yaml")m_.probe_painted_at=now_;
   return render_screen(*s);
  }
  return Result<void>::success();
 }
};
class PortableRuntime final:public Runtime {
 RuntimeConfig config_;Model model_;bool disposed_=false,dispatching_=false;
 // Memo of decoded screens: outside Model on purpose, it is a pure cache and must survive a rolled-back transaction.
 DefinitionCache definitions_;
 // Memo of text measurements: likewise outside Model, an answer stays true when a transaction is rolled back.
 TextMeasureMemo text_memo_;
 // Scenes of screens not shown yet: likewise outside Model. An entry is adopted only after every input is compared again (scene_cache.hpp).
 PrelaidScenes prelaid_scenes_;
public:
 explicit PortableRuntime(const RuntimeConfig& config):config_(config),definitions_(config.definition_cache){model_.session_id=config.initial_session_id;}
 // Idle-time screen preparation (ScreenPreparation); see native/core/README.md.
 std::vector<ContentPath> reachable_screens()const override{if(disposed_||model_.stack.empty())return {};return reachable_targets(*model_.stack.back().definition);}
 std::vector<ContentPath> reachable_screens_of_cached(const ContentPath& path)const override{if(disposed_||!model_.interface_id)return {};auto cached=definitions_.peek(*model_.interface_id,path);return cached?reachable_targets(*cached):std::vector<ContentPath>{};}
 bool is_screen_cached(const ContentPath& path)const override{return !disposed_&&model_.interface_id&&definitions_.peek(*model_.interface_id,path);}
 Result<void> prepare_screen(const ContentPath& path,const Bytes& bytes)override{if(disposed_||dispatching_||!model_.interface_id)return Result<void>::failure(sc_error("disposed","Runtime cannot prepare screens now"));auto normalised=normalize_content_path(path);if(!normalised.ok)return Result<void>::failure(normalised.error);auto loaded=load_screen(&definitions_,*model_.interface_id,normalised.value,bytes,config_.limits,config_.registry,nullptr,config_.prune_unreachable_variants?&config_.viewport:nullptr);return loaded.ok?Result<void>::success():Result<void>::failure(loaded.error);}
 Result<void> prepare_scene(const ContentPath& path)override{
  if(disposed_||dispatching_||!model_.interface_id)return Result<void>::failure(sc_error("disposed","Runtime cannot prepare scenes now"));
  auto normalised=normalize_content_path(path);if(!normalised.ok)return Result<void>::failure(normalised.error);
  auto definition=definitions_.peek(*model_.interface_id,normalised.value);
  if(!definition)return Result<void>::failure(sc_error("not_cached","Screen is not decoded"));
  // The path-only scene cache cannot distinguish instances with different arguments.
  if(!definition->parameters.empty()||definition->extensions.count(kScreenRouteAlias))return Result<void>::success();
  // The instance a navigation would create, before its enter actions ran; adoption verifies that they changed nothing the layout reads.
  ScreenSession fresh;fresh.path=normalised.value;fresh.interface_id=*model_.interface_id;fresh.definition=definition;fresh.state=definition->state_defaults;fresh.input.focus_id=definition->initial_focus;fresh.lifecycle=ScreenLifecycle::visible;
  fresh.resolved_theme=resolved_theme_of(config_,fresh,model_.resolved_themes);
  const std::set<std::string> busy;const double now=double(model_.last_time);
  const SceneEnvironment environment{config_,model_.revision,model_.generation,now,model_.session_id,model_.session_revision,model_.machine_revision,model_.host_revision,busy,
   [&]{return BindingSnapshot{fresh.state,model_.session,*model_.machine,config_.capabilities,BindingClock{now,now/1000,double(model_.revision)},*model_.settings,*model_.network,*model_.live};},&text_memo_,&prelaid_scenes_};
  prelaid_scenes_.prepare(fresh,environment);
  return Result<void>::success();
 }
 DefinitionCacheStats definition_cache_stats()const override{return definitions_.stats();}
 RuntimeSnapshot get_snapshot()const override{RuntimeSnapshot s;s.session_id=model_.session_id;s.revision=model_.revision;s.interface_id=model_.interface_id;s.stack_depth=model_.stack.size();s.shutdown=model_.shutdown;s.pending_count=model_.pending.size()+(model_.candidate?1:0);s.last_error=model_.last_error;if(model_.alarm.confirming)s.next_deadline_ms=model_.alarm.confirm_until;if(!model_.stack.empty()){const auto& top=model_.stack.back();if(!model_.shutdown&&!model_.connection_recovery){if(model_.context_hold)s.next_deadline_ms=model_.context_hold->due;if(auto due=model_.probe_paint_due)s.next_deadline_ms=std::min(s.next_deadline_ms.value_or(*due),*due);if(auto due=model_.toasts.deadline(model_.last_time))s.next_deadline_ms=std::min(s.next_deadline_ms.value_or(*due),*due);for(const auto& t:top.timers)s.next_deadline_ms=s.next_deadline_ms?std::min(*s.next_deadline_ms,t.second.due_ms):t.second.due_ms;const double fps=animation_fps(top,config_.limits);if(fps>0){const std::uint64_t next=top.animate_at?*top.animate_at+frame_interval(fps):model_.last_time;s.next_deadline_ms=s.next_deadline_ms?std::min(*s.next_deadline_ms,next):next;}}s.screen_id=model_.connection_recovery?connection_recovery_id:top.definition->id;s.screen_path=top.path;if(!top.content_sha256.empty())s.screen_source_sha256=top.content_sha256;s.screen_instance_id=top.id;s.focus_id=top.input.focus_id;s.lifecycle=top.lifecycle;}else s.lifecycle=model_.candidate?ScreenLifecycle::loading:ScreenLifecycle::created;if(disposed_)s.lifecycle=ScreenLifecycle::disposed;return s;}
 void dispose()override{if(dispatching_)return;disposed_=true;model_.stack.clear();model_.connection_recovery.reset();model_.connection_attempt.reset();model_.pending.clear();model_.modals.clear();model_.plugin_state.clear();model_.plugin_state_revisions.clear();model_.candidate.reset();text_memo_.clear();prelaid_scenes_.clear();}
 Result<std::vector<CoreEffect>> dispatch(const CoreEvent& event)override{using Output=Result<std::vector<CoreEffect>>;if(disposed_)return Output::failure(sc_error("disposed","Runtime disposed"));if(dispatching_)return Output::failure(sc_error("reentrant_dispatch","Runtime dispatch is serial"));if(!valid_time(event.now_ms)||event.now_ms<model_.last_time)return Output::failure(sc_error("invalid_time","Core clock regressed"));if(model_.shutdown&&!std::holds_alternative<Shutdown>(event.data))return Output::failure(sc_error("shutdown","Runtime shutting down"));bool valid=true;std::visit([&](const auto& e){using E=std::decay_t<decltype(e)>;if constexpr(std::is_same_v<E,ContentLoaded>||std::is_same_v<E,ScreenReady>||std::is_same_v<E,ThemeReady>||std::is_same_v<E,ContentFailed>||std::is_same_v<E,CoreMachineCompleted>||std::is_same_v<E,CoreScreenEditCompleted>||std::is_same_v<E,PluginFinished>||std::is_same_v<E,CorePluginAction>||std::is_same_v<E,CorePluginStateRequest>||std::is_same_v<E,SoundCompleted>||std::is_same_v<E,DialogResult>||std::is_same_v<E,DialogFailed>)valid=valid_key(e.key);if constexpr(std::is_same_v<E,CoreNavigate>||std::is_same_v<E,PluginScene>)if(e.key)valid=valid_key(*e.key);if constexpr(std::is_same_v<E,CoreInput>)valid=valid_time(e.event.timestamp)&&e.event.timestamp<=event.now_ms&&std::isfinite(e.event.x)&&std::isfinite(e.event.y)&&std::isfinite(e.event.delta)&&std::isfinite(e.event.dx)&&std::isfinite(e.event.dy)&&std::abs(e.event.x)<=16777216&&std::abs(e.event.y)<=16777216&&std::abs(e.event.delta)<=16777216&&std::abs(e.event.dx)<=16777216&&std::abs(e.event.dy)<=16777216&&std::size_t(e.event.kind)<=std::size_t(InputEvent::Kind::focus_move)&&(e.event.kind!=InputEvent::Kind::focus_move||std::size_t(e.event.direction)<=std::size_t(InputEvent::Direction::right))&&std::size_t(e.event.source)<=std::size_t(InputEvent::Source::platform)&&std::size_t(e.event.edit_mode)<=std::size_t(InputEvent::EditMode::replace)&&e.event.text.size()<=config_.limits.max_string_bytes&&valid_utf8(e.event.text)&&e.event.node_id.size()<=config_.limits.max_string_bytes&&valid_utf8(e.event.node_id)&&e.event.item_key.size()<=config_.limits.max_string_bytes&&valid_utf8(e.event.item_key)&&e.event.key.size()<=config_.limits.max_string_bytes&&valid_utf8(e.event.key)&&e.event.modifiers.size()<=8&&std::all_of(e.event.modifiers.begin(),e.event.modifiers.end(),[](const std::string& m){return m=="shift"||m=="control"||m=="alt"||m=="meta";})&&((e.event.kind!=InputEvent::Kind::focus&&e.event.kind!=InputEvent::Kind::scroll&&e.event.kind!=InputEvent::Kind::select_item)||!e.event.node_id.empty())&&(e.event.kind!=InputEvent::Kind::select_item||!e.event.item_key.empty());},event.data);if(!valid)return Output::failure(sc_error("invalid_content","Invalid event envelope"));if(std::holds_alternative<Tick>(event.data)&&idle_tick(model_,config_)){model_.last_time=event.now_ms;return Output::success({});}dispatching_=true;struct Guard{bool& flag;~Guard(){flag=false;}}guard{dispatching_};DispatchProfile profile(std::holds_alternative<CoreInput>(event.data)||std::holds_alternative<ContentLoaded>(event.data)||std::holds_alternative<ScreenReady>(event.data));Model next=model_;profile.mark(0u);
 // Only configuration events can mutate configuration. Keep other transactions
 // on a const reference so ordinary input does not clone the complete theme.
 std::optional<RuntimeConfig> staged_config;
 if(std::holds_alternative<ViewportChanged>(event.data)||std::holds_alternative<ThemeChanged>(event.data)||std::holds_alternative<ControlsChanged>(event.data)||std::holds_alternative<InputAvailabilityChanged>(event.data))staged_config=config_;
 // Prelaid scenes only free memory here: a changed viewport, theme, controls or font generation already makes them mismatch.
 if(staged_config||std::holds_alternative<MeasurementsChanged>(event.data))prelaid_scenes_.clear();
 const RuntimeConfig& config=staged_config?*staged_config:config_;
 profile.mark(1);next.last_time=event.now_ms;Transaction transaction(next,config,staged_config?&*staged_config:nullptr,event.now_ms,&definitions_,&profile,&text_memo_,&prelaid_scenes_);auto candidate_failure=[&](const ScError& error)->std::optional<Output>{const RequestKey* loaded=nullptr;if(auto c=std::get_if<ContentLoaded>(&event.data))loaded=&c->key;else if(auto s=std::get_if<ScreenReady>(&event.data))loaded=&s->key;else if(auto th=std::get_if<ThemeReady>(&event.data))loaded=&th->key;if(!loaded||!model_.candidate||!(model_.candidate->key==*loaded))return {};std::vector<CoreEffect> effects;if(model_.candidate->completion_key)effects.emplace_back(RequestCompleted{*model_.candidate->completion_key,Result<JsonValue>::failure(error)});if(effects.size()<config_.limits.max_pending_effects)effects.emplace_back(Diagnostic{error});model_.candidate.reset();model_.last_time=event.now_ms;model_.last_error=error;return Output::success(std::move(effects));};auto r=transaction.handle(event);profile.mark(2);if(!r.ok){auto failed=candidate_failure(r.error);return failed?std::move(*failed):Output::failure(r.error);}transaction.settle_triggers();profile.mark(3);r=transaction.render();profile.mark(4);if(!r.ok){auto failed=candidate_failure(r.error);return failed?std::move(*failed):Output::failure(r.error);}if(transaction.effects.size()>config.limits.max_pending_effects)return Output::failure(sc_error("limit_exceeded","Dispatch effect capacity exceeded"));model_=std::move(next);if(staged_config)config_=std::move(*staged_config);profile.mark(5);return Output::success(std::move(transaction.effects));}
};
}
}
namespace smoothie_control {
Result<std::unique_ptr<Runtime>> create_runtime(const RuntimeConfig& config){using Output=Result<std::unique_ptr<Runtime>>;auto limits=detail::validate_limits(config.limits);if(!limits.ok)return Output::failure(limits.error);auto viewport=detail::validate_viewport(config.viewport);if(!viewport.ok)return Output::failure(viewport.error);auto bounded=detail::preflight_theme(config.theme,config.limits);if(!bounded.ok)return Output::failure(bounded.error);if(config.capabilities.size()>config.limits.max_mapping_properties)return Output::failure(sc_error("limit_exceeded","Capability mapping too large"));std::size_t capability_bytes=2;if(config.limits.max_document_bytes<capability_bytes)return Output::failure(sc_error("limit_exceeded","Capability budget too small"));for(const auto& entry:config.capabilities)if(entry.first.empty()||entry.first.size()>config.limits.max_string_bytes||!detail::valid_utf8(entry.first))return Output::failure(sc_error("invalid_config","Invalid capability name"));else{if(entry.first=="__proto__"||entry.first=="prototype"||entry.first=="constructor")return Output::failure(sc_error("invalid_content","Reserved capability name"));if(entry.first.size()+10>config.limits.max_document_bytes-capability_bytes)return Output::failure(sc_error("limit_exceeded","Capability aggregate exceeds budget"));capability_bytes+=entry.first.size()+10;}auto theme=detail::validate_theme(detail::theme_json(config.theme),config.limits);if(!theme.ok)return Output::failure(theme.error);if(!config.measurement_port||!config.initial_session_id)return Output::failure(sc_error("invalid_config","Missing measurement port or session"));return Output::success(std::make_unique<detail::PortableRuntime>(config));}
}
