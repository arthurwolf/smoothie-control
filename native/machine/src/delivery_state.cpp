#include "internal/service.hpp"
namespace smoothie_control::machine_detail {
Result<DeliveryState> write_receipt(std::size_t expected,std::size_t accepted,DeliveryState state){
 if(accepted>expected)return Result<DeliveryState>::failure(error("malformed_response","Adapter accepted-byte count invalid"));
 if(accepted==0)return Result<DeliveryState>::success(state==DeliveryState::not_sent?DeliveryState::not_sent:DeliveryState::outcome_unknown);
 if(accepted<expected)return Result<DeliveryState>::success(DeliveryState::partially_sent);
 return Result<DeliveryState>::success(DeliveryState::sent_unacknowledged);
}
DeliveryState interrupted_delivery(DeliveryState state){return state==DeliveryState::not_sent?state:DeliveryState::outcome_unknown;}
}
