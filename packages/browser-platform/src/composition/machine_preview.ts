import type { MachineInterfaceProfile, MachineSnapshot } from '@smoothie-control/contracts';

export const MACHINE_PREVIEW_FLAGS=['printer','cnc','laser','plotter','lathe','extruder','heated_bed','spindle','probe','fan'] as const;
export type MachinePreviewFlag=typeof MACHINE_PREVIEW_FLAGS[number];
export type MachinePreviewFlags=Readonly<Record<MachinePreviewFlag,boolean>>;
export interface MachinePreview {readonly enabled:boolean;readonly flags:MachinePreviewFlags;}
export const EMPTY_PREVIEW_FLAGS:MachinePreviewFlags={printer:false,cnc:false,laser:false,plotter:false,lathe:false,extruder:false,heated_bed:false,spindle:false,probe:false,fan:false};
/** Simulated configuration changes only advisory presentation hints, never live capabilities or observations. */
export function preview_profile(flags:MachinePreviewFlags,detected?:MachineInterfaceProfile):MachineInterfaceProfile {
 return {...(detected??{tool_count:0,unmapped_count:0,hotend_output:'',bed_output:'',fan_output:'',spindle_output:'',hotend_unit:'',bed_unit:'',fan_unit:'',spindle_unit:''}),...flags,status:'ready',source:'Browser preview (simulated)'};
}
/** A disconnected empty baseline permits browsing before a physical controller is connected. */
export function preview_snapshot(machine:MachineSnapshot|undefined,flags:MachinePreviewFlags,now_ms:number):MachineSnapshot {
 return {...(machine??{session_id:0,connection_state:'disconnected',machine_state:'unknown',timestamp:now_ms,capabilities:{},axes:{},outputs:{},temperatures:{},job:{state:'unknown'},alarms:[]}),interface_profile:preview_profile(flags,machine?.interface_profile)};
}

/** Copy only the supported boolean keys from advisory configuration. */
export function preview_flags(profile:MachinePreviewFlags|undefined):MachinePreviewFlags {
 return {printer:profile?.printer??false,cnc:profile?.cnc??false,laser:profile?.laser??false,plotter:profile?.plotter??false,lathe:profile?.lathe??false,extruder:profile?.extruder??false,heated_bed:profile?.heated_bed??false,spindle:profile?.spindle??false,probe:profile?.probe??false,fan:profile?.fan??false};
}
