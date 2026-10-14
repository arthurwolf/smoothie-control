#include "internal/service.hpp"
#include <limits>
namespace smoothie_control::machine_detail {
std::optional<RequestKey> ConnectionState::begin(){if(session_id==std::numeric_limits<U32>::max())return {};session_id++;request_id=0x80000000;key=RequestKey{session_id,request_id++};return key;}
std::optional<RequestKey> ConnectionState::allocate(){if(!key||request_id==0)return {};RequestKey allocated{session_id,request_id};if(request_id==std::numeric_limits<U32>::max())request_id=0;else request_id++;return allocated;}
}
