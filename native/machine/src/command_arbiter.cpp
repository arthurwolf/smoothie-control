#include "internal/service.hpp"
namespace smoothie_control::machine_detail {
bool CommandArbiter::enqueue(PendingOperation operation,bool priority){if(queue.size()+(active?1:0)>=capacity_+(priority?1:0))return false;if(priority)queue.push_front(std::move(operation));else queue.push_back(std::move(operation));return true;}
PendingOperation* CommandArbiter::take(){if(!active&&!queue.empty()){active=std::move(queue.front());queue.pop_front();}return active?&*active:nullptr;}
bool CommandArbiter::has_query(const std::string& kind)const{const auto matches=[&](const PendingOperation& op){for(const auto& command:op.commands)if(!command.mutating&&command.response_kind==kind)return true;return false;};if(active&&matches(*active))return true;for(const auto& op:queue)if(matches(op))return true;return false;}
}
