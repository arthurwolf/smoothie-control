#include "internal.hpp"
#include "gesture_context.hpp"
#include <smoothie_control/press_recognizer.hpp>
#include <iomanip>
#include <locale>
#include <sstream>
namespace smoothie_control {
namespace {
using namespace detail;
const std::array<std::string,8> BUTTON_NAMES={"back","down","enter","left","next","previous","right","up"};
const std::array<std::string,21> ACTION_NAMES={"none","home","history_back","previous_screen","favorites","context_menu","item_help","gesture_help","fine_coarse","reset_default","revert_edit","first","last","machine_controls","brightness","parent","open_screen","run_macro","increment","brightness_presets","reorder"};
// Only used on the small, validated preference trees constructed below. Never
// interpolate paths or labels into executable bindings or YAML syntax.
std::string preference_json(const JsonValue& value){
 if(const auto text=std::get_if<std::string>(&value.data)){
  const char* hex="0123456789abcdef";std::string out="\"";
  for(unsigned char c:*text){if(c=='"'||c=='\\'){out+='\\';out+=char(c);}else if(c<32){out+="\\u00";out+=hex[c>>4];out+=hex[c&15];}else out+=char(c);}return out+'"';
 }
 if(const auto number=std::get_if<double>(&value.data)){std::ostringstream out;out.imbue(std::locale::classic());out<<std::setprecision(17)<<*number;return out.str();}
 if(const auto values=std::get_if<JsonValue::Array>(&value.data)){std::string out="[";for(const auto& item:*values){if(out.size()>1)out+=',';out+=preference_json(item);}return out+']';}
 if(const auto fields=std::get_if<JsonValue::Object>(&value.data)){std::string out="{";for(const auto& field:*fields){if(out.size()>1)out+=',';out+=preference_json(JsonValue(field.first))+':'+preference_json(field.second);}return out+'}';}
 return "null";
}
Result<Bytes> preference_bytes(const JsonValue& value){
 const auto text=preference_json(value);
 if(text.size()>16384)return Result<Bytes>::failure(sc_error("limit_exceeded","Button preferences exceed the storage record limit"));
 return Result<Bytes>::success(Bytes(text.begin(),text.end()));
}
bool action(const JsonValue& value,GestureAction& result){
 const auto fields=object(value);if(!fields)return false;
 const auto kind=string(field(*fields,"kind"));const auto found=std::find(ACTION_NAMES.begin(),ACTION_NAMES.end(),kind);if(found==ACTION_NAMES.end())return false;
 result.kind=static_cast<GestureAction::Kind>(found-ACTION_NAMES.begin());
 using K=GestureAction::Kind;if(result.kind<K::parent)return fields->size()==1;
 if(result.kind==K::reorder){const auto operation=string(field(*fields,"operation"));using O=GestureAction::ReorderOperation;if(operation=="open")result.reorder_operation=O::open;else if(operation=="select")result.reorder_operation=O::select;else if(operation=="move_up")result.reorder_operation=O::move_up;else if(operation=="move_down")result.reorder_operation=O::move_down;else if(operation=="save")result.reorder_operation=O::save;else if(operation=="cancel")result.reorder_operation=O::cancel;else return false;if(result.reorder_operation==O::select){if(fields->size()!=3)return false;result.reorder_id=string(field(*fields,"id"));}else if(fields->size()!=2)return false;return validate_gesture_action(result);}
 if(fields->size()!=2)return false;
 if(result.kind==K::parent){const auto v=field(*fields,"levels");const auto n=v?std::get_if<double>(&v->data):nullptr;if(!n||!std::isfinite(*n)||std::floor(*n)!=*n||*n<1||*n>32)return false;result.levels=unsigned(*n);return true;}
 if(result.kind==K::open_screen){result.path=string(field(*fields,"path"));if(result.path.empty()||result.path.size()>256)return false;for(unsigned char c:result.path)if(c<=32||c==127||c=='\\'||c==':'||c=='?'||c=='#'||c=='%')return false;return normalize_content_path(result.path).ok;}
 if(result.kind==K::run_macro){result.macro_id=string(field(*fields,"macro_id"));if(result.macro_id.empty()||result.macro_id.size()>96)return false;return std::all_of(result.macro_id.begin(),result.macro_id.end(),[](unsigned char c){return(c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-';});}
 if(result.kind==K::increment){const auto v=field(*fields,"value");const auto n=v?std::get_if<double>(&v->data):nullptr;if(!n||!std::isfinite(*n)||*n<=0||*n>1e9)return false;result.value=*n;return true;}
 const auto v=field(*fields,"values");const auto values=v?std::get_if<Array>(&v->data):nullptr;if(!values||values->empty()||values->size()>16)return false;
 for(const auto& item:*values){const auto n=std::get_if<double>(&item.data);if(!n||!std::isfinite(*n)||*n<0||*n>100)return false;result.values.push_back(*n);}return true;
}
}
JsonValue encode_gesture_action(const GestureAction& descriptor){
 using namespace detail;using K=GestureAction::Kind;
 const auto index=static_cast<std::size_t>(descriptor.kind);
 Object fields{{"kind",index<ACTION_NAMES.size()?ACTION_NAMES[index]:"__invalid_enum"}};
 switch(descriptor.kind){
 case K::parent:fields["levels"]=double(descriptor.levels);break;
 case K::open_screen:fields["path"]=descriptor.path;break;
 case K::run_macro:fields["macro_id"]=descriptor.macro_id;break;
 case K::increment:fields["value"]=descriptor.value;break;
 case K::reorder:{using O=GestureAction::ReorderOperation;const char* operations[]={"open","select","move_up","move_down","save","cancel"};fields["operation"]=operations[std::size_t(descriptor.reorder_operation)];if(descriptor.reorder_operation==O::select)fields["id"]=descriptor.reorder_id;break;}
 case K::brightness_presets:{Array values;for(double value:descriptor.values)values.emplace_back(value);fields["values"]=std::move(values);break;}
 default:break;
 }
 return JsonValue(std::move(fields));
}
Result<GestureAction> decode_gesture_action(const JsonValue& value){
 GestureAction result;if(!action(value,result))return Result<GestureAction>::failure(sc_error("invalid_content","Invalid gesture action"));
 return Result<GestureAction>::success(std::move(result));
}
Result<GestureConfiguration> decode_gesture_configuration(const JsonValue& value){
 using namespace detail;using Output=Result<GestureConfiguration>;
 auto invalid=[](){return Output::failure(sc_error("gesture_settings_invalid","Invalid or unsupported button preferences"));};
 const auto fields=object(value);if(!fields||fields->size()!=4||number(field(*fields,"version"))!=1)return invalid();
 const auto long_value=field(*fields,"long_ms"),gap_value=field(*fields,"gap_ms");
 const auto long_ms=long_value?std::get_if<double>(&long_value->data):nullptr,gap_ms=gap_value?std::get_if<double>(&gap_value->data):nullptr;
 if(!long_ms||!gap_ms)return invalid();
 GestureConfiguration result;result.timing={*long_ms,*gap_ms};PressRecognizer timing;if(!timing.configure(result.timing))return invalid();
 const auto bindings_value=field(*fields,"bindings");const auto bindings=bindings_value?object(*bindings_value):nullptr;if(!bindings)return invalid();
 for(const auto& entry:*bindings){const auto button=std::find(BUTTON_NAMES.begin(),BUTTON_NAMES.end(),entry.first);const auto gestures=object(entry.second);if(button==BUTTON_NAMES.end()||!gestures)return invalid();auto& output=result.bindings[static_cast<PressButton>(button-BUTTON_NAMES.begin())];
  for(const auto& binding:*gestures){PressGesture gesture;if(binding.first=="long")gesture=PressGesture::long_press;else if(binding.first=="double")gesture=PressGesture::double_click;else if(binding.first=="triple")gesture=PressGesture::triple;else return invalid();GestureAction descriptor;if(!action(binding.second,descriptor))return invalid();output.emplace(gesture,std::move(descriptor));}
 }
 return Output::success(std::move(result));
}
Result<FavoriteConfiguration> decode_favorite_configuration(const JsonValue& value){
 using Output=Result<FavoriteConfiguration>;auto invalid=[](){return Output::failure(sc_error("favorites_invalid","Invalid or unsupported favorites configuration"));};
 const auto fields=object(value);if(!fields||fields->size()!=2||number(field(*fields,"version"))!=1)return invalid();
 const auto entries_value=field(*fields,"entries");const auto entries=entries_value?array(*entries_value):nullptr;if(!entries||entries->size()>32)return invalid();
 FavoriteConfiguration result;
 for(const auto& entry:*entries){
  const auto item=object(entry);if(!item||item->size()!=3)return invalid();
  FavoriteEntry parsed;parsed.id=string(field(*item,"id"));parsed.label=string(field(*item,"label"));const auto command=field(*item,"action");if(!command||!action(*command,parsed.action))return invalid();
  result.entries.push_back(std::move(parsed));
 }
 return validate_favorite_configuration(result)?Output::success(std::move(result)):invalid();
}
Result<Bytes> encode_gesture_configuration(const GestureConfiguration& value){
 auto invalid=[](){return Result<Bytes>::failure(sc_error("gesture_settings_invalid","Invalid button preferences draft"));};
 if(value.version!=1)return invalid();
 PressRecognizer timing;if(!timing.configure(value.timing))return invalid();
 JsonValue::Object bindings;
 for(const auto& button:value.bindings){
  if(std::size_t(button.first)>=BUTTON_NAMES.size())return invalid();
  JsonValue::Object gestures;
  for(const auto& binding:button.second){
   const auto gesture=std::size_t(binding.first);
   if(gesture<1||gesture>3||!validate_gesture_action(binding.second))return invalid();
   const char* names[]={"single","long","double","triple"};gestures[names[gesture]]=encode_gesture_action(binding.second);
  }
  bindings[BUTTON_NAMES[std::size_t(button.first)]]=std::move(gestures);
 }
 JsonValue document=JsonValue::Object{{"version",1.0},{"long_ms",value.timing.long_ms},{"gap_ms",value.timing.gap_ms},{"bindings",std::move(bindings)}};
 auto decoded=decode_gesture_configuration(document);return decoded.ok?preference_bytes(document):Result<Bytes>::failure(decoded.error);
}
Result<Bytes> encode_favorite_configuration(const FavoriteConfiguration& value){
 if(!validate_favorite_configuration(value))return Result<Bytes>::failure(sc_error("favorites_invalid","Invalid favorites draft"));
 JsonValue::Array entries;
 for(const auto& entry:value.entries)entries.emplace_back(JsonValue::Object{{"id",entry.id},{"label",entry.label},{"action",encode_gesture_action(entry.action)}});
 JsonValue document=JsonValue::Object{{"version",1.0},{"entries",std::move(entries)}};
 auto decoded=decode_favorite_configuration(document);return decoded.ok?preference_bytes(document):Result<Bytes>::failure(decoded.error);
}
JsonValue::Array gesture_action_catalogue(){
 static_assert(ACTION_NAMES.size()==detail::GESTURE_ACTION_LABELS.size(),"Gesture names and titles must stay aligned");
 JsonValue::Array rows;
 for(std::size_t index=0;index<ACTION_NAMES.size();++index)
  rows.emplace_back(JsonValue::Object{{"key",ACTION_NAMES[index]},{"text",detail::GESTURE_ACTION_LABELS[index]}});
 return rows;
}
JsonValue::Array describe_gesture_macros(const ScreenDefinition& screen,const Limits& limits){
 using namespace detail;
 JsonValue::Array rows;
 const auto extension=screen.extensions.find("smoothie:gestures");
 const auto fields=extension==screen.extensions.end()?nullptr:object(extension->second);
 const auto value=fields?field(*fields,"macros"):nullptr;
 const auto macros=value?object(*value):nullptr;
 if(!macros)return rows;
 for(const auto& entry:*macros){
  GestureAction descriptor;descriptor.kind=GestureAction::Kind::run_macro;descriptor.macro_id=entry.first;
  if(!validate_gesture_action(descriptor)||!decode_actions(&entry.second,limits).ok)continue;
  rows.emplace_back(Object{{"key",entry.first},{"text",entry.first}});
 }
 return rows;
}
std::string gesture_binding_key(PressButton button,PressGesture gesture){
 const auto b=std::size_t(button),g=std::size_t(gesture);
 static const char* gestures[]={"single","long","double","triple"};
 if(b>=BUTTON_NAMES.size()||g==0||g>=4)return {};
 return BUTTON_NAMES[b]+"-"+gestures[g];
}
Result<JsonValue::Array> describe_gesture_bindings(const GestureConfiguration& configuration,bool has_back){
 const auto valid=encode_gesture_configuration(configuration);
 if(!valid.ok)return Result<JsonValue::Array>::failure(valid.error);
 return Result<JsonValue::Array>::success(detail::gesture_help_rows(configuration,has_back));
}
}
