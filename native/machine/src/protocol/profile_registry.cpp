#include "internal/protocol.hpp"
namespace smoothie_control::machine_detail {
Result<ProtocolProfile> resolve_profile(const MachineProfile& profile){
 if(profile.family!="smoothieware")return Result<ProtocolProfile>::failure(error("invalid_profile","Unsupported firmware family"));
 if(profile.firmware_generation==MachineProfile::Generation::unknown)return Result<ProtocolProfile>::failure(error("unsupported_generation","Select evidenced firmware generation before commands"));
 if(profile.transport.kind==TransportConfig::Kind::http&&profile.firmware_generation==MachineProfile::Generation::v1)return Result<ProtocolProfile>::failure(error("unsupported_transport","HTTP resource origin is not a configured command channel; select serial or V2 /command WebSocket"));
 if(profile.transport.kind==TransportConfig::Kind::websocket&&profile.firmware_generation!=MachineProfile::Generation::v2)return Result<ProtocolProfile>::failure(error("unsupported_transport","V1 command WebSocket is not evidenced"));
 return Result<ProtocolProfile>::success(profile.firmware_generation==MachineProfile::Generation::v1?smoothieware_v1():smoothieware_v2());
}
}
