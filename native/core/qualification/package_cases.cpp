#include "internal.hpp"
#include <fstream>
#include <map>
#include <iostream>
#include <stdexcept>
using namespace smoothie_control;
using namespace smoothie_control::detail;
namespace {
void check(bool condition,const char* message){if(!condition)throw std::runtime_error(message);}
Bytes encode(const std::string& text){return {text.begin(),text.end()};}
template<class T>T require(Result<T> value){if(!value.ok)throw std::runtime_error(value.error.code+": "+value.error.message);return std::move(value.value);}
template<class E>const E* find(const std::vector<PackageEffect>& effects){for(const auto& effect:effects)if(auto p=std::get_if<E>(&effect))return p;return nullptr;}
struct Driver {
 std::unique_ptr<PackageCoordinator> service;std::uint64_t now=0;Bytes manifest,document;FileRecord file;RequestKey key{1,1};
 explicit Driver(const std::string& root){std::ifstream input(root+"/contracts/fixtures/activation-v0.1.json");check(bool(input),"Missing fixture");std::string text{std::istreambuf_iterator<char>(input),{}};auto envelope=require(read_restricted_yaml(encode(text),Limits{}));const auto& values=*object(envelope);manifest=encode(string(field(values,"manifest")));document=encode(string(field(values,"document")));file=require(decode_manifest(manifest,Limits{})).files.at(0);PackageConfig config;config.limits.request_timeout_ms=5;service=require(create_package_coordinator(config));}
 template<class E>std::vector<PackageEffect> send(E event,std::uint64_t elapsed=1){now+=elapsed;return require(service->dispatch(PackageEvent{now,std::move(event)}));}
 std::vector<PackageEffect> begin(const std::string& revision){return send(PackageBegin{key,revision,{},manifest});}
 FileInspected inspected(){return {key,file.path,file.byte_length,file.sha256,document};}
};
}
int run_package_cases(const std::string& root){std::size_t passed=0,failed=0;auto test=[&](const char* name,const std::function<void()>& body){try{body();++passed;}catch(const std::exception& error){++failed;std::cerr<<"FAIL native activation "<<name<<": "<<error.what()<<"\n";}};
 for(const std::string nesting:{"group","repeat"})test(("nested shared image admission through "+nesting).c_str(),[&]{
  Driver driver(root);
  const std::string image=R"({"kind":"image","x":0,"y":0,"width":10,"height":10,"asset":"shared/device-v1/responsive/icon.png"})";
  const std::string drawing=nesting=="group"?"{\"kind\":\"group\",\"draw\":[{\"kind\":\"repeat\",\"count\":0,\"items\":["+image+"]}]}":"{\"kind\":\"repeat\",\"count\":1,\"items\":[{\"kind\":\"group\",\"draw\":["+image+"]}]}";
  driver.document=encode("{\"schema_version\":\"0.1\",\"id\":\"home\",\"root\":{\"kind\":\"canvas\",\"id\":\"drawing\",\"draw\":["+drawing+"]}}");
  driver.file.path="home.yaml";driver.file.byte_length=driver.document.size();driver.file.sha256=sha256(driver.document);
  driver.manifest=encode("{\"schema_version\":\"0.1\",\"package_id\":\"nested.shared\",\"package_version\":\"1\",\"entry_screen\":\"home.yaml\",\"files\":[{\"path\":\"home.yaml\",\"byte_length\":"+std::to_string(driver.file.byte_length)+",\"sha256\":\""+driver.file.sha256+"\",\"media_type\":\"application/yaml\"}]}");
  driver.begin("nested");auto effects=driver.send(driver.inspected());auto terminal=find<ActivationCompleted>(effects);
  check(terminal&&!terminal->result.ok&&terminal->result.error.code=="missing_file"&&terminal->result.error.path=="shared/device-v1/responsive/icon.png","Nested unlisted shared image accepted");
 });
 test("publication completes only after durable reply",[&]{Driver driver(root);auto effects=driver.begin("r1");check(find<InspectFile>(effects),"No inspection");effects=driver.send(driver.inspected());check(find<Publish>(effects)&&!find<ActivationCompleted>(effects),"Readiness prematurely completed");effects=driver.send(PublicationResult{driver.key,Result<void>::success()});auto terminal=find<ActivationCompleted>(effects);check(terminal&&terminal->result.ok&&terminal->result.value.revision=="r1","No durable completion");});
 test("failed replacement retains active revision",[&]{Driver driver(root);driver.begin("r1");driver.send(driver.inspected());driver.send(PublicationResult{driver.key,Result<void>::success()});driver.key.request_id=2;driver.begin("r2");driver.send(driver.inspected());driver.send(PublicationResult{driver.key,Result<void>::failure(sc_error("fixture_storage","Publication failed"))});driver.key.request_id=3;driver.begin("r3");auto effects=driver.send(driver.inspected());auto publish=find<Publish>(effects);check(publish&&publish->plan.previous_revision==std::optional<std::string>("r1"),"Replacement failure lost prior active revision");});
 test("changed document bytes fail integrity",[&]{Driver driver(root);driver.begin("r1");auto event=driver.inspected();event.document_bytes->at(0)^=1;auto effects=driver.send(event);auto terminal=find<ActivationCompleted>(effects);check(terminal&&!terminal->result.ok&&terminal->result.error.code=="integrity_mismatch","Changed document accepted");});
 test("duplicate inspection cannot publish twice",[&]{Driver driver(root);driver.begin("r1");driver.send(driver.inspected());auto effects=driver.send(driver.inspected());auto terminal=find<ActivationCompleted>(effects);check(!find<Publish>(effects)&&terminal&&!terminal->result.ok&&terminal->result.error.code=="integrity_mismatch","Duplicate inspection accepted");});
 test("unverified recovery rejected",[&]{Driver driver(root);driver.send(PackageRecover{driver.key,"r1",driver.manifest,false});auto effects=driver.send(driver.inspected());auto terminal=find<ActivationCompleted>(effects);check(terminal&&!terminal->result.ok&&terminal->result.error.code=="recovery_unverified","Unverified recovery selected");});
 test("verified recovery re-inspects without republishing",[&]{Driver driver(root);driver.send(PackageRecover{driver.key,"r1",driver.manifest,true});auto effects=driver.send(driver.inspected());auto terminal=find<ActivationCompleted>(effects);check(!find<Publish>(effects)&&terminal&&terminal->result.ok,"Verified recovery not completed");});
 test("timeout permits next activation",[&]{Driver driver(root);driver.begin("r1");auto effects=driver.send(Tick{},5);auto terminal=find<ActivationCompleted>(effects);check(terminal&&!terminal->result.ok&&terminal->result.error.code=="timeout","No timeout completion");driver.key.request_id=2;check(find<InspectFile>(driver.begin("r2")),"Cannot begin after timeout");});
 test("stale inspection leaves candidate intact",[&]{Driver driver(root);driver.begin("r1");auto stale=driver.inspected();stale.key.session_id=2;auto effects=driver.send(stale);check(find<Diagnostic>(effects),"No stale diagnostic");check(find<Publish>(driver.send(driver.inspected())),"Stale event destroyed valid candidate");});
 test("shutdown terminates local activation",[&]{Driver driver(root);driver.begin("r1");auto effects=driver.send(Shutdown{});auto terminal=find<ActivationCompleted>(effects);check(terminal&&!terminal->result.ok&&terminal->result.error.code=="shutdown","No shutdown completion");check(!driver.service->dispatch(PackageEvent{driver.now+1,Tick{}}).ok,"Shutdown service accepted work");});
// Manifest `screens` (per-size-screens-v0.1 section 2): admission rules and whole-package activation across several size files.
 auto screens_manifest=[](const std::string& screens_json,const std::vector<std::pair<std::string,std::string>>& listed,const std::string& entry="home.yaml"){
  std::string files;for(const auto& item:listed){const auto bytes=encode(item.second);files+=std::string(files.empty()?"":",")+"{\"path\":\""+item.first+"\",\"byte_length\":"+std::to_string(bytes.size())+",\"sha256\":\""+sha256(bytes)+"\",\"media_type\":\"application/yaml\"}";}
  return encode("{\"schema_version\":\"0.1\",\"package_id\":\"per.size\",\"package_version\":\"1\",\"entry_screen\":\""+entry+"\",\"files\":["+files+"]"+(screens_json.empty()?"":",\"screens\":"+screens_json)+"}");
 };
 const std::string tiny_screen=R"({"schema_version":"0.1","id":"home","root":{"id":"root","kind":"container"}})";
 const std::string good_screens=R"([{"logical":"home.yaml","files":[{"path":"home.rect-320x240.yaml","shape":"rect","size":[320,240]},{"path":"home.round-240.yaml","shape":"round","size":[240]},{"path":"home.yaml","fallback":true}]}])";
 const std::vector<std::pair<std::string,std::string>> all_files{{"home.rect-320x240.yaml",tiny_screen},{"home.round-240.yaml",tiny_screen},{"home.yaml",tiny_screen}};
 test("manifest screens decode",[&]{auto manifest=require(decode_manifest(screens_manifest(good_screens,all_files),Limits{}));check(manifest.screens.size()==1&&manifest.screens[0].logical=="home.yaml"&&manifest.screens[0].files.size()==3,"Screens not decoded");const auto& files=manifest.screens[0].files;check(files[0].shape==Viewport::Shape::rect&&files[0].width==320&&files[0].height==240&&!files[0].fallback,"Rect candidate wrong");check(files[1].shape==Viewport::Shape::round&&files[1].width==240&&files[1].height==240,"Round candidate wrong");check(files[2].fallback&&files[2].path=="home.yaml","Fallback candidate wrong");});
 const std::vector<std::pair<const char*,std::string>> bad_screens{
  {"sized path must match stem and size",R"([{"logical":"home.yaml","files":[{"path":"home.rect-480x320.yaml","shape":"rect","size":[320,240]}]}])"},
  {"fallback path must equal logical",R"([{"logical":"home.yaml","files":[{"path":"other.yaml","fallback":true}]}])"},
  {"two fallbacks",R"([{"logical":"home.yaml","files":[{"path":"home.yaml","fallback":true},{"path":"home.yaml","fallback":true}]}])"},
  {"duplicate shape and size",R"([{"logical":"home.yaml","files":[{"path":"home.rect-320x240.yaml","shape":"rect","size":[320,240]},{"path":"home.rect-320x240.yaml","shape":"rect","size":[320,240]}]}])"},
  {"duplicate logical",R"([{"logical":"home.yaml","files":[{"path":"home.yaml","fallback":true}]},{"logical":"home.yaml","files":[{"path":"home.yaml","fallback":true}]}])"},
  {"unknown file field",R"([{"logical":"home.yaml","files":[{"path":"home.yaml","fallback":true,"when":"x"}]}])"},
  {"zero size",R"([{"logical":"home.yaml","files":[{"path":"home.rect-0x240.yaml","shape":"rect","size":[0,240]}]}])"},
  {"size above 65535",R"([{"logical":"home.yaml","files":[{"path":"home.rect-65536x240.yaml","shape":"rect","size":[65536,240]}]}])"},
  {"round with two sizes",R"([{"logical":"home.yaml","files":[{"path":"home.round-240.yaml","shape":"round","size":[240,240]}]}])"},
  {"unknown screens field",R"([{"logical":"home.yaml","extra":1,"files":[{"path":"home.yaml","fallback":true}]}])"}};
 for(const auto& item:bad_screens)test((std::string("manifest screens reject ")+item.first).c_str(),[&]{check(!decode_manifest(screens_manifest(item.second,all_files),Limits{}).ok,"Invalid screens entry accepted");});
 test("manifest screens reject a path outside the inventory",[&]{auto decoded=decode_manifest(screens_manifest(good_screens,{{"home.yaml",tiny_screen}}),Limits{});check(!decoded.ok&&decoded.error.code=="missing_file","Unlisted candidate accepted");});
 test("manifest screens reject a sized file as entry",[&]{check(!decode_manifest(screens_manifest(good_screens,all_files,"home.rect-320x240.yaml"),Limits{}).ok,"Candidate path accepted as entry_screen");});
 // Answers every InspectFile the coordinator asks for (it asks for several at once) until it publishes or fails.
 struct Inspection {bool published=false,failed=false;std::string code;std::vector<std::string> inspected;};
 auto inspect_all=[&](Driver& driver,const std::vector<std::pair<std::string,std::string>>& files){
  Inspection outcome;std::vector<PackageEffect> pending=driver.begin("sizes");
  for(int guard=0;guard<16&&!outcome.published&&!outcome.failed;++guard){
   std::vector<InspectFile> requests;for(const auto& effect:pending)if(const auto* item=std::get_if<InspectFile>(&effect))requests.push_back(*item);
   if(requests.empty())break;
   std::vector<PackageEffect> next;
   for(const auto& request:requests){outcome.inspected.push_back(request.path);std::string text;for(const auto& item:files)if(item.first==request.path)text=item.second;const auto bytes=encode(text);for(auto& effect:driver.send(FileInspected{request.key,request.path,bytes.size(),sha256(bytes),bytes}))next.push_back(std::move(effect));}
   pending=std::move(next);
   if(find<Publish>(pending))outcome.published=true;
   if(const auto* done=find<ActivationCompleted>(pending)){outcome.failed=!done->result.ok;outcome.code=done->result.ok?"":done->result.error.code;}
  }
  return outcome;
 };
 test("activation verifies every size file and keeps logical navigation",[&]{
  Driver driver(root);
  const std::string navigating=R"({"schema_version":"0.1","id":"home","root":{"id":"root","kind":"container","children":[{"id":"go","kind":"button","events":{"activate":[{"kind":"navigate","target":"home.yaml"}]}}]}})";
  const std::vector<std::pair<std::string,std::string>> files{{"home.rect-320x240.yaml",navigating},{"home.round-240.yaml",navigating},{"home.yaml",navigating}};
  driver.manifest=screens_manifest(good_screens,files);auto outcome=inspect_all(driver,files);
  check(outcome.inspected.size()==3,"Not every size file was inspected");check(outcome.published&&!outcome.failed,"Package with size files did not reach publication");
 });
 test("activation rejects a size file that is not a valid screen",[&]{
  Driver driver(root);
  const std::vector<std::pair<std::string,std::string>> files{{"home.rect-320x240.yaml","{\"schema_version\":\"0.1\",\"id\":\"home\",\"root\":{\"id\":\"root\",\"kind\":\"container\"},\"variants\":[]}"},{"home.round-240.yaml",tiny_screen},{"home.yaml",tiny_screen}};
  driver.manifest=screens_manifest(good_screens,files);auto outcome=inspect_all(driver,files);
  check(outcome.failed&&!outcome.published,"A size file with retired variants was admitted");
 });
 test("activation rejects navigation to a candidate path",[&]{
  Driver driver(root);
  const std::string to_candidate=R"({"schema_version":"0.1","id":"home","root":{"id":"root","kind":"container","children":[{"id":"go","kind":"button","events":{"activate":[{"kind":"navigate","target":"home.rect-320x240.yaml"}]}}]}})";
  const std::vector<std::pair<std::string,std::string>> files{{"home.rect-320x240.yaml",tiny_screen},{"home.round-240.yaml",tiny_screen},{"home.yaml",to_candidate}};
  driver.manifest=screens_manifest(good_screens,files);auto outcome=inspect_all(driver,files);
  check(outcome.failed&&!outcome.published,"Navigation to a sized candidate was admitted");
 });
 std::cout<<"Native activation transactions: "<<passed<<" passed, "<<failed<<" failed\n";return int(failed);
}
