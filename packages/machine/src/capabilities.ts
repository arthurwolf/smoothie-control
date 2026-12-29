import type { MachineProfile, MachineSnapshot, Measurement, OutputMapping } from '@smoothie-control/contracts';
import { resolve_profile } from './protocol/profile_registry';
/** V2 resolves E through the active tool. Never infer a feeder from a raw motor axis. */
export function filament_hotend(profile: MachineProfile): OutputMapping | undefined {
  if (profile.firmware_generation !== 'v2' || !profile.firmware_version || profile.capabilities.jog !== true ||
      profile.capabilities['jog.extruder'] !== true || 'E' in profile.axis_map) return undefined;
  const outputs = profile.output_map?.filter(output => output.write.on_code === 'M104');
  const heater = outputs?.[0];
  if (!heater || outputs?.length !== 1 || heater.kind !== 'heater' || !heater.readable ||
      heater.tool !== 0 || (heater.role ?? 'hotend') !== 'hotend' || !output_dialect(profile, heater) || heater.max < 170) return undefined;
  return heater;
}

/** Re-evaluated at admission and again before handoff, with the current M105 pair. */
export function filament_ready(profile: MachineProfile, snapshot: MachineSnapshot): boolean {
  const heater = filament_hotend(profile);
  const setup = snapshot.interface_profile;
  const job = snapshot.job;
  if (!heater || setup?.status !== 'ready' || !setup.extruder || setup.tool_count !== 1 || setup.hotend_output !== heater.id ||
      snapshot.connection_state !== 'connected' || !snapshot.timestamp || snapshot.machine_state !== 'Idle' ||
      !(['idle', 'selected', 'complete'].includes(job.state) ||
        job.state === 'unknown' && job.path === undefined && snapshot.capabilities['jog.extruder.idle'] === true)) return false;
  if (snapshot.tool && (snapshot.tool.validity !== 'known' || snapshot.tool.value !== 0)) return false;
  const measured = snapshot.temperatures[heater.id];
  const target = snapshot.targets?.[heater.id];
  if (!measured || !target || measured.observed_at !== target.observed_at) return false;
  const in_range = (sample: Measurement): sample is Measurement & {value: number} =>
    sample.validity === 'known' && sample.unit === 'celsius' && sample.observed_at > 0 && sample.value !== null &&
    sample.value >= 170 && sample.value >= heater.min && sample.value <= heater.max;
  return in_range(measured) && in_range(target) && Math.abs(measured.value - target.value) <= 5;
}
/** Configured protocol capabilities only; these never claim authorization or discovery. */
export function effective_capabilities(profile: MachineProfile): Readonly<Record<string,boolean>> {
  const resolved = resolve_profile(profile);
  const result: Record<string,boolean> = {};
  for (const key of Object.keys(profile.capabilities)) result[key] = false;
  if (resolved.ok) for (const operation of resolved.value.operations) result[operation.capability] = profile.capabilities[operation.capability] === true;
  if (resolved.ok) {
    result.home = result.home === true && Object.keys(profile.axis_map).length > 0 && profile.capabilities['protocol.grbl_mode'] !== undefined;
    if (result.probe_search && profile.firmware_generation === 'v2') {
      for (const [id,letter] of Object.entries(profile.axis_map)) {
        const bounds = profile.axis_limits?.[id];
        const key = 'probe_search.'+letter;
        if (!/^[XYZ]$/.test(letter) || profile.units[id] !== 'mm' || !profile.capabilities[key] ||
            bounds?.min === undefined || bounds.max === undefined || bounds.min >= bounds.max ||
            !(Number(bounds.max_feed_rate) > 0)) continue;
        result[key] = true;
        if (letter === 'Z' && profile.capabilities['probe_sample.Z']) result['probe_sample.Z'] = true;
      }
    }
    const rotary = profile.capabilities['jog.rotary'] === true && Object.entries(profile.axis_map).some(([id,letter])=>{
      const bounds = profile.axis_limits?.[id];
      return /^[ABC]$/.test(letter) && profile.units[id] === 'degree' &&
        bounds?.min !== undefined && bounds.max !== undefined && (bounds.max_feed_rate ?? 0) > 0;
    });
    const feeder = filament_hotend(profile) !== undefined;
    result.jog = result.jog === true && (rotary || feeder || Object.keys(profile.axis_map).some(id=>profile.units[id] === 'mm'));
    if ('jog.extruder' in profile.capabilities) result['jog.extruder'] = feeder;
    if ('jog.rotary' in profile.capabilities) result['jog.rotary'] = result.jog && rotary;
    result.set_output = result.set_output === true && (profile.output_map ?? []).some(output=>output_dialect(profile,output) !== undefined);
    if (profile.firmware_generation === 'v2' && profile.capabilities['protocol.grbl_mode'] !== false) result['job.list'] = false;
    if (profile.firmware_generation !== 'v2' || !result['job.list']) result['job.move'] = result['job.delete'] = false;
    // Sub-capabilities exist only when the host declared them, and never without their parent operation.
    for (const key of ['override.feed','override.speed','override.flow']) if (key in profile.capabilities) result[key] = result.override === true && profile.capabilities[key] === true;
    if ('babystep.during_job' in profile.capabilities) result['babystep.during_job'] = result.babystep === true && profile.capabilities['babystep.during_job'] === true;
    result.z_offset = result.z_offset === true && Object.values(profile.axis_map).includes('Z');
  }
  return Object.freeze(result);
}

export interface AxisModel { readonly id:string;readonly wire_axis:string;readonly unit:string;readonly position_coordinates:'work'|'actuator';readonly homing_observation:'query.homing';readonly limits:{readonly min:number|null;readonly max:number|null;readonly max_feed_rate:number|null} }
export interface OutputModel { readonly id:string;readonly kind:'spindle'|'heater'|'fan'|'switch'|'laser';readonly unit:string;readonly readable:boolean;readonly writable:boolean;readonly min:number;readonly max:number }
export interface MachineModels { readonly axes:readonly AxisModel[];readonly outputs:readonly OutputModel[] }
const SWITCH_CODE = /^M[0-9]{1,4}(?:\.[0-9]{1,3})?$/;
/** Module-specific encodings; this whitelist is not proof that a module exists on a deployed board. */
export function output_dialect(profile: MachineProfile, mapping: NonNullable<MachineProfile['output_map']>[number]): {scale:number;ceiling:number} | undefined {
  const code = mapping.write.on_code, off = mapping.write.off_code;
  // An on/off module: two distinct bare M-codes, no setpoint is ever appended (S1 on a PWM switch would be nearly off).
  if (mapping.kind === 'switch') return mapping.write.parameter === 'S' && mapping.unit === 'switch' && off !== undefined && off !== code && SWITCH_CODE.test(code) && SWITCH_CODE.test(off) ? {scale:1,ceiling:1} : undefined;
  if (mapping.write.parameter !== 'S') return undefined;
  if (mapping.kind === 'spindle' && code === 'M3' && off === 'M5') {
    if (mapping.unit === 'rpm' && profile.firmware_generation !== 'v2') return {scale:1,ceiling:1000000};
    if (mapping.unit === 'normalized') return {scale:100,ceiling:1}; // configured Switch HWPWM consumes percentage
  }
  if (mapping.kind === 'heater' && (code === 'M104' || code === 'M140' || code === 'M141') && off === undefined && mapping.unit === 'celsius') return {scale:1,ceiling:1000};
  if (mapping.kind === 'fan' && mapping.unit === 'pwm') {
    if (code === 'M106' && off === 'M107') return {scale:1,ceiling:255};
    const selector = /^M106\.([1-9][0-9]{0,2})$/.exec(code)?.[1];
    if (selector && Number(selector) <= 255 && off === 'M107.' + selector) return {scale:1,ceiling:255};
  }
  return undefined;
}
/** Stable identities and ranges are host configuration, never inferred from machine type or names. */
export function machine_models(profile: MachineProfile): MachineModels {
  const axes = Object.entries(profile.axis_map).map(([id,wire_axis]) => ({id,wire_axis,unit:profile.units[id] ?? '',position_coordinates:(/^[ABC]$/.test(wire_axis) ? 'actuator' : 'work') as 'work'|'actuator',homing_observation:'query.homing' as const,limits:{min:profile.axis_limits?.[id]?.min ?? null,max:profile.axis_limits?.[id]?.max ?? null,max_feed_rate:profile.axis_limits?.[id]?.max_feed_rate ?? null}}));
  // M105 labels have no evidenced binding to configured output identities; expose them as temperatures.
  const outputs = (profile.output_map ?? []).map(output=>({id:output.id,kind:output.kind,unit:output.unit,min:output.min,max:output.max,readable:false,writable:resolve_profile(profile).ok && profile.capabilities.set_output === true && output_dialect(profile,output) !== undefined}));
  return {axes,outputs};
}
