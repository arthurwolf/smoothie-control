import type { ProtocolProfile } from './profile_types';
import { supported_operations } from './supported_operations';
/** 128 bytes INCLUDING LF leaves four bytes beneath the documented 132-byte buffer. */
export const smoothieware_v2: ProtocolProfile = Object.freeze({ generation:'v2',command_bytes:128,operations:supported_operations.map(operation => operation.kind === 'stop' ? {...operation,evidence:'Consoles::process_command_buffer ^X; web_socket handle_command calls same parser',meaning:'Controller reported ALARM: Abort during cycle after ordered control-X; physical stop unverified'} : operation),source_root:'https://github.com/Smoothieware/SmoothieV2/tree/2a21c0108b1d095ecd8b2b9358e94055f053c003/Firmware/src' });
