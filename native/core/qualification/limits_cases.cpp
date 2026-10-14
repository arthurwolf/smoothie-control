#include "internal.hpp"
#include <iostream>
#include <stdexcept>
using namespace smoothie_control;
using namespace smoothie_control::detail;
namespace {
void check(bool condition,const char* message){if(!condition)throw std::runtime_error(message);}
Bytes encode(const std::string& text){return {text.begin(),text.end()};}
}
int run_limits_cases(){std::size_t passed=0,failed=0;auto test=[&](const char* name,const std::function<void()>& body){try{body();++passed;}catch(const std::exception& error){++failed;std::cerr<<"FAIL native limits "<<name<<": "<<error.what()<<"\n";}};
 test("raw byte admission",[]{Limits limits;limits.max_document_bytes=3;auto result=read_restricted_yaml(encode("a: 123"),limits);check(!result.ok&&result.error.code=="limit_exceeded","Document exceeded byte ceiling");});
 test("nested collection admission",[]{Limits limits;limits.max_depth=2;auto result=read_restricted_yaml(encode("[[[[1]]]]"),limits);check(!result.ok&&result.error.code=="limit_exceeded","Collection exceeded depth ceiling");});
 test("node total includes variants",[]{Limits limits;limits.max_nodes=3;auto result=decode_screen(encode(R"({"schema_version":"0.1","id":"budget","root":{"id":"root","kind":"container","children":[{"id":"one","kind":"text"}]},"variants":[{"root":{"id":"other","kind":"container","children":[{"id":"two","kind":"text"}]}}]})"),limits);check(!result.ok&&result.error.code=="limit_exceeded","Variants bypassed node ceiling");});
 test("state write increments only for change",[]{Object state{{"count",1}};std::uint64_t revision=0;auto before=state;check(set_state(state,revision,"count",2,Limits{}).ok&&revision==1,"State write failed");check(before.at("count")==JsonValue(1)&&state.at("count")==JsonValue(2),"State snapshot lost independence");check(set_state(state,revision,"count",2,Limits{}).ok&&revision==1,"Equal write consumed revision");});
 test("merged state admission is atomic",[]{Object state{{"first","123456"}};auto before=state;std::uint64_t revision=0;Limits limits;limits.max_document_bytes=20;auto result=set_state(state,revision,"second","123456",limits);check(!result.ok&&state==before&&revision==0,"Failed merged write changed state");});
 test("binding work ceiling",[]{auto expression=parse_binding("1 + 2 + 3",Limits{});check(expression.ok,"Valid expression rejected");Limits limits;limits.max_binding_operations=2;auto value=evaluate_binding(expression.value,BindingSnapshot{},limits);check(!value.known&&value.reason.code=="limit_exceeded","Evaluation exceeded work ceiling");});
 test("Unicode backspace",[]{TextDraft draft{"A😀","A😀","",false,{}};auto result=edit_text(draft,"backspace","",2,8);check(result.ok&&result.value.draft=="A"&&draft.draft=="A😀","Backspace split scalar or mutated input");});
 test("composition blocks commit",[]{TextDraft draft{"A","A","文",true,{}};auto result=edit_text(draft,"commit","",4,8);check(!result.ok&&draft.is_composing&&draft.composition=="文","Composition committed or mutated");});
 test("composition shares byte budget",[]{TextDraft draft{"é","é","",true,{}};auto result=edit_text(draft,"composition_update","😀",4,5);check(!result.ok&&result.error.code=="limit_exceeded","Composition exceeded combined byte ceiling");});
 std::cout<<"Native resource/state cases: "<<passed<<" passed, "<<failed<<" failed\n";return int(failed);
}
