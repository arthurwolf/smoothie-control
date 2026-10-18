import type { HostObservation, Result } from '@smoothie-control/contracts';
import { failure } from './diagnostics';

/** One flattened numeric observation; keys are the dotted store names used by TelemetryStore. */
export interface NumberEntry { readonly key: string; readonly value: number; readonly unit: string }
export interface LabelEntry { readonly key: string; readonly value: string | boolean }
export interface FlatObservation { readonly numbers: readonly NumberEntry[]; readonly labels: readonly LabelEntry[]; readonly replaced_prefixes: readonly string[] }

const FAN_ID = /^[A-Za-z][A-Za-z0-9_.-]{0,31}$/;
const in_range = (value: unknown, min: number, max: number, integer = false): value is number => typeof value === 'number' && Number.isFinite(value) && value >= min && value <= max && (!integer || Number.isInteger(value));
const is_record = (value: unknown): value is Record<string, unknown> => typeof value === 'object' && value !== null && !Array.isArray(value);
const only = (value: Record<string, unknown>, allowed: readonly string[]): boolean => Object.keys(value).every(key => allowed.includes(key));
const bad = (what: string): Result<FlatObservation> => failure('malformed_request', `Host observation ${what} is invalid`);

/**
 * Validate one bounded host observation and flatten it. Grouped values (power, network, fans) replace their whole
 * group, so a missing ssid clears the old one; scalar keys replace only themselves. At most 8 fans.
 */
export function flatten_observation(input: HostObservation): Result<FlatObservation> {
  if (!is_record(input)) return bad('payload');
  const o = input as Record<string, unknown>;
  if (!only(o, ['probe', 'door', 'sd_present', 'power', 'network', 'overrides', 'spindle_rpm', 'laser_power', 'tool', 'work_offset', 'coolant', 'light', 'fans', 'layer', 'layer_count', 'elapsed_s', 'remaining_s'])) return bad('key');
  const numbers: NumberEntry[] = [], labels: LabelEntry[] = [], replaced: string[] = [];
  const number = (key: string, value: unknown, unit: string, min: number, max: number, integer = false): boolean => { if (!in_range(value, min, max, integer)) return false; numbers.push({key, value, unit}); return true; };
  const label = (key: string, value: unknown, allowed: readonly (string | boolean)[]): boolean => { if (!allowed.includes(value as string | boolean)) return false; labels.push({key, value: value as string | boolean}); return true; };
  if (o.probe !== undefined && !label('probe', o.probe, ['triggered', 'open'])) return bad('probe');
  if (o.door !== undefined && !label('door', o.door, ['open', 'closed'])) return bad('door');
  if (o.sd_present !== undefined && !label('sd_present', o.sd_present, [true, false])) return bad('sd_present');
  if (o.coolant !== undefined && !label('coolant', o.coolant, ['on', 'off'])) return bad('coolant');
  if (o.light !== undefined && !label('light', o.light, ['on', 'off'])) return bad('light');
  if (o.spindle_rpm !== undefined && !number('spindle.speed', o.spindle_rpm, 'rpm', 0, 1000000)) return bad('spindle_rpm');
  if (o.laser_power !== undefined && !number('laser.power', o.laser_power, 'percent', 0, 100)) return bad('laser_power');
  if (o.tool !== undefined && !number('tool', o.tool, 'tool', 0, 255, true)) return bad('tool');
  if (o.work_offset !== undefined && !number('work_offset', o.work_offset, 'wcs', 1, 6, true)) return bad('work_offset');
  if (o.layer !== undefined && !number('job.layer', o.layer, 'layer', 0, 1000000, true)) return bad('layer');
  if (o.layer_count !== undefined && !number('job.layer_count', o.layer_count, 'layer', 0, 1000000, true)) return bad('layer_count');
  if (o.elapsed_s !== undefined && !number('job.elapsed_s', o.elapsed_s, 'second', 0, 8640000)) return bad('elapsed_s');
  if (o.remaining_s !== undefined && !number('job.remaining_s', o.remaining_s, 'second', 0, 8640000)) return bad('remaining_s');
  if (o.overrides !== undefined) {
    if (!is_record(o.overrides) || !only(o.overrides, ['feed', 'speed', 'flow'])) return bad('overrides');
    for (const [target, value] of Object.entries(o.overrides)) if (!number(`override.${target}`, value, 'percent', 1, 1000)) return bad('overrides');
  }
  if (o.power !== undefined) {
    if (!is_record(o.power) || !only(o.power, ['state', 'voltage', 'current']) || !label('power.state', o.power.state, ['on', 'off'])) return bad('power');
    if (o.power.voltage !== undefined && !number('power.voltage', o.power.voltage, 'volt', 0, 1000)) return bad('power');
    if (o.power.current !== undefined && !number('power.current', o.power.current, 'ampere', 0, 1000)) return bad('power');
    replaced.push('power.');
  }
  if (o.network !== undefined) {
    const n = o.network;
    if (!is_record(n) || !only(n, ['connected', 'ssid', 'ip', 'rssi']) || !label('network.connected', n.connected, [true, false])) return bad('network');
    if (n.ssid !== undefined && (typeof n.ssid !== 'string' || !/^[\x20-\x7e]{1,32}$/.test(n.ssid) || !label('network.ssid', n.ssid, [n.ssid]))) return bad('network ssid');
    if (n.ip !== undefined && (typeof n.ip !== 'string' || !/^[0-9A-Fa-f:.]{2,45}$/.test(n.ip) || !label('network.ip', n.ip, [n.ip]))) return bad('network ip');
    if (n.rssi !== undefined && !number('network.rssi', n.rssi, 'dbm', -127, 0, true)) return bad('network rssi');
    replaced.push('network.');
  }
  if (o.fans !== undefined) {
    if (!Array.isArray(o.fans) || o.fans.length > 8) return bad('fans');
    const seen = new Set<string>();
    for (const fan of o.fans as unknown[]) {
      if (!is_record(fan) || !only(fan, ['id', 'percent', 'rpm']) || typeof fan.id !== 'string' || !FAN_ID.test(fan.id) || seen.has(fan.id)) return bad('fan');
      seen.add(fan.id);
      if (!number(`fan.${fan.id}.percent`, fan.percent, 'percent', 0, 100)) return bad('fan percent');
      if (fan.rpm !== undefined && !number(`fan.${fan.id}.rpm`, fan.rpm, 'rpm', 0, 100000)) return bad('fan rpm');
    }
    replaced.push('fan.');
  }
  return {ok: true, value: {numbers, labels, replaced_prefixes: replaced}};
}
