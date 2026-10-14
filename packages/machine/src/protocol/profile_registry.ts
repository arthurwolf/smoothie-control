import type { MachineProfile, Result } from '@smoothie-control/contracts';
import { failure } from '../diagnostics';
import type { ProtocolProfile } from './profile_types';
import { smoothieware_v1 } from './smoothieware_v1';
import { smoothieware_v2 } from './smoothieware_v2';
/** Deliberately no guessed HTTP command dialect or Marlin/GRBL firmware adapter. */
export function resolve_profile(profile: MachineProfile): Result<ProtocolProfile> {
  if (profile.family !== 'smoothieware') return failure('invalid_profile', 'Unsupported firmware family');
  if (profile.firmware_generation === 'unknown') return failure('unsupported_generation', 'Select an evidenced firmware generation before commands');
  if (profile.transport.kind === 'http' && profile.firmware_generation === 'v1') return failure('unsupported_transport', 'HTTP static-resource configuration is not a command transport; select serial or V2 /command WebSocket');
  if (profile.transport.kind === 'websocket' && profile.firmware_generation !== 'v2') return failure('unsupported_transport', 'V1 command WebSocket is not evidenced');
  return { ok:true,value:profile.firmware_generation === 'v1' ? smoothieware_v1 : smoothieware_v2 };
}
