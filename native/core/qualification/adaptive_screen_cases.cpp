#include "internal.hpp"
#include "components.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace smoothie_control;
using namespace smoothie_control::detail;
namespace {
template<class T>T required(Result<T> value){if(!value.ok)throw std::runtime_error(value.error.code+": "+value.error.message);return std::move(value.value);}
ScreenFileCandidate sized_file(const char* path,std::uint64_t width,std::uint64_t height,bool round=false){ScreenFileCandidate file;file.path=path;file.shape=round?Viewport::Shape::round:Viewport::Shape::rect;file.width=width;file.height=height;return file;}
ScreenFileCandidate fallback_file(const char* path){ScreenFileCandidate file;file.path=path;file.fallback=true;return file;}
}
// Adaptive behaviour now comes from one flat file per size (per-size-screens-v0.1). This suite keeps the intent of the retired in-document variants checks: dynamic keys and binding reuse still evaluate, and a screen adapts to the viewport through file selection at load plus flex reflow, never by swapping files afterwards.
int run_adaptive_screen_cases(const std::string& root){
 int checks=0,failures=0;auto check=[&](bool ok,const char* name){++checks;if(!ok){++failures;std::cerr<<"FAIL adaptive "<<name<<'\n';}};
 auto decode=[](const std::string& text){return decode_screen_value(required(parse_json_text(text)),Limits{});};
 check(!decode(R"JSON({"schema_version":"0.1","id":"retired","root":{"id":"root","kind":"container"},"variants":[{"root":{"id":"root","kind":"container"}}]})JSON").ok,"screen variants rejected as unknown field");
 RuntimeConfig config;config.viewport.width=320;config.viewport.height=240;BindingSnapshot snapshot;
 snapshot.screen={{"key","job.pause"},{"map",Object{{"job.pause",true},{"job.resume",false}}}};
 auto lookup=evaluate_binding(required(parse_binding("at(screen.map, screen.key)",config.limits)),snapshot,config.limits);check(lookup.known&&lookup.value==JsonValue(true),"dynamic dotted key");
 lookup=evaluate_binding(required(parse_binding("at(screen.map, 'job.resume')",config.limits)),snapshot,config.limits);check(lookup.known&&lookup.value==JsonValue(false),"false mapping value");
 lookup=evaluate_binding(required(parse_binding("at(screen.map, 'missing')",config.limits)),snapshot,config.limits);check(!lookup.known,"missing mapping unknown");
 BindingCache cache;
 check(cache.evaluate("value","10",snapshot,config.limits).value==JsonValue(10)&&cache.evaluate("value","20",snapshot,config.limits).value==JsonValue(20),"reused binding expression");
 struct Port:MeasurementPort{Result<TextMetrics> measure_text(const TextMeasureRequest& r)override{return Result<TextMetrics>::success({double(r.text.size()*8),16,12});}Result<AssetMetrics> measure_asset(const AssetReference&)override{return Result<AssetMetrics>::success({32,32});}} port;
 std::ifstream theme_file(root+"/themes/light.yaml");std::string theme_text{std::istreambuf_iterator<char>(theme_file),{}};config.theme=required(decode_theme(Bytes(theme_text.begin(),theme_text.end()),config.limits));config.measurement_port=&port;
 config.viewport.width=480;config.viewport.height=320;auto runtime=required(create_runtime(config));std::uint64_t now=0;
 auto send=[&](auto event){return required(runtime->dispatch(CoreEvent{++now,std::move(event)}));};
 auto read_of=[](const std::vector<CoreEffect>& values){ReadContent read;bool found=false;for(const auto& effect:values)if(auto item=std::get_if<ReadContent>(&effect)){read=*item;found=true;}return std::make_pair(found,read);};
 const std::vector<ScreenFileSet> screens{{"home.yaml",{fallback_file("home.yaml")}},{"machine.yaml",{sized_file("machine.rect-320x240.yaml",320,240),sized_file("machine.rect-480x320.yaml",480,320),sized_file("machine.round-240.yaml",240,240,true)}}};
 const auto picture=[](const char* id,const char* text){return std::string(R"JSON({"schema_version":"0.1","id":")JSON")+id+R"JSON(","root":{"id":"root","kind":"container","children":[{"id":"value","kind":"text","text":")JSON"+text+R"JSON("}]}})JSON";};
 auto rendered_root=[](const std::vector<CoreEffect>& values)->std::optional<RenderFrame>{for(const auto& effect:values)if(auto render=std::get_if<Render>(&effect))return render->frame;return std::nullopt;};
 auto [start_read,start]=read_of(send(CoreStart{"adaptive","machine.yaml",screens}));
 check(start_read&&start.path=="machine.rect-480x320.yaml","start reads the selected concrete file");
 const std::string wide=picture("machine","wide");
 auto frame=rendered_root(send(ContentLoaded{start.key,start.path,Bytes(wide.begin(),wide.end())}));
 check(frame.has_value()&&runtime->get_snapshot().stack_depth==1,"selected file renders as the screen");
 const auto instance=runtime->get_snapshot().screen_instance_id;
 Viewport small=config.viewport;small.width=320;small.height=240;auto after_resize=send(ViewportChanged{small});
 check(!read_of(after_resize).first&&runtime->get_snapshot().screen_instance_id==instance,"viewport change reflows without swapping files");
 auto [home_read,home]=read_of(send(CoreNavigate{"home.yaml"}));
 check(home_read&&home.path=="home.yaml","target without screens entry resolves to itself");
 const std::string home_text=picture("home","home");send(ContentLoaded{home.key,home.path,Bytes(home_text.begin(),home_text.end())});
 auto [again_read,again]=read_of(send(CoreNavigate{"machine.yaml"}));
 check(again_read&&again.path=="machine.rect-320x240.yaml","navigation re-selects with the current viewport");
 const std::string narrow=picture("machine","narrow");send(ContentLoaded{again.key,again.path,Bytes(narrow.begin(),narrow.end())});
 Viewport round=small;round.shape=Viewport::Shape::round;round.width=240;round.height=240;send(ViewportChanged{round});
 auto [round_read,round_file]=read_of(send(CoreNavigate{"machine.yaml"}));
 check(round_read&&round_file.path=="machine.round-240.yaml","round viewport selects the round file");
 const std::vector<ScreenFileSet> rect_only{{"only.yaml",{sized_file("only.rect-320x240.yaml",320,240)}}};
 auto narrowed=required(create_runtime(config));auto start_only=narrowed->dispatch(CoreEvent{1,CoreStart{"adaptive","only.yaml",rect_only}});
 check(start_only.ok&&read_of(start_only.value).first,"rect screen starts on a rect viewport");
 Viewport round_view=config.viewport;round_view.shape=Viewport::Shape::round;round_view.width=240;round_view.height=240;RuntimeConfig round_config=config;round_config.viewport=round_view;
 auto round_runtime=required(create_runtime(round_config));auto missing=round_runtime->dispatch(CoreEvent{1,CoreStart{"adaptive","only.yaml",rect_only}});
 check(!missing.ok&&missing.error.code=="missing_file","shape without a file or fallback is missing_file");
 // A claimed sized candidate is never a navigation target: invalid_content and no read is emitted (spec section 2).
 auto direct=required(create_runtime(config));const std::vector<ScreenFileSet> two_sizes{{"machine.yaml",{sized_file("machine.rect-480x320.yaml",480,320),sized_file("machine.rect-320x240.yaml",320,240)}}};
 auto direct_start=direct->dispatch(CoreEvent{1,CoreStart{"adaptive","machine.yaml",two_sizes}});
 check(direct_start.ok&&read_of(direct_start.value).first,"two-size screen starts");
 if(direct_start.ok){const auto [started_read,started]=read_of(direct_start.value);const std::string text=picture("machine","wide");direct->dispatch(CoreEvent{2,ContentLoaded{started.key,started.path,Bytes(text.begin(),text.end())}});
  auto refused=direct->dispatch(CoreEvent{3,CoreNavigate{"machine.rect-320x240.yaml"}});
  check(!refused.ok&&refused.error.code=="invalid_content","navigating to a sized candidate is invalid_content");(void)started_read;}
 std::cout<<"Native adaptive screens: "<<(checks-failures)<<" passed, "<<failures<<" failed\n";return failures;
}
