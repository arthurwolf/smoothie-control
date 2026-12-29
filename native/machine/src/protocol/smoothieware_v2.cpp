// Generated from contracts/types/machine_catalog.json by contracts/types/generate.ts.
#include "internal/protocol.hpp"
namespace smoothie_control::machine_detail {
ProtocolProfile smoothieware_v2(){
 auto operations=supported_operations();
 for(auto& op:operations) if(op.kind=="stop"){op.evidence="Consoles::process_command_buffer ^X; web_socket handle_command";op.meaning="Controller reported ALARM: Abort during cycle after ordered control-X; physical stop unverified";}
 operations.push_back({"probe_search","probe_search","ZProbe::probe_XYZ relative travel","One measured machine-frame contact",true});
 operations.push_back({"work_systems","query.work_systems","CommandShell grblDP_cmd","G54 through G59 in current controller units",false});
 operations.push_back({"installation_identity","query.installation_identity","CommandShell cat fixed marker, one line","Observed provisioned installation marker",false});
 operations.push_back({"job_move","job.move","V2 CommandShell::mv_cmd","Move or rename one listed program",true});
 operations.push_back({"job_delete","job.delete","V2 CommandShell::rm_cmd","Delete one listed program",true});
 return {MachineProfile::Generation::v2,128,"https://github.com/Smoothieware/SmoothieV2/tree/2a21c0108b1d095ecd8b2b9358e94055f053c003/Firmware/src",std::move(operations)};
}
}
