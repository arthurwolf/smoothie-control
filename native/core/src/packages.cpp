#include "internal.hpp"
#include <smoothie_control/interface_settings.hpp>
#include "navigation_graph.hpp"
#include <type_traits>
namespace smoothie_control::detail {
namespace {
bool ends(const std::string& text,const std::string& suffix){return text.size()>=suffix.size()&&text.compare(text.size()-suffix.size(),suffix.size(),suffix)==0;}
bool document(const FileRecord& file){return file.media_type.find("yaml")!=std::string::npos||ends(file.path,".yaml")||ends(file.path,".yml");}
bool interface_metadata(const JsonValue& value,const Bytes& bytes){
 const auto* o=object(value);if(!o||o->size()!=4||bytes.size()>4096)return false;
 const auto id=string(field(*o,"id")),title=string(field(*o,"title")),description=string(field(*o,"description"));
 auto text=[](const std::string& v,size_t limit){return !v.empty()&&v.size()<=limit&&v.find_first_not_of(" \t\n\r")!=std::string::npos&&std::none_of(v.begin(),v.end(),[](unsigned char c){return c<32||c==127;});};
 return string(field(*o,"schema_version"))=="0.1"&&!id.empty()&&id.size()<=48&&id.front()>='a'&&id.front()<='z'&&std::all_of(id.begin(),id.end(),[](char c){return (c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'||c=='_';})&&text(title,80)&&text(description,240);
}
// A candidate needs validated cross-file references, never all screen trees.
// Compact immutable summaries keep transactional copies independent of total
// node count; each complete decoded screen is released after its inspection.
struct ScreenReference {enum class Kind{navigation,asset,plugin};Kind kind;std::string target;};
struct ScreenReferences {bool interface_settings=false,settings_entry=false;std::optional<ContentPath> theme;std::vector<ScreenReference> ordered;};
// Decoded drawing trees are bounded by the content depth/group/repeat limits.
// Admission visits static children even when a repeat count is currently zero.
void collect_draw_references(const JsonValue& value,std::vector<ScreenReference>& references){
 if(auto items=array(value))for(const auto& item:*items)if(auto definition=object(item)){
  const auto kind=string(field(*definition,"kind"));
  if(kind=="image")references.push_back({ScreenReference::Kind::asset,string(field(*definition,"asset"))});
  else if(kind=="group"){if(const auto* children=field(*definition,"draw"))collect_draw_references(*children,references);}
  else if(kind=="repeat"){if(const auto* children=field(*definition,"items"))collect_draw_references(*children,references);}
 }
}
/** Collects every cross-file reference of one screen through the shared walker (navigation_graph.hpp). */
ScreenReferences summarize(const ScreenDefinition& screen){
 ScreenReferences result;result.theme=screen.theme;result.interface_settings=valid_interface_settings(screen);result.settings_entry=valid_interface_route(screen,"settings.yaml");
 ScreenVisitor visitor;
 visitor.on_node=[&](const NodeDefinition& node){
  if(node.asset)result.ordered.push_back({ScreenReference::Kind::asset,*node.asset});
  if(node.draw)collect_draw_references(*node.draw,result.ordered);
 };
 visitor.on_action=[&](const Action& action){
  if(action.kind==Action::Kind::navigate)result.ordered.push_back({ScreenReference::Kind::navigation,action.target});
  if(action.kind==Action::Kind::play_sound&&action.asset)result.ordered.push_back({ScreenReference::Kind::asset,*action.asset});
  if(action.kind==Action::Kind::run_plugin)result.ordered.push_back({ScreenReference::Kind::plugin,action.plugin_id});
 };
 walk_screen(screen,visitor);return result;
}
struct PackageCandidate {RequestKey key;std::string revision;std::optional<std::string> previous_revision;PackageManifest manifest;std::string manifest_digest;std::uint64_t started_at=0;enum class State{staging,validating,ready,activating};State state=State::staging;std::set<std::string> remaining,outstanding;std::map<std::string,ScreenReferences> screens;std::map<std::string,ThemeTokens> themes;bool recovering=false,publication_verified=false;std::optional<ActivationPlan> plan;};
Result<void> references(const PackageCandidate& c,const Limits& limits){
 std::set<std::string> files,plugins;for(const auto& file:c.manifest.files)files.insert(file.path);for(const auto& plugin:c.manifest.plugins)plugins.insert(plugin.id);
 std::set<std::string> refs;
 // Logical screens (per-size-screens-v0.1 section 2): every `screens` logical plus every decoded screen file that no entry claims. Candidate files are never navigation targets; each one must have decoded as a screen.
 std::set<std::string> logicals,claimed;std::map<std::string,const ScreenFileSet*> sets;
 for(const auto& set:c.manifest.screens){logicals.insert(set.logical);sets.emplace(set.logical,&set);for(const auto& candidate:set.files){claimed.insert(candidate.path);if(!c.screens.count(candidate.path)){auto error=sc_error("missing_file","Screen file not validated as screen");error.path=candidate.path;return Result<void>::failure(error);}}}
 for(const auto& item:c.screens)if(!claimed.count(item.first))logicals.insert(item.first);
 auto members=[&](const std::string& logical){std::vector<std::string> out;auto set=sets.find(logical);if(set==sets.end())out.push_back(logical);else for(const auto& candidate:set->second->files)out.push_back(candidate.path);return out;};
 auto every_member=[&](const std::string& logical,bool ScreenReferences::*property){if(!logicals.count(logical))return false;for(const auto& path:members(logical)){auto found=c.screens.find(path);if(found==c.screens.end()||!(found->second.*property))return false;}return true;};
 for(const auto& item:c.screens){const auto& screen=item.second;
  if(screen.theme){if(!c.themes.count(*screen.theme))return Result<void>::failure(sc_error("missing_file","Screen theme not validated"));refs.insert(*screen.theme);}
  for(const auto& reference:screen.ordered){
   if(reference.kind==ScreenReference::Kind::navigation&&!logicals.count(reference.target))return Result<void>::failure(sc_error("missing_file","Navigation target not validated as screen"));
   if(reference.kind==ScreenReference::Kind::plugin){if(!plugins.count(reference.target))return Result<void>::failure(sc_error("invalid_content","Undeclared plugin "+reference.target));}
   else refs.insert(reference.target);
  }
 }
 if(files.count("interface.yaml")){
  if(!every_member("settings.yaml",&ScreenReferences::interface_settings)||!logicals.count(interface_selector_path)||!every_member(c.manifest.entry_screen,&ScreenReferences::settings_entry))return Result<void>::failure(sc_error("interface_settings_missing","Installed interfaces require a visible selector button in every Settings geometry"));
 }
 if(c.manifest.theme&&!c.themes.count(*c.manifest.theme))return Result<void>::failure(sc_error("missing_file","Package theme not validated"));
 if(!logicals.count(c.manifest.entry_screen))return Result<void>::failure(sc_error("invalid_content","Entry was not validated as screen YAML"));
 for(const auto& path:refs)if(!files.count(path)){auto error=sc_error("missing_file","Unlisted referenced content");error.path=path;return Result<void>::failure(error);}
 for(const auto& item:c.themes){std::set<std::string> seen{item.first};auto parent=item.second.extends;while(parent){if(seen.count(*parent)||seen.size()>=limits.max_theme_depth)return Result<void>::failure(sc_error("invalid_theme","Theme cycle/depth exceeded"));seen.insert(*parent);auto next=c.themes.find(*parent);if(next==c.themes.end())return Result<void>::failure(sc_error("missing_file","Theme parent not validated"));parent=next->second.extends;}}
 return Result<void>::success();
}
class Coordinator final:public PackageCoordinator {
 PackageConfig config_;std::optional<PackageCandidate> candidate_;std::optional<ActivationPlan> active_;bool disposed_=false,shutdown_=false,dispatching_=false;std::uint64_t last_time_=0;
public:
 explicit Coordinator(const PackageConfig& c):config_(c){}
 void dispose()override{if(dispatching_)return;disposed_=true;candidate_.reset();}
 Result<std::vector<PackageEffect>> dispatch(const PackageEvent& event)override{using Output=Result<std::vector<PackageEffect>>;if(disposed_)return Output::failure(sc_error("disposed","Package coordinator disposed"));if(shutdown_&&!std::holds_alternative<Shutdown>(event.data))return Output::failure(sc_error("shutdown","Package coordinator shutting down"));if(dispatching_)return Output::failure(sc_error("reentrant_dispatch","Package dispatch is serial"));if(!valid_time(event.now_ms)||event.now_ms<last_time_)return Output::failure(sc_error("invalid_time","Package clock regressed"));bool valid=true;std::visit([&](const auto& e){using E=std::decay_t<decltype(e)>;if constexpr(!std::is_same_v<E,Tick>&&!std::is_same_v<E,Shutdown>)valid=valid_key(e.key);},event.data);if(!valid)return Output::failure(sc_error("invalid_content","Invalid package key"));dispatching_=true;struct Guard{bool& flag;~Guard(){flag=false;}}guard{dispatching_};auto c=candidate_;auto active=active_;bool shutdown=shutdown_;std::vector<PackageEffect> effects;auto fail_candidate=[&](ScError error){if(c)effects.emplace_back(ActivationCompleted{c->key,Result<ActivationPlan>::failure(std::move(error))});c.reset();};
 auto result=std::visit([&](const auto& e)->Result<void>{using E=std::decay_t<decltype(e)>;
 if constexpr(std::is_same_v<E,PackageBegin>||std::is_same_v<E,PackageRecover>){if(c)return Result<void>::failure(sc_error("navigation_busy","Package candidate in progress"));if(e.revision.empty())return Result<void>::failure(sc_error("invalid_content","Empty revision"));auto manifest=decode_manifest(e.manifest_bytes,config_.limits);if(!manifest.ok)return Result<void>::failure(manifest.error);for(const auto& cap:manifest.value.required_capabilities)if(std::find(config_.available_capabilities.begin(),config_.available_capabilities.end(),cap)==config_.available_capabilities.end())return Result<void>::failure(sc_error("unsupported_capability","Unavailable capability "+cap));PackageCandidate next;next.key=e.key;next.revision=e.revision;if constexpr(std::is_same_v<E,PackageBegin>){next.previous_revision=e.previous_revision;if(!next.previous_revision&&active)next.previous_revision=active->revision;}else{if(active)next.previous_revision=active->revision;next.recovering=true;next.publication_verified=e.publication_verified;}next.manifest=std::move(manifest.value);next.manifest_digest=sha256(e.manifest_bytes);next.started_at=event.now_ms;for(const auto& f:next.manifest.files)next.remaining.insert(f.path);c=std::move(next);}
 else if constexpr(std::is_same_v<E,Shutdown>){if(c)fail_candidate(sc_error("shutdown","Activation interrupted by shutdown"));shutdown=true;}
 else if constexpr(std::is_same_v<E,Tick>){if(c&&event.now_ms-c->started_at>=config_.limits.request_timeout_ms){auto error=sc_error("timeout","Package validation/publication timed out");error.retryable=true;fail_candidate(error);}}
 else {if(!c||!(c->key==e.key)){effects.emplace_back(Diagnostic{sc_error("stale_completion","Reply does not match package transaction")});return Result<void>::success();}
 if constexpr(std::is_same_v<E,PackageAbort>)fail_candidate(sc_error("canceled","Package activation canceled"));
 else if constexpr(std::is_same_v<E,InspectionFailed>)fail_candidate(e.error);
 else if constexpr(std::is_same_v<E,PublicationResult>){if(c->state!=PackageCandidate::State::activating||!c->plan)return Result<void>::failure(sc_error("invalid_content","Publication reply before readiness"));if(e.result.ok){active=c->plan;effects.emplace_back(ActivationCompleted{c->key,Result<ActivationPlan>::success(*c->plan)});c.reset();}else fail_candidate(e.result.error);}
 else if constexpr(std::is_same_v<E,FileInspected>){auto file=std::find_if(c->manifest.files.begin(),c->manifest.files.end(),[&](const FileRecord& f){return f.path==e.path;});if(file==c->manifest.files.end()||!c->remaining.count(e.path)||!c->outstanding.count(e.path))fail_candidate(sc_error("integrity_mismatch","Duplicate, unsolicited or conflicting file reply"));else if(e.byte_length!=file->byte_length||e.sha256!=file->sha256)fail_candidate(sc_error("integrity_mismatch","File length/digest mismatch"));else{bool doc=document(*file);if(doc&&(!e.document_bytes||e.document_bytes->size()!=file->byte_length||sha256(*e.document_bytes)!=file->sha256))fail_candidate(sc_error("integrity_mismatch","YAML bytes missing or digest mismatch"));else if(doc&&e.document_bytes){auto parsed=read_restricted_yaml(*e.document_bytes,config_.limits,file->path);if(!parsed.ok)fail_candidate(parsed.error);else if(!object(parsed.value))fail_candidate(sc_error("invalid_content","YAML package document must be screen or theme mapping"));else if(file->path=="interface.yaml") {if(!interface_metadata(parsed.value,*e.document_bytes))fail_candidate(sc_error("interface_metadata_invalid","Invalid interface descriptor"));}
else{bool theme=(c->manifest.theme&&*c->manifest.theme==file->path)||file->media_type=="application/vnd.smoothie-control.theme+yaml"||field(*object(parsed.value),"colors");
// Classification is complete. Release this tree before the typed decoder
// parses again, retaining its required screen provenance independently.
parsed.value=JsonValue{};if(theme){auto t=decode_theme(*e.document_bytes,config_.limits,file->path);if(!t.ok){t.error.path=file->path;fail_candidate(t.error);}else c->themes.emplace(file->path,std::move(t.value));}else{auto screen=decode_screen(*e.document_bytes,config_.limits,file->path,config_.registry);if(!screen.ok)fail_candidate(screen.error);else c->screens.emplace(file->path,summarize(screen.value));}}}if(c){c->remaining.erase(e.path);c->outstanding.erase(e.path);c->state=PackageCandidate::State::validating;}}}
 }return Result<void>::success();},event.data);
 if(!result.ok)return Output::failure(result.error);
 if(c&&c->state!=PackageCandidate::State::activating){if(c->remaining.empty()){auto refs=references(*c,config_.limits);if(!refs.ok)fail_candidate(refs.error);else if(c->recovering&&!c->publication_verified)fail_candidate(sc_error("recovery_unverified","Recovery requires durable publication readback"));else{c->state=PackageCandidate::State::ready;ActivationPlan plan;plan.revision=c->revision;plan.previous_revision=c->previous_revision;plan.package_id=c->manifest.package_id;plan.package_version=c->manifest.package_version;plan.manifest_digest=c->manifest_digest;plan.files=c->manifest.files;c->plan=std::move(plan);if(c->recovering){active=c->plan;effects.emplace_back(ActivationCompleted{c->key,Result<ActivationPlan>::success(*c->plan)});c.reset();}else{c->state=PackageCandidate::State::activating;effects.emplace_back(Publish{c->key,*c->plan});}}}else{std::size_t batch=std::max(std::size_t(1),std::min(std::size_t(32),config_.limits.max_pending_effects));for(const auto& file:c->manifest.files){if(c->outstanding.size()>=batch||effects.size()>=batch)break;if(c->remaining.count(file.path)&&!c->outstanding.count(file.path)){c->outstanding.insert(file.path);effects.emplace_back(InspectFile{c->key,file.path,std::size_t(file.byte_length),document(file)});}}}}
 if(effects.size()>config_.limits.max_pending_effects)return Output::failure(sc_error("limit_exceeded","Package effect capacity exceeded"));
 candidate_=std::move(c);active_=std::move(active);shutdown_=shutdown;last_time_=event.now_ms;return Output::success(std::move(effects));}
};
}
}
namespace smoothie_control {
Result<std::unique_ptr<PackageCoordinator>> create_package_coordinator(const PackageConfig& config){using Output=Result<std::unique_ptr<PackageCoordinator>>;auto limits=detail::validate_limits(config.limits);if(!limits.ok)return Output::failure(limits.error);std::set<std::string> seen;std::size_t bytes=2;if(config.limits.max_document_bytes<2)return Output::failure(sc_error("limit_exceeded","Capability budget too small"));if(config.available_capabilities.size()>config.limits.max_sequence_items)return Output::failure(sc_error("limit_exceeded","Too many capabilities"));for(const auto& capability:config.available_capabilities)if(capability.empty()||capability.size()>config.limits.max_string_bytes||capability.size()+2>config.limits.max_document_bytes-bytes||!seen.insert(capability).second||!detail::valid_utf8(capability))return Output::failure(sc_error("invalid_config","Invalid capability"));else bytes+=capability.size()+2;return Output::success(std::make_unique<detail::Coordinator>(config));}
}
