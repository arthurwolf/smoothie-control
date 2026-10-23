#include "internal.hpp"
#include <smoothie_control/press_recognizer.hpp>
namespace smoothie_control {
namespace {
using namespace detail;
const std::array<std::string,8> BUTTON_NAMES={"back","down","enter","left","next","previous","right","up"};
const std::array<std::string,20> ACTION_NAMES={"none","home","history_back","previous_screen","favorites","context_menu","item_help","gesture_help","fine_coarse","reset_default","revert_edit","first","last","machine_controls","brightness","parent","open_screen","run_macro","increment","brightness_presets"};
bool action(const JsonValue& value,GestureAction& result){
 const auto fields=object(value);if(!fields)return false;
 const auto kind=string(field(*fields,"kind"));const auto found=std::find(ACTION_NAMES.begin(),ACTION_NAMES.end(),kind);if(found==ACTION_NAMES.end())return false;
 result.kind=static_cast<GestureAction::Kind>(found-ACTION_NAMES.begin());
 using K=GestureAction::Kind;if(result.kind<K::parent)return fields->size()==1;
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
 if(!long_ms||!gap_ms)return invalid();GestureConfiguration result;result.timing={*long_ms,*gap_ms};PressRecognizer timing;if(!timing.configure(result.timing))return invalid();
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
}
