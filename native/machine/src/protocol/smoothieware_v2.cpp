#include "internal/protocol.hpp"
namespace smoothie_control::machine_detail {
// Conservative total line + LF <=128, below documented 132-byte command buffer.
ProtocolProfile smoothieware_v2(){auto operations=supported_operations();for(auto& operation:operations)if(operation.kind=="stop"){operation.evidence="Consoles::process_command_buffer ^X; web_socket handle_command";operation.meaning="Controller reported ALARM: Abort during cycle after ordered control-X; physical stop unverified";}operations.push_back({"installation_identity","query.installation_identity","CommandShell cat fixed marker, one line","Observed provisioned installation marker",false});return {MachineProfile::Generation::v2,128,"https://github.com/Smoothieware/SmoothieV2/tree/2a21c0108b1d095ecd8b2b9358e94055f053c003/Firmware/src",std::move(operations)};}
}
