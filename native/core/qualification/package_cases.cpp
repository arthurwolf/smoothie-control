#include "internal.hpp"
#include <fstream>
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
 std::cout<<"Native activation transactions: "<<passed<<" passed, "<<failed<<" failed\n";return int(failed);
}
