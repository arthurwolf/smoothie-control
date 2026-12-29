// decode_package_metadata: package.yaml as plain metadata (compiled-screens plan Task 1.4).
#include <smoothie_control/core.hpp>
#include <iostream>
#include <string>
using namespace smoothie_control;
namespace {
Bytes text(const std::string& s){return Bytes(s.begin(),s.end());}
}
int run_package_metadata_cases(){
 int failed=0,passed=0;
 auto check=[&](bool ok,const char* name){if(ok)++passed;else{++failed;std::cerr<<"FAIL package metadata: "<<name<<"\n";}};
 const std::string base="schema_version: \"0.1\"\npackage_id: cnc\npackage_version: \"1\"\nentry_screen: home.yaml\n";
 {
  std::string document=base+"required_content:\n";
  for(int index=0;index<384;++index)document+="  - page"+std::to_string(index)+".yaml\n";
  auto full=decode_package_metadata(text(document),Limits{});
  check(full.ok&&full.value.required_content.size()==384,"required_content_at_limit");
  auto extra=decode_package_metadata(text(document+"  - extra.yaml\n"),Limits{});
  check(!extra.ok&&extra.error.code=="limit_exceeded","required_content_over_limit");
 }
 {auto r=decode_package_metadata(text(base+"theme: themes/dark.yaml\n"),Limits{});check(r.ok&&r.value.package_id=="cnc"&&r.value.entry_screen=="home.yaml"&&r.value.theme&&*r.value.theme=="themes/dark.yaml"&&r.value.warnings.empty(),"plain_metadata_decodes");}
 {auto r=decode_package_metadata(text(base+"required_content: [shared/machine-v1/jobs/file-browser.yaml, job-review.yaml]\n"),Limits{});check(r.ok&&r.value.required_content==std::vector<ContentPath>{"shared/machine-v1/jobs/file-browser.yaml","job-review.yaml"},"required_content_decodes");}
 check(!decode_package_metadata(text(base+"required_content: [job-review.yaml, job-review.yaml]\n"),Limits{}).ok,"duplicate_required_content_rejected");
 check(!decode_package_metadata(text(base+"required_content: [../job-review.yaml]\n"),Limits{}).ok,"escaping_required_content_rejected");
 {auto r=decode_package_metadata(text(base+"files:\n  - path: home.yaml\n    byte_length: 12\n    sha256: \""+std::string(64,'0')+"\"\n    media_type: application/yaml\n"),Limits{});check(r.ok&&r.value.warnings.size()==1,"legacy_files_list_is_ignored_with_warning");}
 {auto r=decode_package_metadata(text(base+"plugins:\n  - id: probe\n    wasm_path: plugins/probe.wasm\n    permissions: [scene]\n"),Limits{});check(r.ok&&r.value.plugins.size()==1&&r.value.plugins[0].wasm_path=="plugins/probe.wasm","plugin_module_need_not_be_listed");}
 {auto r=decode_package_metadata(text("schema_version: \"0.1\"\npackage_id: cnc\npackage_version: \"1\"\n"),Limits{});check(!r.ok,"missing_entry_screen_rejected");}
 {auto r=decode_package_metadata(text(base+"surprise: 1\n"),Limits{});check(!r.ok&&r.error.code=="unknown_field","unknown_field_rejected");}
 {auto r=decode_package_metadata(text("schema_version: \"0.1\"\npackage_id: cnc\npackage_version: \"1\"\nentry_screen: \"../x.yaml\"\n"),Limits{});check(!r.ok,"escaping_path_rejected");}
 std::cout<<"Native package metadata cases: "<<passed<<" passed, "<<failed<<" failed\n";return failed;
}
