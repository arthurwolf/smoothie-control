// Frame support and the screen `icon` field (docs/plan/2026-12-09-frame-migration-and-screen-icon.md, Tasks 2 and 3).
#include <smoothie_control/core.hpp>
#include "internal.hpp"
#include "frame_compose.hpp"
#include <iostream>
#include <string>
using namespace smoothie_control;
using namespace smoothie_control::detail;
namespace {
Bytes text(const std::string& s){return Bytes(s.begin(),s.end());}
const char* kBody="root:\n  id: root\n  kind: container\n";
}
int run_frame_cases(){
 int failed=0,passed=0;
 auto check=[&](bool ok,const char* name){if(ok)++passed;else{++failed;std::cerr<<"FAIL frame: "<<name<<"\n";}};
 for(const auto* id:{"~alarm.backdrop","~alarm.panel","~alarm.title","~alarm.reason","~alarm.unlock","~alarm.home","~home.backdrop","~home.panel","~home.title","~home.cancel","~home.axis.X","~home.axis.anything"}){
  const auto screen=std::string(R"({"schema_version":"0.1","id":"test","root":{"kind":"container","id":")")+id+R"("}})";
  const auto decoded=decode_screen(text(screen),Limits{});
  check(!decoded.ok&&decoded.error.code=="invalid_content","system_overlay_id_rejected");
 }
 const std::string base=std::string("schema_version: \"0.1\"\nid: jog\ntitle: Jog axis\n");
 {auto r=decode_screen(text(base+"icon: icons/arrows-move.png\n"+kBody),Limits{});
  check(r.ok&&r.value.icon&&*r.value.icon=="icons/arrows-move.png","icon_decodes");}
 {auto r=decode_screen(text(base+kBody),Limits{});check(r.ok&&!r.value.icon,"icon_absent_is_empty");}
 {auto r=decode_screen(text(base+"icon: ../outside.png\n"+kBody),Limits{});check(!r.ok,"escaping_icon_rejected");}
 {auto r=decode_screen(text(base+"icon: 5\n"+kBody),Limits{});check(!r.ok,"non_text_icon_rejected");}
 // `requires` (screen-simplification plan Task 16): parsed like a binding, cannot read `page`.
 {auto r=decode_screen(text(base+"requires: machine.interface_profile.status == \"ready\" && machine.interface_profile.fan == true\n"+kBody),Limits{});
  check(r.ok&&r.value.requires_&&r.value.requires_->find("fan")!=std::string::npos,"requires_decodes");}
 {auto r=decode_screen(text(base+kBody),Limits{});check(r.ok&&!r.value.requires_,"requires_absent_is_empty");}
 {auto r=decode_screen(text(base+"requires: page.title == \"x\"\n"+kBody),Limits{});check(!r.ok,"requires_cannot_read_page");}
 {auto r=decode_screen(text(base+"requires: 5\n"+kBody),Limits{});check(!r.ok,"non_text_requires_rejected");}
 // Composition (plan Task 3): the screen root replaces the outlet; compatible root pairs become variants.
 const auto row=[](const std::string& prefix){return std::string(R"({"kind":"container","id":")")+prefix+R"(","children":[{"kind":"text","id":")"+prefix+R"(t","text":"T"},{"kind":"container","id":")"+prefix+R"(o","outlet":true},{"kind":"text","id":")"+prefix+R"(f","text":"F"}]})";};
 const std::string frame_text=R"({"schema_version":"0.1","id":"f","root":)"+row("a")+R"(,"variants":[{"priority":1,"max_width":319,"root":)"+row("b")+"}]}";
 const std::string screen_text=R"({"schema_version":"0.1","id":"s","title":"S","root":{"kind":"container","id":"c"},"variants":[{"priority":1,"min_width":700,"root":{"kind":"container","id":"d"}}]})";
 auto frame=decode_screen(text(frame_text),Limits{});auto screen=decode_screen(text(screen_text),Limits{});
 check(frame.ok&&screen.ok,"composition_inputs_decode");
 if(frame.ok&&screen.ok){
  check(validate_frame_document(frame.value).ok,"frame_with_one_outlet_per_root_is_valid");
  check(validate_screen_document_has_no_outlet(screen.value).ok,"screen_without_outlet_is_valid");
  check(!validate_screen_document_has_no_outlet(frame.value).ok,"frame_used_as_screen_is_rejected");
  auto composed=compose_screen_with_frame(screen.value,frame.value);
  check(composed.ok,"composition_succeeds");
  if(composed.ok){
   const auto& root=composed.value.root;
   check(root.children.size()==3&&root.children[1].id=="c"&&root.children[0].id=="at"&&root.children[2].id=="af","screen_root_replaces_outlet");
   check(composed.value.title&&*composed.value.title=="S","title_survives_composition");
   // (screen base,frame base) is the root; (screen wide,frame base) and (screen base,frame narrow) remain; (wide,narrow) is empty.
   check(composed.value.variants.size()==2,"incompatible_variant_pair_is_dropped");
   if(composed.value.variants.size()==2){
    const auto& narrow=composed.value.variants[0];const auto& wide=composed.value.variants[1];
    check(wide.min_width&&*wide.min_width==700&&wide.root.children[1].id=="d","screen_variant_keeps_its_condition");
    check(narrow.max_width&&*narrow.max_width==319&&narrow.root.children[0].id=="bt"&&narrow.root.children[1].id=="c","frame_variant_keeps_its_condition");
    check(wide.priority>narrow.priority,"screen_rank_orders_before_frame_rank");
   }
  }
  auto clash=decode_screen(text(std::string(R"({"schema_version":"0.1","id":"s","root":{"kind":"container","id":"at"}})")),Limits{});
  check(clash.ok&&!compose_screen_with_frame(clash.value,frame.value).ok,"duplicate_ids_are_a_frame_conflict");
 }
 std::cout<<"Native frame cases: "<<passed<<" passed, "<<failed<<" failed\n";return failed;
}
