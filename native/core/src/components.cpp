#include "components.hpp"
// Registry loading and template expander (components-v0.1 section 5).
// Errors are carried in a Problem value instead of exceptions (the core builds without exception support); after a
// failure every helper returns an inert value and callers stop at the next check.
namespace smoothie_control::detail {
namespace {
const Object* as_object(const JsonValue* v){return v?std::get_if<Object>(&v->data):nullptr;}
const Array* as_array(const JsonValue* v){return v?std::get_if<Array>(&v->data):nullptr;}
const std::string* as_string(const JsonValue* v){return v?std::get_if<std::string>(&v->data):nullptr;}
const double* as_number(const JsonValue* v){return v?std::get_if<double>(&v->data):nullptr;}
const JsonValue* member(const Object& o,const std::string& key){auto i=o.find(key);return i==o.end()?nullptr:&i->second;}
bool is_true(const JsonValue* v){auto b=v?std::get_if<bool>(&v->data):nullptr;return b&&*b;}
const char* const kPrimitiveNames[]={"container","text","image","icon","button","value","progress","toggle","number_input","text_input","list","canvas","svg"};
NameSet primitive_names(){return name_set(kPrimitiveNames);}
std::size_t utf16_length(const std::string& s){std::size_t n=0;for(std::size_t i=0;i<s.size();i++){unsigned char c=static_cast<unsigned char>(s[i]);if((c&0xC0)==0x80)continue;n+=c>=0xF0?2:1;}return n;}
std::size_t code_points(const std::string& s){std::size_t n=0;for(char c:s)if((static_cast<unsigned char>(c)&0xC0)!=0x80)n++;return n;}
std::string join(const std::vector<std::string>& parts,const char* separator){std::string out;for(std::size_t i=0;i<parts.size();i++){if(i)out+=separator;out+=parts[i];}return out;}
bool kind_name(const std::string& s){if(s.empty()||!(s[0]>='a'&&s[0]<='z'))return false;for(char c:s)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'))return false;return true;}
/** `list<name>` -> name. */
bool list_type(const std::string& type,std::string& item){if(type.size()<7||type.compare(0,5,"list<")!=0||type.back()!='>')return false;item=type.substr(5,type.size()-6);return kind_name(item);}

/* ---- registry validation -------------------------------------------------------------------------------------------------------- */
bool shape_ok(const JsonValue& value,int depth,std::string& problem){
 if(depth>48){problem="registry nesting is too deep";return false;}
 if(auto a=std::get_if<Array>(&value.data)){for(const auto& v:*a)if(!shape_ok(v,depth+1,problem))return false;return true;}
 if(auto o=std::get_if<Object>(&value.data)){for(const auto& kv:*o){if(kv.first=="__proto__"||kv.first=="constructor"||kv.first=="prototype"){problem="forbidden key "+kv.first;return false;}if(!shape_ok(kv.second,depth+1,problem))return false;}}
 return true;}
std::optional<std::string> check_prop(const JsonValue* prop,const std::string& where){
 static const char* const kTypes[]={"number","integer","boolean","string","text","enum","color","length","state_key","asset","icon","expression","action","actions","object","any"};const NameSet types=name_set(kTypes);
 auto o=as_object(prop);auto type=o?as_string(member(*o,"type")):nullptr;if(!type)return where+" needs a type";
 std::string item;bool is_list=list_type(*type,item);
 if(!is_list&&!types.count(*type))return where+" has unknown type "+*type;
 if(is_list){auto n=as_number(member(*o,"max_items"));if(!n||std::floor(*n)!=*n||*n<0||*n>1024)return where+" list needs max_items 0..1024";}
 if(*type=="enum"){auto values=member(*o,"values");if(!as_array(values)&&!as_object(values))return where+" enum needs values";}
 if(*type=="object"){auto fields=as_object(member(*o,"fields"));if(!fields)return where+" object needs fields";for(const auto& kv:*fields){auto r=check_prop(&kv.second,where+"."+kv.first);if(r)return r;}}
 return std::nullopt;}
std::optional<std::string> check_component(const std::string& kind,const JsonValue& value){
 auto def=as_object(&value);if(!def)return kind+": not a mapping";
 auto def_kind=as_string(member(*def,"kind"));if(!def_kind||*def_kind!=kind)return kind+": kind field mismatch";
 auto expand=as_object(member(*def,"expand"));if(!expand||!as_string(member(*expand,"kind")))return kind+": expand must be a template node";
 if(auto props_value=member(*def,"props")){auto props=as_object(props_value);if(!props)return kind+": props must be a mapping";for(const auto& kv:*props){if(!kind_name(kv.first))return kind+": bad prop name "+kv.first;auto r=check_prop(&kv.second,kind+".props."+kv.first);if(r)return r;}}
 for(const char* section:{"variants","sizes"}){auto s=member(*def,section);if(!s)continue;auto so=as_object(s);auto d=so?as_string(member(*so,"default")):nullptr;auto values=so?as_object(member(*so,"values")):nullptr;if(!d||!values||!values->count(*d))return kind+": "+section+" needs a default that is one of its values";}
 if(auto v=member(*def,"parts"))if(!as_object(v))return kind+": parts must be a mapping";
 if(auto v=member(*def,"slots"))if(!as_object(v))return kind+": slots must be a mapping";
 if(auto v=member(*def,"state")){auto state=as_object(v);if(!state)return kind+": state must be a mapping";for(const auto& kv:*state){auto s=as_object(&kv.second);auto scope=s?as_string(member(*s,"scope")):nullptr;if(!scope||(*scope!="screen"&&*scope!="session"))return kind+".state."+kv.first+": scope must be screen or session";}}
 if(auto v=member(*def,"events"))if(!as_object(v))return kind+": events must be a mapping";
 return std::nullopt;}
}
bool is_component_kind_name(const std::string& kind){return kind_name(kind);}
std::optional<std::string> component_definition_problem(const std::string& kind,const JsonValue& value){
 if(!kind_name(kind))return "kind "+kind+" is invalid or reserved";
 std::string problem;if(!shape_ok(value,0,problem))return problem;
 return check_component(kind,value);}
struct ExpansionState {
 const ComponentRegistry& registry;Limits limits;
 std::map<std::string,std::shared_ptr<const JsonValue>> loaded;std::map<std::string,std::string> broken;
 std::vector<std::shared_ptr<const ComponentOrigin>> origins;Object state_defaults,session_defaults;std::size_t expanded=0;
 /** Template nodes generated per author-level component use: id -> (kind, nodes). */
 std::map<std::string,std::pair<std::string,std::size_t>> node_counts;
 ExpansionState(const ComponentRegistry& r,const Limits& l):registry(r),limits(l){}
};
void ExpansionDeleter::operator()(ExpansionState* state) const{delete state;}
ExpansionPtr create_expansion_state(const ComponentRegistry& registry,const Limits& limits){return ExpansionPtr(new ExpansionState(registry,limits));}
const Object& expansion_state_defaults(const ExpansionState& state){return state.state_defaults;}
const Object& expansion_session_defaults(const ExpansionState& state){return state.session_defaults;}
bool contains_reserved_key(const JsonValue& value){
 if(auto a=std::get_if<Array>(&value.data)){for(const auto& v:*a)if(contains_reserved_key(v))return true;return false;}
 if(auto o=std::get_if<Object>(&value.data)){for(const auto& kv:*o){if(kv.first==kMetaKey||contains_reserved_key(kv.second))return true;}}
 return false;}
bool is_library_kind(ExpansionState& state,const std::string& kind){if(primitive_names().count(kind))return false;return state.registry.contains(kind);}
namespace {
/**
 * One registry kind for this decode; nullptr with `error` set when invalid, nullptr with no error when unknown. The
 * registry validates and may share the definition across decodes (plan Task 2.2); `loaded` pins it for this decode,
 * because the expander keeps raw pointers into it while a registry cache may evict its own copy.
 */
const Object* find_def(ExpansionState& st,const std::string& kind,std::string& error){
 if(primitive_names().count(kind))return nullptr;
 auto loaded=st.loaded.find(kind);if(loaded!=st.loaded.end())return as_object(loaded->second.get());
 auto broken=st.broken.find(kind);if(broken!=st.broken.end()){error=broken->second;return nullptr;}
 auto found=st.registry.lookup(kind);
 if(!found.problem.empty()){st.broken[kind]="Registry: "+found.problem;error=st.broken[kind];return nullptr;}
 if(!found.definition)return nullptr;
 st.loaded[kind]=found.definition;return as_object(found.definition.get());}

/* ---- scope ---------------------------------------------------------------------------------------------------------------------- */
struct PropValue {enum class Kind{value,unset,bound};Kind kind=Kind::unset;JsonValue value;std::string expression;};
struct Loop {std::string name;double index=0,count=0;JsonValue value;};
struct StateEntry {std::string scope,key,lookup;bool per_item=false;std::optional<JsonValue> default_value;};
struct Scope {
 std::string kind,id,owner;const Object* def=nullptr;std::string pointer;std::size_t level=0;const Object* use=nullptr;
 std::map<std::string,PropValue> props;std::map<std::string,JsonValue> locals;std::map<std::string,std::vector<JsonValue>> slots;std::map<std::string,StateEntry> state;
 std::vector<Loop> loops;std::optional<std::string> variant;std::shared_ptr<std::map<std::string,PartStyle>> parts;const Object* events=nullptr;
};
struct Problem {std::string code,message;std::optional<std::string> pointer;};
struct Mode {bool mappable=false,text=false,draw=false;};
struct Sub {std::optional<JsonValue> value;std::optional<std::string> bound;};
std::optional<std::string> and_expression(const std::optional<std::string>& a,const std::optional<std::string>& b){if(!a)return b;if(!b)return a;return "("+*a+") && ("+*b+")";}
const char* const kSkipTemplateKeys[]={"kind","part","if","for","slot"};
NameSet skip_template_keys(){return name_set(kSkipTemplateKeys);}
const char* const kBaseFields[]={"kind","id","layout","style","a11y","visible_when","enabled_when","bindings","events","on_change","animate","extensions"};
NameSet base_fields(){return name_set(kBaseFields);}
JsonValue item_fields(){
 auto prop=[](const char* type){return JsonValue(Object{{"type",JsonValue(type)}});};
 return JsonValue(Object{{"key",prop("string")},{"text",prop("text")},{"icon",prop("icon")},{"value",prop("any")},{"enabled",prop("boolean")}});}

class Expander {
public:
 Expander(ExpansionState& state):st_(state){}
 std::optional<Problem> problem;
 bool failed() const{return problem.has_value();}
 void raise(const char* code,std::string message,std::optional<std::string> pointer=std::nullopt){if(!problem)problem=Problem{code,std::move(message),std::move(pointer)};}
 void bad(std::string message,std::optional<std::string> pointer=std::nullopt){raise("invalid_content",std::move(message),std::move(pointer));}
 void expansion(std::string message){raise("expansion_error",std::move(message));}
 bool build_scope(const Object& use,const std::string& pointer,std::size_t level,const Object& def,Scope& sc);
 std::vector<Object> template_node(const Object& t,Scope& sc,bool root);
private:
 ExpansionState& st_;
 JsonValue check_value(const Object& prop,const JsonValue& value,const std::string& where,const Object& def);
 Resolved resolve(const Scope& sc,const Placeholder& ref);
 StateEntry per_item_state(const Scope& sc,const StateEntry& entry);
 void seed_default(const std::string& scope,const std::string& key,const std::optional<JsonValue>& value);
 std::vector<Placeholder> scan_or_fail(const std::string& text);
 std::string expression_text(const std::string& text,const Scope& sc);
 std::string concat_text(const std::string& text,const std::vector<Placeholder>& refs,const Scope& sc);
 Sub plain(const JsonValue& value,const Scope& sc,Mode mode,const std::string& key);
 std::shared_ptr<const ComponentOrigin> origin_for(const Scope& sc,const std::string& part);
 std::string node_id(const Scope& sc,const std::string& part,bool root);
 bool guard(const Object& t,const Scope& sc,const char* key);
 std::vector<Object> walk_nodes(const JsonValue* list,Scope& sc);
 JsonValue draw_items(const JsonValue& list,const Scope& sc,int depth);
 JsonValue events_of(const JsonValue& value,const Scope& sc);
 JsonValue triggers_of(const JsonValue& value,const Scope& sc);
 std::vector<Object> build_node(const Object& t,Scope& sc,bool root);
 void merge_author(Object& out,std::map<std::string,std::string>& bindings,const Scope& sc);
 Resolver resolver(const Scope& sc){return [this,&sc](const Placeholder& ref){return resolve(sc,ref);};}
};

/* ---- prop values ---------------------------------------------------------------------------------------------------------------- */
JsonValue Expander::check_value(const Object& prop,const JsonValue& value,const std::string& where,const Object& def){
 const std::string type=string(member(prop,"type"));const Limits& limits=st_.limits;
 auto number=[&](bool integer)->JsonValue{
  auto n=std::get_if<double>(&value.data);if(!n||!std::isfinite(*n)||std::fabs(*n)>16777216){bad(where+" must be a bounded number");return JsonValue();}
  if(integer&&std::floor(*n)!=*n){bad(where+" must be an integer");return JsonValue();}
  if(auto m=as_number(member(prop,"min")))if(*n<*m){bad(where+" is below the minimum "+js_number_text(*m));return JsonValue();}
  if(auto m=as_number(member(prop,"max")))if(*n>*m){bad(where+" is above the maximum "+js_number_text(*m));return JsonValue();}
  return value;};
 auto text=[&]()->JsonValue{
  auto s=std::get_if<std::string>(&value.data);if(!s){bad(where+" must be text");return JsonValue();}
  if(auto m=as_number(member(prop,"max_length")))if(double(code_points(*s))>*m){bad(where+" is longer than "+js_number_text(*m)+" characters");return JsonValue();}
  if(utf16_length(*s)>limits.max_string_bytes){bad(where+" is too long");return JsonValue();}
  return value;};
 if(type=="number")return number(false);
 if(type=="integer")return number(true);
 if(type=="boolean"){if(std::holds_alternative<bool>(value.data))return value;bad(where+" must be true or false");return JsonValue();}
 if(type=="string"||type=="text")return text();
 if(type=="expression"){auto s=std::get_if<std::string>(&value.data);if(s&&utf16_length(*s)<=512)return value;bad(where+" must be an expression string of at most 512 characters");return JsonValue();}
 if(type=="enum"){
  std::vector<std::string> members;auto values=member(prop,"values");if(auto a=as_array(values)){for(const auto& v:*a)if(auto s=std::get_if<std::string>(&v.data))members.push_back(*s);}else if(auto o=as_object(values))for(const auto& kv:*o)members.push_back(kv.first);
  auto s=std::get_if<std::string>(&value.data);if(s&&std::find(members.begin(),members.end(),*s)!=members.end())return value;bad(where+" must be one of "+join(members,", "));return JsonValue();}
 if(type=="color"){auto s=std::get_if<std::string>(&value.data);if(s&&!s->empty()&&utf16_length(*s)<=64)return value;bad(where+" must be a color token or #rrggbb");return JsonValue();}
 if(type=="length"){
  if(auto n=std::get_if<double>(&value.data)){if(*n>=0&&*n<=16777216)return value;}
  else if(auto s=std::get_if<std::string>(&value.data)){if(*s=="auto")return value;}
  else if(auto o=std::get_if<Object>(&value.data)){auto p=member(*o,"percent");if(o->size()==1&&p&&as_number(p)&&*as_number(p)>=0&&*as_number(p)<=100)return value;}
  bad(where+" must be a number, auto or {percent: n}");return JsonValue();}
 if(type=="state_key"){
  auto s=std::get_if<std::string>(&value.data);bool valid=s&&!s->empty()&&s->size()<=128&&(((*s)[0]>='A'&&(*s)[0]<='Z')||((*s)[0]>='a'&&(*s)[0]<='z')||(*s)[0]=='_');
  if(valid)for(char c:*s)if(!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='.'))valid=false;
  if(valid)return value;
  bad(where+" must be a state key such as my_value");
  return JsonValue();}
 if(type=="asset"||type=="icon"){auto s=std::get_if<std::string>(&value.data);if(!s){bad(where+" must be a content path");return JsonValue();}auto p=normalize_content_path(*s);if(!p.ok){bad(where+": "+p.error.message);return JsonValue();}return JsonValue(p.value);}
 if(type=="any"){if(std::holds_alternative<std::string>(value.data)||std::holds_alternative<double>(value.data)||std::holds_alternative<bool>(value.data))return value;bad(where+" must be a scalar");return JsonValue();}
 if(type=="action"){if(std::holds_alternative<Object>(value.data))return value;bad(where+" must be an action mapping");return JsonValue();}
 if(type=="actions"){auto a=std::get_if<Array>(&value.data);bool valid=a&&a->size()<=limits.max_actions_per_dispatch;if(valid)for(const auto& v:*a)if(!std::holds_alternative<Object>(v.data))valid=false;if(valid)return value;bad(where+" must be a list of action mappings");return JsonValue();}
 if(type=="object"){
  auto o=std::get_if<Object>(&value.data);if(!o){bad(where+" must be a mapping");return JsonValue();}
  static const Object none;auto declared=as_object(member(prop,"fields"));const Object& fields=declared?*declared:none;Object out;
  for(const auto& kv:*o)if(!fields.count(kv.first)){bad(where+" has unknown field "+kv.first);return JsonValue();}
  for(const auto& kv:fields){
   auto sub=as_object(&kv.second);auto v=member(*o,kv.first);
   if(!v){if(sub&&is_true(member(*sub,"required"))){bad(where+"."+kv.first+" is required");return JsonValue();}if(sub)if(auto d=member(*sub,"default"))out[kv.first]=*d;continue;}
   if(!sub){bad(where+"."+kv.first+" has a malformed definition");return JsonValue();}
   out[kv.first]=check_value(*sub,*v,where+"."+kv.first,def);if(failed())return JsonValue();}
  return JsonValue(std::move(out));}
 std::string item_type;
 if(!list_type(type,item_type)){bad(where+" has unsupported type "+type);return JsonValue();}
 auto list=std::get_if<Array>(&value.data);if(!list){bad(where+" must be a list");return JsonValue();}
 double cap=double(limits.max_sequence_items);if(auto m=as_number(member(prop,"max_items")))cap=std::min(*m,cap);
 if(double(list->size())>cap){bad(where+" has more than "+js_number_text(cap)+" entries");return JsonValue();}
 JsonValue record_value;const JsonValue* record=nullptr;
 if(item_type=="item"){record_value=item_fields();record=&record_value;}else if(auto types=as_object(member(def,"types")))record=member(*types,item_type);
 Array out;
 for(std::size_t i=0;i<list->size();i++){
  const std::string entry_where=where+"["+std::to_string(i)+"]";
  if(record){Object synthetic{{"type",JsonValue("object")},{"fields",*record}};out.push_back(check_value(synthetic,(*list)[i],entry_where,def));}
  else{Object synthetic{{"type",JsonValue(item_type)}};out.push_back(check_value(synthetic,(*list)[i],entry_where,def));}
  if(failed())return JsonValue();}
 return JsonValue(std::move(out));}

/* ---- placeholder resolution ----------------------------------------------------------------------------------------------------- */
Resolved make_value(JsonValue v){Resolved r;r.kind=Resolved::Kind::value;r.value=std::move(v);return r;}
Resolved make_unset(){Resolved r;r.kind=Resolved::Kind::unset;return r;}
Resolved make_error(std::string message){Resolved r;r.kind=Resolved::Kind::error;r.text=std::move(message);return r;}
Resolved Expander::resolve(const Scope& sc,const Placeholder& ref){
 if(ref.is_expr){auto folded=fold_expression(ref.expr,resolver(sc));if(folded.ok)return make_value(folded.value);return make_error("{{= "+ref.expr+"}}: "+folded.message);}
 const std::string& head=ref.path[0];const std::size_t rest=ref.path.size()-1;
 for(std::size_t i=sc.loops.size();i-->0;){
  const Loop& loop=sc.loops[i];if(loop.name!=head)continue;
  if(rest==0)return std::holds_alternative<Object>(loop.value.data)?make_error("Loop variable "+head+" is a record; use "+head+".<field>"):make_value(loop.value);
  if(rest==1&&ref.path[1]=="index")return make_value(JsonValue(loop.index));
  if(rest==1&&std::holds_alternative<Object>(loop.value.data)){auto v=member(std::get<Object>(loop.value.data),ref.path[1]);if(v)return make_value(*v);}
  if(rest==1&&ref.path[1]=="first")return make_value(JsonValue(loop.index==0));
  if(rest==1&&ref.path[1]=="last")return make_value(JsonValue(loop.index==loop.count-1));
  if(rest==1&&ref.path[1]=="count")return make_value(JsonValue(loop.count));
  if(rest==1&&std::holds_alternative<Object>(loop.value.data))return make_unset();
  return make_error("Unknown loop field "+join(ref.path,"."));}
 if(head=="state"){
  const std::string name=rest>=1?ref.path[1]:"";auto it=rest>=1?sc.state.find(name):sc.state.end();
  if(it==sc.state.end())return make_error("State "+name+" is not declared");
  const StateEntry entry=per_item_state(sc,it->second);if(failed())return make_error(problem->message);
  if(rest==1){Resolved r;r.kind=Resolved::Kind::lookup;r.text=entry.lookup;return r;}
  if(rest==2&&ref.path[2]=="key")return make_value(JsonValue(entry.key));
  if(rest==2&&ref.path[2]=="scope")return make_value(JsonValue(entry.scope));
  return make_error("Use {{state.<name>}}, {{state.<name>.key}} or {{state.<name>.scope}}");}
 if(head=="slots"){
  if(rest==2&&ref.path[2]=="count"){auto it=sc.slots.find(ref.path[1]);if(it!=sc.slots.end())return make_value(JsonValue(double(it->second.size())));}
  return make_error("Use {{slots.<name>.count}} with a declared slot");}
 if(rest==0){
  if(head=="id")return make_value(JsonValue(sc.id));
  auto local=sc.locals.find(head);if(local!=sc.locals.end())return make_value(local->second);
  auto prop=sc.props.find(head);
  if(prop!=sc.props.end()){
   if(prop->second.kind==PropValue::Kind::value)return make_value(prop->second.value);
   if(prop->second.kind==PropValue::Kind::bound){Resolved r;r.kind=Resolved::Kind::bound;r.text=prop->second.expression;return r;}
   return make_unset();}
  if(head=="variant"||head=="size"||head=="density"||head=="color")return make_unset();
  return make_error("Unknown placeholder "+join(ref.path,"."));}
 auto prop=sc.props.find(head);
 if(prop!=sc.props.end()&&prop->second.kind==PropValue::Kind::value&&std::holds_alternative<Object>(prop->second.value.data)&&rest==1){auto v=member(std::get<Object>(prop->second.value.data),ref.path[1]);return v?make_value(*v):make_unset();}
 if(prop!=sc.props.end()&&prop->second.kind==PropValue::Kind::unset&&rest==1)return make_unset();
 return make_error("Unknown placeholder "+join(ref.path,"."));}
/** A `per_item` state entry used inside a loop gets one key per loop position (`<key>.<i>[.<j>]`) and seeds its default there. */
StateEntry Expander::per_item_state(const Scope& sc,const StateEntry& entry){
 if(!entry.per_item||sc.loops.empty())return entry;
 std::string key=entry.key;for(const auto& loop:sc.loops)key+="."+std::to_string(static_cast<long long>(loop.index));
 const std::string lookup=entry.scope+"."+key;auto parsed=parse_binding(lookup,st_.limits);
 if(!parsed.ok||parsed.value.kind!=BindingExpression::Kind::lookup){expansion("State key \""+key+"\" is not addressable from expressions");return entry;}
 seed_default(entry.scope,key,entry.default_value);StateEntry out=entry;out.key=key;out.lookup=lookup;return out;}
void Expander::seed_default(const std::string& scope,const std::string& key,const std::optional<JsonValue>& value){
 if(!value){return;}
 Object* table=scope=="screen"?&st_.state_defaults:scope=="session"?&st_.session_defaults:nullptr;
 if(table&&!table->count(key))(*table)[key]=*value;}
std::vector<Placeholder> Expander::scan_or_fail(const std::string& text){auto s=scan_placeholders(text);if(!s.ok){expansion(s.message);return {};}return s.refs;}

/** Substitute placeholders in an "=" expression or binding: textual, bound props become (expr). */
std::string Expander::expression_text(const std::string& text,const Scope& sc){
 auto refs=scan_or_fail(text);if(failed()||refs.empty())return text;
 auto resolve_ref=resolver(sc);std::string out;std::size_t at=0;
 for(const auto& ref:refs){
  out+=text.substr(at,ref.start-at);auto r=resolve_ref(ref);
  if(r.kind==Resolved::Kind::error){expansion(r.text);return text;}
  else if(r.kind==Resolved::Kind::unset)out+="null";
  else if(r.kind==Resolved::Kind::bound)out+="("+r.text+")";
  else if(r.kind==Resolved::Kind::lookup)out+=r.text;
  else{auto lit=literal_text(r.value);if(!lit){expansion("Placeholder "+join(ref.path,".")+" cannot appear in an expression");return text;}out+=*lit;}
  at=ref.end;}
 return out+text.substr(at);}
std::string Expander::concat_text(const std::string& text,const std::vector<Placeholder>& refs,const Scope& sc){
 auto resolve_ref=resolver(sc);std::vector<std::string> pieces;std::size_t at=0;
 auto lit=[&](const std::string& s){if(!s.empty())pieces.push_back(*literal_text(JsonValue(s)));};
 for(const auto& ref:refs){
  lit(text.substr(at,ref.start-at));auto r=resolve_ref(ref);
  if(r.kind==Resolved::Kind::bound)pieces.push_back("("+r.text+")");
  else if(r.kind==Resolved::Kind::value){auto t=literal_text(r.value);if(!t){expansion("Placeholder "+join(ref.path,".")+" is not a scalar");return "";}pieces.push_back(*t);}
  else if(r.kind==Resolved::Kind::lookup)pieces.push_back(r.text);
  else if(r.kind==Resolved::Kind::unset){expansion("Placeholder "+join(ref.path,".")+" is unset inside text");return "";}
  else{expansion(r.text);return "";}
  at=ref.end;}
 lit(text.substr(at));
 if(pieces.size()==1)return pieces[0];
 return "concat("+join(pieces,", ")+")";}
Sub Expander::plain(const JsonValue& value,const Scope& sc,Mode mode,const std::string& key){
 Sub out;
 if(auto s=std::get_if<std::string>(&value.data)){
  if(!s->empty()&&(*s)[0]=='='){out.value=JsonValue("="+expression_text(s->substr(1),sc));return out;}
  auto refs=scan_or_fail(*s);if(failed())return out;if(refs.empty()){out.value=value;return out;}
  auto resolve_ref=resolver(sc);
  if(refs.size()==1&&refs[0].start==0&&refs[0].end==s->size()){
   auto r=resolve_ref(refs[0]);
   if(r.kind==Resolved::Kind::error){expansion(r.text);return out;}
   if(r.kind==Resolved::Kind::unset)return out;
   if(r.kind==Resolved::Kind::value){if(mode.text&&(std::holds_alternative<double>(r.value.data)||std::holds_alternative<bool>(r.value.data))){auto text=plain_text(r.value);out.value=text?JsonValue(*text):r.value;}else out.value=r.value;return out;}
   if(r.kind==Resolved::Kind::lookup){expansion("State lookup "+*s+" can only be used inside bindings or \"=\" expressions");return out;}
   if(mode.mappable){out.bound=r.text;return out;}
   if(mode.draw){out.value=JsonValue("=("+r.text+")");return out;}
   expansion("Bound prop "+*s+" is used in "+(key.empty()?std::string("a field"):key)+" that cannot be bound; use it in text, a value field or an \"=\" expression");return out;}
  bool bound=false;for(const auto& ref:refs)if(resolve_ref(ref).kind==Resolved::Kind::bound)bound=true;
  if(bound){
   auto text=concat_text(*s,refs,sc);if(failed())return out;
   if(mode.mappable&&mode.text){out.bound=text;return out;}
   if(mode.draw){out.value=JsonValue("="+text);return out;}
   expansion("A bound prop is mixed into "+(key.empty()?std::string("a field"):key)+" that cannot be bound");return out;}
  std::string built;std::size_t at=0;
  for(const auto& ref:refs){
   built+=s->substr(at,ref.start-at);auto r=resolve_ref(ref);
   if(r.kind==Resolved::Kind::error){expansion(r.text);return out;}
   if(r.kind==Resolved::Kind::unset){expansion("Placeholder "+join(ref.path,".")+" is unset inside text");return out;}
   if(r.kind!=Resolved::Kind::value){expansion("Placeholder "+join(ref.path,".")+" cannot be used inside text");return out;}
   auto t=plain_text(r.value);if(!t){expansion("Placeholder "+join(ref.path,".")+" is not a scalar");return out;}
   built+=*t;at=ref.end;}
  out.value=JsonValue(built+s->substr(at));return out;}
 if(auto a=std::get_if<Array>(&value.data)){
  Array items;Mode inner;inner.draw=mode.draw;
  for(const auto& entry:*a){auto s=plain(entry,sc,inner,key);if(failed())return out;if(s.bound){expansion("A bound prop cannot appear inside a list");return out;}if(!s.value){expansion("An unset placeholder appears inside a list");return out;}items.push_back(*s.value);}
  out.value=JsonValue(std::move(items));return out;}
 if(auto o=std::get_if<Object>(&value.data)){
  Object built;Mode inner;inner.draw=mode.draw;
  for(const auto& kv:*o){
   if(kv.first=="expr"){if(auto text=std::get_if<std::string>(&kv.second.data)){built[kv.first]=JsonValue(expression_text(*text,sc));if(failed())return out;continue;}}
   auto s=plain(kv.second,sc,inner,kv.first);if(failed())return out;
   if(s.bound){expansion("A bound prop cannot be used in "+kv.first);return out;}
   if(s.value)built[kv.first]=*s.value;}
  out.value=JsonValue(std::move(built));return out;}
 out.value=value;return out;}

/* ---- the template walk ---------------------------------------------------------------------------------------------------------- */
std::shared_ptr<const ComponentOrigin> Expander::origin_for(const Scope& sc,const std::string& part){
 auto origin=std::make_shared<ComponentOrigin>();origin->kind=sc.kind;origin->part=part;origin->variant=sc.variant;origin->parts=sc.parts;return origin;}
std::string Expander::node_id(const Scope& sc,const std::string& part,bool root){
 if(root)return sc.id;
 std::string id=sc.id+"."+part;
 for(const auto& loop:sc.loops)id+="."+std::to_string(static_cast<long long>(loop.index));
 return id;}
bool Expander::guard(const Object& t,const Scope& sc,const char* key){
 auto it=t.find(key);if(it==t.end())return true;
 auto text=std::get_if<std::string>(&it->second.data);if(!text){expansion(std::string(key)+" must be a condition string");return false;}
 auto r=evaluate_condition(*text,resolver(sc));if(!r.ok){expansion(std::string(key)+" \""+*text+"\": "+r.message);return false;}return r.value;}
// Fills fields the author left out on a slot child from the recipe's `defaults` (kind entry first, then "*");
// author values win and `layout`/`style` merge key-wise. Mirrors with_slot_defaults in packages/core expander.ts.
static Object with_slot_defaults(const Object& node,const Object* defaults){
 Object out=node;if(!defaults)return out;
 const std::string* kind=as_string(member(node,"kind"));
 const std::string keys[2]={kind?*kind:std::string(),"*"};
 for(const auto& key:keys){
  const Object* set=as_object(member(*defaults,key));if(!set)continue;
  for(const auto& kv:*set){
   auto have=out.find(kv.first);
   if(have==out.end()){out[kv.first]=kv.second;continue;}
   if(kv.first!="layout"&&kv.first!="style")continue;
   const Object* base=as_object(&have->second);const Object* extra=as_object(&kv.second);if(!base||!extra)continue;
   Object merged=*extra;for(const auto& own:*base)merged[own.first]=own.second;
   have->second=JsonValue(std::move(merged));}}
 return out;}
std::vector<Object> Expander::walk_nodes(const JsonValue* list,Scope& sc){
 std::vector<Object> out;if(!list)return out;auto items=as_array(list);if(!items){expansion("children must be a list");return out;}
 for(const auto& entry:*items){
  auto o=as_object(&entry);if(!o){expansion("A template child must be a mapping");return out;}
  if(auto slot=member(*o,"slot")){
   if(!guard(*o,sc,"if")){if(failed())return out;continue;}
   auto name=as_string(slot);if(!name){expansion("slot must name a slot");return out;}
   auto found=sc.slots.find(*name);if(found==sc.slots.end()){expansion("Slot "+*name+" is not declared");return out;}
   const Object* slot_defaults=as_object(member(*o,"defaults"));
   for(const auto& node:found->second)if(auto node_object=as_object(&node))out.push_back(with_slot_defaults(*node_object,slot_defaults));
   continue;}
  auto nodes=template_node(*o,sc,false);if(failed())return out;
  for(auto& node:nodes)out.push_back(std::move(node));}
 return out;}
std::vector<Object> Expander::template_node(const Object& t,Scope& sc,bool root){
 if(!guard(t,sc,"if"))return {};
 if(auto spec_value=member(t,"for")){
  auto spec=as_object(spec_value);auto each=spec?as_string(member(*spec,"each")):nullptr;auto as=spec?as_string(member(*spec,"as")):nullptr;
  const JsonValue* count_value=spec?member(*spec,"count"):nullptr;
  if(!spec||!as||(each!=nullptr)==(count_value!=nullptr)){expansion("for needs {each, as} or {count, as}");return {};}
  if(sc.loops.size()>=3){expansion("for loops nest at most 3 deep");return {};}
  std::vector<JsonValue> items;
  if(each){auto list=sc.props.find(*each);const Array* found=list!=sc.props.end()&&list->second.kind==PropValue::Kind::value?as_array(&list->second.value):nullptr;if(found)items=*found;}
  else{
   // Count loop (section 10.7): the count is a number or a placeholder / {{= expr}} string folded at decode time; the loop variable is the index.
   auto c=plain(*count_value,sc,Mode{},"for.count");if(failed())return {};
   auto n=c.value?std::get_if<double>(&c.value->data):nullptr;
   if(!n||!std::isfinite(*n)||std::floor(*n)!=*n||*n<0){expansion("for.count must resolve to a non-negative integer");return {};}
   if(*n>double(st_.limits.max_sequence_items)){expansion("for.count "+js_number_text(*n)+" exceeds the sequence limit");return {};}
   if(auto cap=as_number(member(*spec,"max")))if(*n>*cap){expansion("for.count "+js_number_text(*n)+" exceeds for.max "+js_number_text(*cap));return {};}
   for(std::size_t i=0;i<std::size_t(*n);i++)items.push_back(JsonValue(double(i)));}
  std::vector<Object> out;
  for(std::size_t index=0;index<items.size();index++){
   sc.loops.push_back(Loop{*as,double(index),double(items.size()),items[index]});auto nodes=build_node(t,sc,root);sc.loops.pop_back();if(failed())return out;
   for(auto& node:nodes)out.push_back(std::move(node));}
  return out;}
 return build_node(t,sc,root);}
JsonValue Expander::draw_items(const JsonValue& list,const Scope& sc,int depth){
 auto items=as_array(&list);if(!items){expansion("draw must be a list");return JsonValue();}if(depth>16){expansion("draw nesting is too deep");return JsonValue();}
 Array out;
 for(const auto& entry:*items){
  auto item=as_object(&entry);if(!item){expansion("A draw item must be a mapping");return JsonValue();}
  if(!guard(*item,sc,"when")){if(failed())return JsonValue();continue;}
  Object built;
  for(const auto& kv:*item){
   if(kv.first=="when")continue;
   if((kv.first=="items"||kv.first=="draw")&&std::holds_alternative<Array>(kv.second.data)){built[kv.first]=draw_items(kv.second,sc,depth+1);if(failed())return JsonValue();continue;}
   Mode mode;mode.draw=true;auto s=plain(kv.second,sc,mode,kv.first);if(failed())return JsonValue();
   if(s.bound){expansion("Unexpected bound value in draw");return JsonValue();}
   if(s.value)built[kv.first]=*s.value;}
  out.push_back(JsonValue(std::move(built)));}
 return JsonValue(std::move(out));}
JsonValue Expander::events_of(const JsonValue& value,const Scope& sc){
 auto events=as_object(&value);if(!events){expansion("events must be a mapping");return JsonValue();}
 Object out;
 for(const auto& kv:*events){
  auto list=as_array(&kv.second);if(!list){expansion("events."+kv.first+" must be a list of actions");return JsonValue();}
  Array actions;
  for(const auto& action:*list){
   if(auto action_object=as_object(&action)){
    auto emit=member(*action_object,"emit");
    if(emit){
     auto name=as_string(emit);bool extra=false;for(const auto& ak:*action_object)if(ak.first!="emit"&&ak.first!="if")extra=true;
     if(!name||extra){expansion("{emit: name} takes only the event name and an optional if condition");return JsonValue();}
     const Array* authored=sc.events?as_array(member(*sc.events,*name)):nullptr;if(!authored)continue;
     // Conditional emit (section 10.9): the condition is AND-combined into the `if` of every spliced action.
     std::optional<std::string> cond;auto if_value=member(*action_object,"if");
     if(if_value){auto if_text=as_string(if_value);if(!if_text){expansion("emit if must be an expression string");return JsonValue();}cond=expression_text(*if_text,sc);if(failed())return JsonValue();}
     for(const auto& a:*authored){
      auto authored_action=as_object(&a);if(!cond||!authored_action){actions.push_back(a);continue;}
      Object copy=*authored_action;std::optional<std::string> own;if(auto own_if=as_string(member(copy,"if")))own=*own_if;
      copy["if"]=JsonValue(*and_expression(cond,own));actions.push_back(JsonValue(std::move(copy)));}
     continue;}
    if(auto cond_text=as_string(member(*action_object,"if"))){
     Object rest=*action_object;rest.erase("if");
     auto s=plain(JsonValue(std::move(rest)),sc,Mode{},"events."+kv.first);if(failed())return JsonValue();
     if(s.bound||!s.value||!std::holds_alternative<Object>(s.value->data)){expansion("Invalid action template");return JsonValue();}
     Object built=std::get<Object>(s.value->data);built["if"]=JsonValue(expression_text(*cond_text,sc));if(failed())return JsonValue();
     actions.push_back(JsonValue(std::move(built)));continue;}}
   auto s=plain(action,sc,Mode{},"events."+kv.first);if(failed())return JsonValue();
   if(s.bound||!s.value){expansion("Invalid action template");return JsonValue();}
   actions.push_back(*s.value);}
  out[kv.first]=JsonValue(std::move(actions));}
 return JsonValue(std::move(out));}
JsonValue Expander::triggers_of(const JsonValue& value,const Scope& sc){
 auto list=as_array(&value);if(!list){expansion("on_change must be a list");return JsonValue();}Array out;
 for(const auto& item:*list){auto trigger=as_object(&item);if(!trigger){expansion("on_change entries must be mappings");return JsonValue();}
  Object fields=*trigger;fields.erase("watch");fields.erase("then");
  auto normalized=plain(JsonValue(std::move(fields)),sc,Mode{},"on_change");
  if(failed())return JsonValue();
  if(normalized.bound||!normalized.value||!as_object(&*normalized.value)){expansion("Invalid change trigger template");return JsonValue();}
  Object built=*as_object(&*normalized.value);
  if(auto watch=as_string(member(*trigger,"watch")))built["watch"]=expression_text(*watch,sc);
  if(auto actions=member(*trigger,"then")){auto events=events_of(Object{{"change",*actions}},sc);if(failed())return JsonValue();built["then"]=*member(*as_object(&events),"change");}
  if(failed())return JsonValue();
  out.emplace_back(std::move(built));}
 return JsonValue(std::move(out));}
std::vector<Object> Expander::build_node(const Object& t,Scope& sc,bool root){
 auto kind=as_string(member(t,"kind"));if(!kind){expansion("A template node needs a kind");return {};}
 auto part_value=as_string(member(t,"part"));std::string part;
 if(part_value)part=*part_value;else if(root)part="root";else{expansion("Template node of kind "+*kind+" needs a part");return {};}
 if(++st_.expanded>st_.limits.max_expanded_nodes){
  std::vector<std::pair<std::string,std::pair<std::string,std::size_t>>> ranked(st_.node_counts.begin(),st_.node_counts.end());
  std::stable_sort(ranked.begin(),ranked.end(),[](const auto& a,const auto& b){return a.second.second>b.second.second;});
  std::string largest;for(std::size_t i=0;i<ranked.size()&&i<3;i++){if(i)largest+=", ";largest+=ranked[i].first+" ("+ranked[i].second.first+") "+std::to_string(ranked[i].second.second);}
  raise("limit_exceeded","Component expansion node budget exceeded ("+std::to_string(st_.limits.max_expanded_nodes)+" nodes per screen); largest: "+largest);return {};}
 {auto& entry=st_.node_counts[sc.owner];if(entry.second==0)entry.first=string(member(*sc.def,"kind"));entry.second++;}
 std::string child_error;const Object* child_def=find_def(st_,*kind,child_error);if(!child_error.empty()){raise("invalid_config",child_error);return {};}
 const Object* child_slots=child_def?as_object(member(*child_def,"slots")):nullptr;const Object* child_props=child_def?as_object(member(*child_def,"props")):nullptr;
 Object out;out["kind"]=JsonValue(*kind);out["id"]=JsonValue(node_id(sc,part,root));std::map<std::string,std::string> bindings;std::optional<std::string> visible_when,enabled_when;
 for(const auto& kv:t){
  const std::string& key=kv.first;const JsonValue& value=kv.second;
  if(skip_template_keys().count(key)||key=="id"||key=="style")continue;
  if(key=="children"||(child_slots&&child_slots->count(key))){auto nodes=walk_nodes(&value,sc);if(failed())return {};if(!nodes.empty()||key!="children"){Array list;for(auto& n:nodes)list.push_back(JsonValue(std::move(n)));out[key]=JsonValue(std::move(list));}continue;}
  if(key=="draw"&&*kind=="canvas"){out["draw"]=draw_items(value,sc,0);if(failed())return {};continue;}
  if(key=="on_change"){out[key]=triggers_of(value,sc);if(failed())return {};continue;}
  if(key=="events"){out["events"]=events_of(value,sc);if(failed())return {};continue;}
  if(key=="bindings"){auto b=as_object(&value);if(!b){expansion("bindings must be a mapping");return {};}for(const auto& bk:*b){auto text=as_string(&bk.second);if(!text){expansion("bindings."+bk.first+" must be an expression string");return {};}bindings[bk.first]=expression_text(*text,sc);if(failed())return {};}continue;}
  if(key=="visible_when"||key=="enabled_when"){auto text=as_string(&value);if(!text){expansion(key+" must be an expression string");return {};}auto replaced=expression_text(*text,sc);if(failed())return {};if(key=="visible_when")visible_when=replaced;else enabled_when=replaced;continue;}
  const JsonValue* prop_def=nullptr;if(child_props)prop_def=member(*child_props,key);auto prop_object=as_object(prop_def);
  Mode mode;mode.mappable=child_def?(prop_object&&is_true(member(*prop_object,"bindable"))):(key=="text"||key=="value"||key=="selected_key");
  auto prop_type=prop_object?as_string(member(*prop_object,"type")):nullptr;mode.text=key=="text"||(prop_type&&(*prop_type=="text"||*prop_type=="string"));
  auto s=plain(value,sc,mode,key);if(failed())return {};
  if(s.bound){if(bindings.count(key)){expansion("Both a binding and a bound prop set "+key);return {};}bindings[key]=*s.bound;}
  else if(s.value)out[key]=*s.value;}
 if(visible_when)out["visible_when"]=JsonValue(*visible_when);
 if(enabled_when)out["enabled_when"]=JsonValue(*enabled_when);
 if(root){merge_author(out,bindings,sc);if(failed())return {};}
 if(!bindings.empty()){Object b;for(const auto& kv:bindings)b[kv.first]=JsonValue(kv.second);out["bindings"]=JsonValue(std::move(b));}
 Array meta{JsonValue(sc.pointer),JsonValue(),JsonValue()};
 if(child_def){meta[1]=JsonValue(double(sc.level+1));meta.push_back(JsonValue(sc.owner));}else{st_.origins.push_back(origin_for(sc,part));meta[2]=JsonValue(double(st_.origins.size()-1));}
 out[kMetaKey]=JsonValue(std::move(meta));
 std::vector<Object> result;result.push_back(std::move(out));return result;}
/** Author common fields land on the root generated node. */
void Expander::merge_author(Object& out,std::map<std::string,std::string>& bindings,const Scope& sc){
 const Object& use=*sc.use;
 if(auto layout=member(use,"layout")){auto authored=as_object(layout);if(!authored){bad("layout must be a mapping",sc.pointer);return;}Object merged;if(auto existing=as_object(member(out,"layout")))merged=*existing;for(const auto& kv:*authored)merged[kv.first]=kv.second;out["layout"]=JsonValue(std::move(merged));}
 if(auto style=member(use,"style"))out["style"]=*style;
 const Object* def_a11y=as_object(member(*sc.def,"a11y"));
 const PropValue* label_prop=nullptr;if(def_a11y)if(auto label_from=as_string(member(*def_a11y,"label_from"))){auto it=sc.props.find(*label_from);if(it!=sc.props.end())label_prop=&it->second;}
 Object a11y;if(auto existing=as_object(member(out,"a11y")))a11y=*existing;if(auto authored=as_object(member(use,"a11y")))for(const auto& kv:*authored)a11y[kv.first]=kv.second;
 if(!a11y.count("label")&&label_prop&&label_prop->kind==PropValue::Kind::value&&std::holds_alternative<std::string>(label_prop->value.data))a11y["label"]=label_prop->value;
 if(def_a11y)if(auto role=as_string(member(*def_a11y,"role")))if(!a11y.count("role"))a11y["role"]=JsonValue(*role);
 if(def_a11y&&is_true(member(*def_a11y,"label_required"))&&!a11y.count("label")){bad(sc.kind+" requires a11y.label",sc.pointer);return;}
 if(!a11y.empty())out["a11y"]=JsonValue(std::move(a11y));
 if(auto extensions=member(use,"extensions"))out["extensions"]=*extensions;
 if(auto animate=member(use,"animate"))out["animate"]=*animate;
 if(auto authored=member(use,"on_change")){auto list=as_array(authored);if(!list){bad("on_change must be a list",sc.pointer);return;}Array merged;if(auto existing=as_array(member(out,"on_change")))merged=*existing;merged.insert(merged.end(),list->begin(),list->end());out["on_change"]=std::move(merged);}
 auto combine=[&](const char* key){auto own=as_string(member(use,key));if(!own)return;std::optional<std::string> mine=*own,existing;if(auto current=as_string(member(out,key)))existing=*current;auto combined=and_expression(mine,existing);if(combined)out[key]=JsonValue(*combined);};
 combine("visible_when");combine("enabled_when");
 // Layout gives bindings.visible precedence over visible_when. A template's
 // dismissal binding must still respect the caller's visibility condition.
 // Keep visible_when intact for the short-display status badge.
 const auto* authored_bindings=as_object(member(use,"bindings"));
 if(auto visible=bindings.find("visible");visible!=bindings.end() &&
    !(authored_bindings && authored_bindings->count("visible"))){
  if(auto gate=as_string(member(use,"visible_when")))
   visible->second=*and_expression(*gate,visible->second);
 }
 if(auto authored=as_object(member(use,"bindings"))){
  for(const auto& kv:*authored){
   auto prop=sc.props.find(kv.first);if(prop!=sc.props.end()&&prop->second.kind==PropValue::Kind::bound)continue;
   auto text=as_string(&kv.second);if(!text){bad("bindings."+kv.first+" must be an expression string",sc.pointer);return;}
   if(kv.first=="visible"||kv.first=="enabled"){std::optional<std::string> existing;auto it=bindings.find(kv.first);if(it!=bindings.end())existing=it->second;auto combined=and_expression(*text,existing);if(combined)bindings[kv.first]=*combined;continue;}
   if(bindings.count(kv.first)){bad("bindings."+kv.first+" conflicts with the "+sc.kind+" template",sc.pointer);return;}
   bindings[kv.first]=*text;}}}

/* ---- entry point ---------------------------------------------------------------------------------------------------------------- */
PartStyle part_style_of(const Object& style){
 PartStyle out;
 auto text=[&](const char* key,std::optional<std::string>& target){if(auto s=as_string(member(style,key)))target=*s;};
 text("background",out.background);text("foreground",out.foreground);text("border_color",out.border_color);text("text_role",out.text_role);
 auto length=[&](const char* key,std::optional<PartLength>& target){auto v=member(style,key);if(!v)return;PartLength len;if(auto n=as_number(v)){len.value=*n;target=len;}else if(auto s=as_string(v)){len.is_token=true;len.token=*s;target=len;}};
 length("border_width",out.border_width);length("radius",out.radius);
 if(auto n=as_number(member(style,"opacity")))out.opacity=*n;
 return out;}
bool Expander::build_scope(const Object& use,const std::string& pointer,std::size_t level,const Object& def,Scope& sc){
 const std::string kind=string(member(def,"kind"));const Limits& limits=st_.limits;
 auto id_value=as_string(member(use,"id"));if(!id_value||id_value->empty()){bad("Missing id",pointer);return false;}const std::string id=*id_value;
 const Object* props_def=as_object(member(def,"props"));const Object* slots_def=as_object(member(def,"slots"));const Object* state_def=as_object(member(def,"state"));
 const Object* variants_def=as_object(member(def,"variants"));const Object* sizes_def=as_object(member(def,"sizes"));const Object* events_def=as_object(member(def,"events"));
 std::set<std::string> allowed(base_fields().begin(),base_fields().end());allowed.insert(kMetaKey);if(variants_def)allowed.insert("variant");if(sizes_def)allowed.insert("size");
 if(auto common=as_array(member(def,"common")))for(const auto& c:*common)if(auto s=as_string(&c))if(*s=="density"||*s=="color")allowed.insert(*s);
 if(props_def)for(const auto& kv:*props_def)allowed.insert(kv.first);
 if(slots_def)for(const auto& kv:*slots_def)allowed.insert(kv.first);
 for(const auto& kv:use)if(!allowed.count(kv.first)){raise("unknown_field","Unknown field "+kv.first+" on "+kind,pointer);return false;}
 static const Object none;
 const Object* bindings=&none;if(auto b=member(use,"bindings")){bindings=as_object(b);if(!bindings){bad("bindings must be a mapping",pointer);return false;}}
 const Object* events=&none;if(auto e=member(use,"events")){events=as_object(e);if(!events){bad("events must be a mapping",pointer);return false;}}
 for(const auto& kv:*events){if(!events_def||!events_def->count(kv.first)){bad(kind+" has no event "+kv.first,pointer);return false;}if(!as_array(&kv.second)){bad("events."+kv.first+" must be a list of actions",pointer);return false;}}
 sc.kind=kind;sc.id=id;sc.owner=id;{auto use_meta=member(use,kMetaKey);auto meta_array=as_array(use_meta);if(meta_array&&meta_array->size()>=4)if(auto owner=std::get_if<std::string>(&(*meta_array)[3].data))sc.owner=*owner;}sc.def=&def;sc.pointer=pointer;sc.level=level;sc.use=&use;sc.events=events;
 auto enum_row_locals=[&](const std::string& name,const Object& prop,const std::string& chosen){
  auto values=as_object(member(prop,"values"));if(!values)return;auto row=as_object(member(*values,chosen));if(!row)return;
  for(const auto& kv:*row)if(kv.first!="doc")sc.locals[name+"_"+kv.first]=kv.second;};
 if(props_def)for(const auto& kv:*props_def){
  const std::string& name=kv.first;auto prop=as_object(&kv.second);const std::string where=kind+"."+name;auto bound=member(*bindings,name);auto authored=member(use,name);
  if(bound){
   if(!is_true(member(*prop,"bindable"))){bad(where+" cannot be bound",pointer);return false;}if(authored){bad(where+" is both set and bound",pointer);return false;}
   auto text=as_string(bound);if(!text||text->find_first_not_of(" \t\r\n")==std::string::npos||utf16_length(*text)>limits.max_string_bytes){bad("bindings."+name+" must be an expression string",pointer);return false;}
   PropValue value;value.kind=PropValue::Kind::bound;value.expression=*text;sc.props[name]=std::move(value);continue;}
  if(authored){
   auto checked=check_value(*prop,*authored,where,def);if(failed())return false;
   PropValue value;value.kind=PropValue::Kind::value;value.value=checked;sc.props[name]=value;
   if(string(member(*prop,"type"))=="enum")if(auto chosen=as_string(&checked))enum_row_locals(name,*prop,*chosen);
   continue;}
  if(is_true(member(*prop,"required"))){bad(where+" is required",pointer);return false;}
  PropValue value;
  if(auto d=member(*prop,"default")){value.kind=PropValue::Kind::value;value.value=*d;if(string(member(*prop,"type"))=="enum")if(auto chosen=as_string(d))enum_row_locals(name,*prop,*chosen);}
  sc.props[name]=std::move(value);}
 for(const auto& kv:*bindings){
  static const char* const kPrimitiveBindings[]={"text","value","visible","enabled","selected_key","items","grow","shrink","basis","width","height","min_width","max_width","min_height","max_height","gap"};const NameSet primitive_bindings=name_set(kPrimitiveBindings);
  if((!props_def||!props_def->count(kv.first))&&!primitive_bindings.count(kv.first)){bad("Unknown binding "+kv.first+" on "+kind,pointer);return false;}}
 auto section=[&](const char* name,const Object* s)->std::optional<std::string>{
  if(!s)return std::nullopt;
  const char* key=std::string(name)=="variants"?"variant":"size";
  auto default_name=as_string(member(*s,"default"));auto values=as_object(member(*s,"values"));auto given=member(use,key);const std::string* chosen=given?as_string(given):default_name;
  if(!chosen||!values->count(*chosen)){std::vector<std::string> names;for(const auto& kv:*values)names.push_back(kv.first);bad(std::string(key)+" must be one of "+join(names,", "),pointer);return std::nullopt;}
  sc.locals[key]=JsonValue(*chosen);if(auto row=as_object(member(*values,*chosen)))for(const auto& kv:*row)if(kv.first!="doc")sc.locals[std::string(key)+"_"+kv.first]=kv.second;
  return *chosen;};
 sc.variant=section("variants",variants_def);if(failed())return false;section("sizes",sizes_def);if(failed())return false;
 for(const char* key:{"density","color"})if(auto v=member(use,key)){if(!as_string(v)&&!as_number(v)){bad(std::string(key)+" must be text or a number",pointer);return false;}sc.locals[key]=*v;}
 if(slots_def)for(const auto& kv:*slots_def){
  const std::string& name=kv.first;auto list_value=member(use,name);std::vector<JsonValue>& slot=sc.slots[name];if(!list_value)continue;
  auto list=as_array(list_value);bool valid=list!=nullptr;if(valid)for(const auto& n:*list)if(!as_object(&n))valid=false;
  if(!valid){bad(name+" must be a list of nodes",pointer);return false;}
  double cap=double(limits.max_nodes);if(auto slot_def=as_object(&kv.second))if(auto m=as_number(member(*slot_def,"max_items")))cap=std::min(*m,cap);
  if(double(list->size())>cap){bad(name+" accepts at most "+js_number_text(cap)+" nodes",pointer);return false;}
  for(std::size_t i=0;i<list->size();i++){
   JsonValue copy=(*list)[i];auto& object_copy=std::get<Object>(copy.data);
   if(!object_copy.count(kMetaKey))object_copy[kMetaKey]=JsonValue(Array{JsonValue(pointer+"/"+name+"/"+std::to_string(i)),JsonValue(),JsonValue()});
   slot.push_back(std::move(copy));}}
 // state entries
 if(state_def)for(const auto& kv:*state_def){
  const std::string& name=kv.first;auto s=as_object(&kv.second);const std::string scope=string(member(*s,"scope"));
  const std::string auto_key=id+"."+name;std::string key=auto_key;bool author_key=false;
  if(auto key_template=as_string(member(*s,"key"))){
   auto refs=scan_or_fail(*key_template);if(failed())return false;std::string out;std::size_t at=0;auto resolve_ref=resolver(sc);
   for(const auto& ref:refs){
    out+=key_template->substr(at,ref.start-at);
    if(ref.filter=="auto"){auto p=sc.props.find(ref.path[0]);if(p!=sc.props.end()&&p->second.kind==PropValue::Kind::value&&std::holds_alternative<std::string>(p->second.value.data)){out+=std::get<std::string>(p->second.value.data);author_key=true;}else out+=auto_key;}
    else{auto r=resolve_ref(ref);std::optional<std::string> text;if(r.kind==Resolved::Kind::value)text=plain_text(r.value);if(!text){bad("State key of "+name+" is not resolvable",pointer);return false;}out+=*text;}
    at=ref.end;}
   key=out+key_template->substr(at);}
  const std::string lookup=scope+"."+key;auto parsed=parse_binding(lookup,limits);
  if(!parsed.ok||parsed.value.kind!=BindingExpression::Kind::lookup){bad("State key \""+key+"\" is not addressable from expressions; use an id of letters, digits and underscores ("+kind+" "+id+")",pointer);return false;}
  // The registry default seeds the key even when the author named it (section 10.8); the first component to declare a key wins and screen-level defaults override.
  std::optional<JsonValue> default_value;
  if(auto default_template=member(*s,"default")){auto d=plain(*default_template,sc,Mode{},"state."+name);if(failed())return false;if(d.value&&!d.bound)default_value=*d.value;}
  (void)author_key;
  StateEntry entry{scope,key,lookup,is_true(member(*s,"per_item")),default_value};
  sc.state[name]=entry;
  if(!entry.per_item)seed_default(scope,key,default_value);}
 // instance part styles (registry defaults with the variant merged and placeholders substituted)
 sc.parts=std::make_shared<std::map<std::string,PartStyle>>();
 if(auto parts_def=as_object(member(def,"parts")))for(const auto& kv:*parts_def){
  const std::string& name=kv.first;auto part=as_object(&kv.second);Object merged;
  if(part){if(auto defaults=as_object(member(*part,"defaults")))merged=*defaults;
   if(sc.variant)if(auto variants=as_object(member(*part,"variants")))if(auto chosen=as_object(member(*variants,*sc.variant)))for(const auto& pk:*chosen)merged[pk.first]=pk.second;}
  Object style;
  for(const auto& pk:merged){auto s=plain(pk.second,sc,Mode{},"parts."+name+"."+pk.first);if(failed())return false;if(s.bound){expansion("parts."+name+"."+pk.first+" cannot use a bound prop");return false;}if(s.value)style[pk.first]=*s.value;}
  (*sc.parts)[name]=part_style_of(style);}
 return true;}
}
NodeMeta node_meta(const ExpansionState& state,const JsonValue& node){
 NodeMeta meta;auto o=std::get_if<Object>(&node.data);if(!o)return meta;auto it=o->find(kMetaKey);if(it==o->end())return meta;
 auto a=std::get_if<Array>(&it->second.data);if(!a||a->size()<3)return meta;
 if(auto p=std::get_if<std::string>(&(*a)[0].data))meta.pointer=*p;
 if(auto level=std::get_if<double>(&(*a)[1].data))meta.level=std::size_t(*level);
 if(auto origin=std::get_if<double>(&(*a)[2].data)){std::size_t index=std::size_t(*origin);if(index<state.origins.size())meta.origin=state.origins[index];}
 return meta;}
Result<JsonValue> expand_component(const JsonValue& use_value,const std::string& pointer,std::size_t level,ExpansionState& st){
 auto fail=[&](const char* code,std::string message,const std::string& at){ScError e=sc_error(code,std::move(message));e.details["content_pointer"]=JsonValue(at);return Result<JsonValue>::failure(std::move(e));};
 auto use=std::get_if<Object>(&use_value.data);auto kind=use?as_string(member(*use,"kind")):nullptr;
 std::string error;const Object* def=kind?find_def(st,*kind,error):nullptr;
 if(!def){if(!error.empty())return fail("invalid_config",error,pointer);return fail("invalid_content","Unknown primitive kind",pointer);}
 if(level>st.limits.max_expansion_depth)return fail("limit_exceeded","Component expansion is nested too deeply",pointer);
 Expander expander(st);Scope scope;
 auto finish=[&]()->std::optional<Result<JsonValue>>{
  if(!expander.problem)return std::nullopt;
  const Problem& p=*expander.problem;std::string id;if(auto s=as_string(member(*use,"id")))id=*s;
  std::string message=*kind+" "+id+": "+p.message;auto at=message.find("  ");if(at!=std::string::npos)message.replace(at,2," ");
  return fail(p.code.c_str(),std::move(message),p.pointer?*p.pointer:pointer);};
 if(!expander.build_scope(*use,pointer,level,*def,scope)){if(auto r=finish())return *r;return fail("expansion_error","Component scope could not be built",pointer);}
 auto expand=as_object(member(*def,"expand"));
 auto nodes=expander.template_node(*expand,scope,true);
 if(auto r=finish())return *r;
 if(nodes.size()!=1)return fail("expansion_error","Template of "+string(member(*def,"kind"))+" did not produce exactly one root node",pointer);
 return Result<JsonValue>::success(JsonValue(std::move(nodes[0])));}
}
