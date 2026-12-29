// Preference pickers must offer validated package content, never arbitrary paths
// or executable actions masquerading as configuration choices.
#include "sc_platform/preference_targets.hpp"
#include <iostream>
using namespace smoothie_control;
using namespace smoothie_control::platform;
static unsigned checks=0;
#define CHECK(value) do{++checks;if(!(value)){std::cerr<<"FAIL "<<__LINE__<<" " #value "\n";return 1;}}while(false)
static Bytes document(const std::string& value){return Bytes(value.begin(),value.end());}
int main(){
    PreferenceTargetCatalogue catalogue;Limits limits;
    const auto screen=document("schema_version: '0.1'\nid: prepare\ntitle: Preparation\nroot: {id: root, kind: container}\nextensions:\n  smoothie:gestures:\n    macros:\n      park: [{kind: back}]\n      invalid: [{kind: unknown_action}]\n");
    CHECK(catalogue.add("prepare.yaml",screen,limits).ok());
    CHECK(catalogue.contains_screen("prepare.yaml"));CHECK(!catalogue.contains_screen("missing.yaml"));
    CHECK(catalogue.contains_macro("park"));CHECK(!catalogue.contains_macro("invalid"));
    CHECK(!catalogue.add("../escape.yaml",screen,limits).ok());
    CHECK(!catalogue.add("theme.yaml",document("schema_version: '0.1'\ncolors: {}\n"),limits).ok());
    CHECK(!catalogue.add("prepare.yaml",screen,limits).ok());
    const auto rows=catalogue.screens();CHECK(rows.size()==1);
    const auto& row=std::get<JsonValue::Object>(rows.front().data);
    CHECK(row.at("key")==JsonValue("prepare.yaml"));CHECK(row.at("text")==JsonValue("Preparation — prepare.yaml"));
    CHECK(catalogue.macros().size()==1);
    const auto second=document("schema_version: '0.1'\nid: other\nroot: {id: root, kind: container}\nextensions:\n  smoothie:gestures:\n    macros:\n      park: [{kind: back}]\n");
    CHECK(catalogue.add("other.yaml",second,limits).ok());CHECK(catalogue.macros().size()==1);
    CHECK(catalogue.screens().size()==2);
    PreferenceTargetCatalogue::Batch pending;
    CHECK(pending.add("next.yaml",screen,limits).ok());
    CHECK(pending.add("other.yaml",second,limits).ok());
    CHECK(!pending.add("../invalid.yaml",screen,limits).ok());
    CHECK(!catalogue.contains_screen("next.yaml"));
    CHECK(catalogue.append(std::move(pending)));
    CHECK(catalogue.contains_screen("next.yaml"));
    CHECK(catalogue.screens().size()==3 && catalogue.macros().size()==1);
    PreferenceTargetCatalogue::Batch repeated;
    CHECK(repeated.add("next.yaml",screen,limits).ok());
    CHECK(!catalogue.append(std::move(repeated)));
    PreferenceTargetCatalogue::Batch large;
    for(int i=0;i<256;++i) CHECK(large.add("example-"+std::to_string(i)+".yaml",second,limits).ok());
    CHECK(catalogue.append(std::move(large)));
    CHECK(catalogue.full() && catalogue.screens().size()==256);
    CHECK(catalogue.contains_screen("example-252.yaml") && !catalogue.contains_screen("example-253.yaml"));
    CHECK(!catalogue.add("past-limit.yaml",second,limits).ok());
    std::cout<<"{\"type\":\"result\",\"suite\":\"preference_targets\",\"checks\":"<<checks<<",\"status\":\"passed\"}\n";
}
