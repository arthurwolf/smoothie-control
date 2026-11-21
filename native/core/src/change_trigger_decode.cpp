#include "internal.hpp"
// Change trigger decoding, validation and JSON projection (components-v0.1 section 10.4). Kept apart from the runtime
// settling in change_triggers.cpp so the screen compiler (sc_compiler) does not link the layout engine.
namespace smoothie_control::detail {
namespace {
std::size_t count(const NodeDefinition& node){std::size_t total=node.on_change.size();for(const auto& child:node.children)total+=count(child);return total;}
}
Result<BindingExpression> trigger_expression(const std::string& text,const Limits& limits,bool require_dependency){
 auto parsed=parse_binding(text,limits);if(!parsed.ok)return parsed;
 auto paths=dependencies(parsed.value);if(require_dependency&&paths.empty())return Result<BindingExpression>::failure(sc_error("invalid_binding","Change trigger watch requires a state, machine or capability dependency"));
 for(const auto& path:paths)if(path=="time"||path.rfind("time.",0)==0)return Result<BindingExpression>::failure(sc_error("invalid_binding","Change trigger expressions cannot depend on time"));
 return parsed;
}
std::size_t count_tree_triggers(const NodeDefinition& node){return count(node);}
Result<std::vector<ChangeTrigger>> decode_change_triggers(const JsonValue* value,const Limits& limits){
 using Output=Result<std::vector<ChangeTrigger>>;if(!value)return Output::success({});auto list=array(*value);if(!list||list->size()>32)return Output::failure(sc_error("limit_exceeded","on_change must contain at most 32 triggers"));std::vector<ChangeTrigger> out;std::set<std::string> ids;
 for(const auto& item:*list){Fields fields(item,{"id","watch","initial","then"},"on_change");ChangeTrigger trigger;trigger.id=fields.text("id",true);trigger.watch=fields.text("watch",true);trigger.initial=fields.flag("initial");if(!ids.insert(trigger.id).second)fields.reject("invalid_content","Duplicate change trigger id "+trigger.id);auto parsed=trigger_expression(trigger.watch,limits,true);if(!parsed.ok)return Output::failure(parsed.error);if(!fields.get("then"))fields.reject("invalid_content","Change trigger requires then actions");auto actions=decode_actions(fields.get("then"),limits);if(!actions.ok)return Output::failure(actions.error);if(actions.value.size()>16)return Output::failure(sc_error("limit_exceeded","Change trigger allows at most 16 actions"));for(const auto& a:actions.value){if(a.kind!=Action::Kind::set_state)return Output::failure(sc_error("permission_denied","Change triggers allow only local set_state actions"));for(const auto& expression:{a.condition,a.value_expr})if(expression){auto valid=trigger_expression(*expression,limits,false);if(!valid.ok)return Output::failure(valid.error);}}trigger.then=std::move(actions.value);if(fields.error())return Output::failure(*fields.error());out.push_back(std::move(trigger));}
 return Output::success(std::move(out));
}
Result<void> validate_trigger_counts(const ScreenDefinition& screen){if(screen.on_change.size()+count(screen.root)>32)return Result<void>::failure(sc_error("limit_exceeded","Screen and selected tree allow at most 32 change triggers"));for(const auto& variant:screen.variants)if(screen.on_change.size()+count(variant.root)>32)return Result<void>::failure(sc_error("limit_exceeded","Screen and variant tree allow at most 32 change triggers"));return Result<void>::success();}
JsonValue change_triggers_json(const std::vector<ChangeTrigger>& list){Array out;for(const auto& trigger:list){Array actions;for(const auto& action:trigger.then)actions.push_back(action_json(action));out.emplace_back(Object{{"id",trigger.id},{"watch",trigger.watch},{"initial",trigger.initial},{"then",std::move(actions)}});}return out;}
}
