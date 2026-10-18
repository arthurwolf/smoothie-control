// Allocation and timing evidence for the real native runtime, independent of host CPU speed.
// This executable owns its allocation counter; production allocators remain unchanged.
#include <smoothie_control/core.hpp>
#include "internal.hpp"
#include "scene_cache.hpp"
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <fstream>
#include <new>
using namespace smoothie_control;
namespace { std::atomic<std::size_t> allocations{0}; }
void* operator new(std::size_t size) {
    allocations.fetch_add(1, std::memory_order_relaxed);
    if (auto* value = std::malloc(size ? size : 1)) return value;
    throw std::bad_alloc();
}
void* operator new[](std::size_t size) { return ::operator new(size); }
// std::stable_sort uses nothrow allocation for temporary storage. Keep that
// allocation in the same malloc/free family as this executable's delete hooks.
void* operator new(std::size_t size, const std::nothrow_t&) noexcept {
    allocations.fetch_add(1, std::memory_order_relaxed);
    return std::malloc(size ? size : 1);
}
void* operator new[](std::size_t size, const std::nothrow_t& tag) noexcept { return ::operator new(size, tag); }
void operator delete(void* value, const std::nothrow_t&) noexcept { std::free(value); }
void operator delete[](void* value, const std::nothrow_t&) noexcept { std::free(value); }
void operator delete(void* value) noexcept { std::free(value); }
void operator delete[](void* value) noexcept { std::free(value); }
void operator delete(void* value, std::size_t) noexcept { std::free(value); }
void operator delete[](void* value, std::size_t) noexcept { std::free(value); }
namespace {
struct Port final : MeasurementPort {
    std::size_t text_calls=0;
    Result<TextMetrics> measure_text(const TextMeasureRequest& r) override {
        ++text_calls;
        return Result<TextMetrics>::success({double(r.text.size()*8),16,12});
    }
    Result<AssetMetrics> measure_asset(const AssetReference&) override {
        return Result<AssetMetrics>::success({24,24});
    }
};
}
int main() {
    RenderFrame previous,next;
    previous.viewport.width=next.viewport.width=360;
    previous.viewport.height=next.viewport.height=360;
    RenderNode content,old_hint,new_hint;
    content.id="content";content.bounds={0,0,10,10};
    old_hint.id="~hint.a";old_hint.bounds={20,20,10,10};
    new_hint.id="~hint.b";new_hint.bounds={40,40,10,10};
    previous.nodes={content,old_hint};next.nodes={content,new_hint};
    auto damage=detail::dirty_regions(&previous,next,Limits{});
    if(damage.size()!=2||damage[0].x!=40||damage[1].x!=20) return 4;
    next.nodes={old_hint,content,new_hint};
    damage=detail::dirty_regions(&previous,next,Limits{});
    if(damage.size()!=1||damage.front().width!=360||damage.front().height!=360) return 4;
    {
    ThemeTokens theme;
    theme.id="same-id";theme.extends="base.yaml";theme.colors["accent"]="#ffffff";
    theme.text["body"]={16,500,1.2};theme.spacing["gap"]=4;theme.radii["button"]=3;
    theme.borders["button"]=1;theme.sizing["button"]=40;theme.focus.color="#ffffff";
    theme.components["button"]["body"].background="accent";
    theme.components["button"]["body"].radius=PartLength{true,0,"button"};
    theme.components["button"]["body"].variants["danger"].foreground="error";
    theme.ramps["heat"]={"#000000","#ffffff"};
    auto same_theme=theme;
    const auto theme_before=allocations.load();
    if(!detail::same_theme_tokens(theme,same_theme))return 6;
    const auto theme_allocations=allocations.load()-theme_before;
    std::cout<<"{\"type\":\"result\",\"scenario\":\"unchanged_theme_comparison\",\"allocations\":"<<theme_allocations<<"}\n";
    if(theme_allocations)return 6;
    auto changed_theme_is_detected=[&](auto change){auto changed=theme;change(changed);return !detail::same_theme_tokens(theme,changed)&&detail::theme_json(theme)!=detail::theme_json(changed);};
    if(!changed_theme_is_detected([](auto& t){t.schema_version="0.2";})||
       !changed_theme_is_detected([](auto& t){t.id="other";})||
       !changed_theme_is_detected([](auto& t){t.extends.reset();})||
       !changed_theme_is_detected([](auto& t){t.colors["accent"]="#000000";})||
       !changed_theme_is_detected([](auto& t){t.text["body"].weight=600;})||
       !changed_theme_is_detected([](auto& t){t.spacing["gap"]=8;})||
       !changed_theme_is_detected([](auto& t){t.radii["button"]=6;})||
       !changed_theme_is_detected([](auto& t){t.borders["button"]=2;})||
       !changed_theme_is_detected([](auto& t){t.sizing["button"]=50;})||
       !changed_theme_is_detected([](auto& t){t.focus.width=4;})||
       !changed_theme_is_detected([](auto& t){t.states.busy_label="Working";})||
       !changed_theme_is_detected([](auto& t){t.sound.volume=0.1;})||
       !changed_theme_is_detected([](auto& t){t.components["button"]["body"].radius->token="gap";})||
       !changed_theme_is_detected([](auto& t){t.components["button"]["body"].variants["danger"].foreground="accent";})||
       !changed_theme_is_detected([](auto& t){t.ramps["heat"][0]="#ff0000";}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.text["body"].size=18;}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.text["body"].line_height=1.5;}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.focus.color="#000000";}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.states.disabled_opacity=0.2;}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.states.error_label="Failed";}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.sound.enabled=true;}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.colors.erase("accent");}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.text.erase("body");}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.components.clear();}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.components["button"].erase("body");}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.components["button"]["body"].foreground="accent";}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.components["button"]["body"].border_color="accent";}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.components["button"]["body"].text_role="heading";}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.components["button"]["body"].border_width=PartLength{false,2,""};}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.components["button"]["body"].opacity=0.3;}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.components["button"]["body"].radius=PartLength{false,2,""};}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.components["button"]["body"].variants.clear();}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.components["button"]["body"].variants["danger"].background="error";}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.components["button"]["body"].variants["danger"].border_color="error";}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.components["button"]["body"].variants["danger"].text_role="heading";}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.components["button"]["body"].variants["danger"].border_width=PartLength{true,0,"button"};}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.components["button"]["body"].variants["danger"].radius=PartLength{false,3,""};}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.components["button"]["body"].variants["danger"].opacity=0.4;}))return 6;
    if(!changed_theme_is_detected([](auto& t){t.ramps["heat"].push_back("#ff0000");}))return 6;
    if(!changed_theme_is_detected([](auto& t){std::reverse(t.ramps["heat"].begin(),t.ramps["heat"].end());}))return 6;
    // Inactive PartLength storage is not represented by the canonical encoder.
    same_theme.components["button"]["body"].radius->value=99;
    if(!detail::same_theme_tokens(theme,same_theme)||detail::theme_json(theme)!=detail::theme_json(same_theme))return 6;
    }
    // Descendants must not be allocated only to be discarded before resolution.
    NodeDefinition shell;
    shell.id="root";
    shell.text="A root caption long enough to allocate independently";
    auto shallow_before=allocations.load();
    auto empty_copy=detail::copy_node_without_children(shell);
    auto empty_allocations=allocations.load()-shallow_before;
    shell.children.resize(64);
    for(auto& child:shell.children){child.text="A descendant caption long enough to require allocation";child.children.resize(4);}
    shallow_before=allocations.load();
    auto populated_copy=detail::copy_node_without_children(shell);
    auto populated_allocations=allocations.load()-shallow_before;
    std::cout<<"{\"type\":\"result\",\"scenario\":\"node_shell_ignores_320_descendants\",\"empty_allocations\":"<<empty_allocations<<",\"populated_allocations\":"<<populated_allocations<<"}\n";
    if(populated_allocations!=empty_allocations||!populated_copy.children.empty()||populated_copy.text!=shell.text||shell.children.size()!=64||shell.children.front().children.size()!=4)return 5;
    Port port;
    RuntimeConfig config;
    config.measurement_port=&port;
    std::ifstream theme_file("themes/light.yaml");
    std::string theme_text{std::istreambuf_iterator<char>(theme_file),{}};
    auto theme=decode_theme(Bytes(theme_text.begin(),theme_text.end()),config.limits);
    if (!theme.ok) { std::cerr<<theme.error.code<<": "<<theme.error.message<<"\n"; return 2; }
    config.theme=std::move(theme.value);
    config.viewport.width=360; config.viewport.height=360;
    auto created=create_runtime(config);
    if (!created.ok) { std::cerr<<created.error.code<<": "<<created.error.message<<"\n"; return 2; }
    auto runtime=std::move(created.value);
    auto start=runtime->dispatch(CoreEvent{1,CoreStart{"latency-fixture","main.yaml"}});
    if (!start.ok) return 2;
    const ReadContent* read=nullptr;
    for (const auto& effect:start.value) if (auto* r=std::get_if<ReadContent>(&effect)) read=r;
    if (!read) return 2;
    std::string document=R"({"schema_version":"0.1","id":"latency","root":{"id":"root","kind":"container","children":[)";
    for (unsigned i=0;i<24;++i) {
        if (i) document+=",";
        document+="{\"id\":\"button"+std::to_string(i)+"\",\"kind\":\"button\",\"text\":\"Long button caption for allocation accounting\"}";
    }
    document+="]}}";
    auto loaded=runtime->dispatch(CoreEvent{2,ContentLoaded{read->key,read->path,Bytes(document.begin(),document.end())}});
    if (!loaded.ok) { std::cerr<<loaded.error.code<<": "<<loaded.error.message<<"\n"; return 2; }
    // Transaction copies share authored/derived definitions, while live state
    // remains owned by each transaction. A larger screen must not change this.
    detail::ScreenSession session;
    auto definition=decode_screen(Bytes(document.begin(),document.end()),config.limits);
    if (!definition.ok) return 2;
    session.definition=std::make_shared<const ScreenDefinition>(std::move(definition.value));
    detail::NodeDefinitions definitions;
    definitions.emplace(session.definition->root.id,std::shared_ptr<const NodeDefinition>(session.definition,&session.definition->root));
    for (const auto& child:session.definition->root.children) definitions.emplace(child.id,std::shared_ptr<const NodeDefinition>(session.definition,&child));
    session.definitions=std::make_shared<const detail::NodeDefinitions>(std::move(definitions));
    const auto copy_before=allocations.load();
    for (unsigned i=0;i<100;++i) {
        auto copy=session;
        if(copy.definition!=session.definition||copy.definitions!=session.definitions) return 3;
    }
    const auto copy_count=allocations.load()-copy_before;
    std::cout<<"{\"type\":\"result\",\"scenario\":\"100_screen_definition_copies_24_buttons\",\"allocations\":"<<copy_count<<"}\n";
    if(copy_count) return 3;
    session.state.emplace("counter",1.0);
    auto isolated=session;
    isolated.state["counter"]=2.0;
    if(session.state["counter"]==isolated.state["counter"]) return 3;
    // A scene index must keep the exact authored subtree alive independently
    // of the screen owner; scroll routing reads its original children.
    port.text_calls=0;
    auto scene=detail::build_scene(session,config,detail::BindingSnapshot{},1,1,{});
    if(!scene.ok) return 3;
    std::cout<<"{\"type\":\"result\",\"scenario\":\"identical_text_requests_per_scene\",\"port_calls\":"<<port.text_calls<<"}\n";
    const auto empty_frame_before=allocations.load();
    for(unsigned i=0;i<100;++i){auto copy=session;if(copy.frame)return 8;}
    const auto empty_frame_copy_allocations=allocations.load()-empty_frame_before;
    session.frame=std::make_shared<const RenderFrame>(scene.value.frame);
    const auto frame_before=allocations.load();
    for(unsigned i=0;i<100;++i){
        auto copy=session;
        if(copy.frame!=session.frame||!copy.frame||copy.frame->nodes.size()!=session.frame->nodes.size())return 8;
    }
    const auto frame_copy_allocations=allocations.load()-frame_before;
    std::cout<<"{\"type\":\"result\",\"scenario\":\"100_retained_frame_transaction_copies\",\"allocations\":"<<frame_copy_allocations<<",\"without_frame_allocations\":"<<empty_frame_copy_allocations<<"}\n";
    if(frame_copy_allocations!=empty_frame_copy_allocations)return 8;
    auto root_entry=scene.value.definitions.find("root");
    if(root_entry==scene.value.definitions.end()||root_entry->second.get()!=&session.definition->root||root_entry->second->children.size()!=24) return 3;
    auto child_entry=scene.value.definitions.find("button0");
    if(child_entry==scene.value.definitions.end()||child_entry->second.get()!=&session.definition->root.children.front()) return 3;
    session.definition.reset();
    session.definitions.reset();
    isolated.definition.reset();
    isolated.definitions.reset();
    if(root_entry->second->children.front().id!="button0"||child_entry->second->text->empty()) return 3;
    const auto revision=runtime->get_snapshot().revision;
    const auto before=allocations.load();
    const auto started=std::chrono::steady_clock::now();
    for (std::uint64_t i=0;i<100;++i) {
        auto tick=runtime->dispatch(CoreEvent{3+i,Tick{}});
        if (!tick.ok || !tick.value.empty()) return 3;
    }
    const auto elapsed=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-started).count();
    const auto count=allocations.load()-before;
    if (runtime->get_snapshot().revision!=revision) return 3;
    std::cout<<"{\"type\":\"result\",\"scenario\":\"100_idle_ticks_24_buttons\",\"allocations\":"<<count<<",\"elapsed_us\":"<<elapsed<<"}\n";
    // Retained scene: the same focus moves with the cache on and off. A cached move restamps the retained
    // scene and must not run a single layout pass; the uncached run is the full-rebuild reference.
    // Host numbers only show the ratio; they are not device timings.
    {
        auto focus_moves=[&](bool cache_enabled,std::uint64_t first_time,unsigned count,long long& elapsed_us,detail::SceneStatistics& statistics)->bool{
            detail::scene_cache_enabled=cache_enabled;
            // The first move after toggling the cache is a full pass that establishes (or drops) the retained scene.
            for(unsigned i=0;i<2;++i){InputEvent warmup;warmup.kind=InputEvent::Kind::focus_next;warmup.source=InputEvent::Source::button;warmup.timestamp=first_time+i;if(!runtime->dispatch(CoreEvent{first_time+i,CoreInput{warmup}}).ok)return false;}
            const auto statistics_before=detail::scene_statistics;
            const auto timer=std::chrono::steady_clock::now();
            for(unsigned i=0;i<count;++i){
                InputEvent event;event.kind=InputEvent::Kind::focus_next;event.source=InputEvent::Source::button;event.timestamp=first_time+2+i;
                auto moved=runtime->dispatch(CoreEvent{first_time+2+i,CoreInput{event}});
                if(!moved.ok||moved.value.empty())return false;
            }
            elapsed_us=std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-timer).count();
            statistics=detail::scene_statistics;
            statistics.geometry_builds-=statistics_before.geometry_builds;
            statistics.restamps-=statistics_before.restamps;
            return true;
        };
        constexpr unsigned moves=200;
        long long cached_us=0,rebuilt_us=0;
        detail::SceneStatistics cached{},rebuilt{};
        const bool cached_ok=focus_moves(true,1000,moves,cached_us,cached);
        const bool rebuilt_ok=focus_moves(false,2000,moves,rebuilt_us,rebuilt);
        detail::scene_cache_enabled=true;
        std::cout<<"{\"type\":\"result\",\"scenario\":\"200_focus_moves_24_buttons\",\"cached_us\":"<<cached_us<<",\"cached_layout_passes\":"<<cached.geometry_builds<<",\"cached_restamps\":"<<cached.restamps
                 <<",\"rebuilt_us\":"<<rebuilt_us<<",\"rebuilt_layout_passes\":"<<rebuilt.geometry_builds<<"}\n";
        if(!cached_ok||!rebuilt_ok||cached.geometry_builds!=0||cached.restamps!=moves||rebuilt.geometry_builds!=moves||rebuilt.restamps!=0)return 9;
    }
    // Idle ticks must advance the monotonic clock even when they avoid copying the screen.
    auto regressed=runtime->dispatch(CoreEvent{101,Tick{}});
    if (regressed.ok || regressed.error.code!="invalid_time") return 3;
    return count==0 ? 0 : 1;
}
