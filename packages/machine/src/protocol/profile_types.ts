import type { MachineIntent } from '@smoothie-control/contracts';
export interface OperationSpec {
  readonly kind: MachineIntent['kind'] | 'position' | 'temperature' | 'endstops' | 'status' | 'job_progress' | 'job_time' | 'homing' | 'modal_state' | 'machine_config' | 'firmware_identity' | 'installation_identity' | 'work_systems';
  readonly capability: string;
  readonly mutating: boolean;
  readonly evidence: string;
  readonly meaning: string;
}
export interface ProtocolProfile {
  readonly generation: 'v1' | 'v2';
  readonly command_bytes: number;
  readonly operations: readonly OperationSpec[];
  readonly source_root: string;
}
export interface WireCommand { readonly text: string; readonly response_kind: string; readonly mutating: boolean; readonly meaning: string }
