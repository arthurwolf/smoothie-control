// Generated from contracts/types/machine_catalog.json by contracts/types/generate.ts.
import type { ProtocolProfile } from './profile_types';
import { supported_operations } from './supported_operations';
export const smoothieware_v2: ProtocolProfile = Object.freeze({
 generation:"v2", command_bytes:128, source_root:"https://github.com/Smoothieware/SmoothieV2/tree/2a21c0108b1d095ecd8b2b9358e94055f053c003/Firmware/src",
 operations:[...supported_operations.map(op => op.kind === "stop" ? {...op, ...{"evidence":"Consoles::process_command_buffer ^X; web_socket handle_command","meaning":"Controller reported ALARM: Abort during cycle after ordered control-X; physical stop unverified"}} : op),
 {"kind":"probe_search","capability":"probe_search","evidence":"ZProbe::probe_XYZ relative travel","meaning":"One measured machine-frame contact","mutating":true} as const,
 {"kind":"work_systems","capability":"query.work_systems","evidence":"CommandShell grblDP_cmd","meaning":"G54 through G59 in current controller units","mutating":false} as const,
 {"kind":"installation_identity","capability":"query.installation_identity","evidence":"CommandShell cat fixed marker, one line","meaning":"Observed provisioned installation marker","mutating":false} as const,
 {"kind":"job_move","capability":"job.move","evidence":"V2 CommandShell::mv_cmd","meaning":"Move or rename one listed program","mutating":true} as const,
 {"kind":"job_delete","capability":"job.delete","evidence":"V2 CommandShell::rm_cmd","meaning":"Delete one listed program","mutating":true} as const]
});
