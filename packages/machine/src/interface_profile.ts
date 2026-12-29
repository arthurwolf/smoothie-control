import type { MachineInterfaceProfile, MachineProfile } from '@smoothie-control/contracts';
import { output_dialect } from './capabilities';

/** Presentation hints only: never extend command grants or output mappings. */
export function unknown_interface_profile(status: MachineInterfaceProfile['status'] = 'unknown', source = ''): MachineInterfaceProfile {
  return {status,source,printer:false,cnc:false,laser:false,plotter:false,lathe:false,extruder:false,heated_bed:false,spindle:false,probe:false,fan:false,hotend_output:'',bed_output:'',fan_output:'',spindle_output:'',hotend_unit:'',bed_unit:'',fan_unit:'',spindle_unit:'',tool_count:0,unmapped_count:0};
}
/** Normalize the documented flat V1 and section/key V2 configuration syntax. Raw configuration is never exported. */
export function parse_interface_profile(text: string, profile: MachineProfile, source: string): MachineInterfaceProfile {
  const values = new Map<string,string>(); let section = ''; let malformed = false;
  const v2 = profile.firmware_generation === 'v2';
  let ambiguous_probe = false;
  let probe_section = false;
  let seen_probe = false;
  for (const raw of text.split('\n')) {
    const line = raw.replace(/[;#].*$/, '').trim();
    if (!line || line === 'you have 5 seconds to initiate the upload command on the host...') continue;
    const heading = /^\[([a-zA-Z0-9_. -]+)\]$/.exec(line);
    if (heading) {
      probe_section = heading[1] === 'zprobe';
      section = heading[1]!.trim().toLowerCase().replace(/ +/g,'_');
      if (v2 && section === 'zprobe') {
        if (seen_probe || !probe_section) ambiguous_probe = true;
        seen_probe = true;
      }
      continue;
    }
    const pair = /^([a-zA-Z0-9_.-]+)\s*(?:=\s*|\s+)(.*?)\s*$/.exec(line);
    if (!pair?.[1] || !pair[2]) { malformed = true; continue; }
    const key = (section ? section+'.' : '')+pair[1].toLowerCase();
    if (key === 'zprobe.enable' || key === 'zprobe.probe_pin') {
      const valid = v2 ? probe_section && /^(enable|probe_pin)\s*=/.test(line)
                       : !section && /^zprobe\.(enable|probe_pin)\s+/.test(line);
      if (!valid || values.has(key) || (v2 && /^[^#]*;/.test(raw))) ambiguous_probe = true;
    }
    values.set(key, pair[2].trim());
  }
  const pin = values.get('zprobe.probe_pin') ?? '';
  const flag = values.get('zprobe.enable') ?? '';
  const probe = !ambiguous_probe && (v2
    ? /^(true|t|1)$/.test(flag) && /^[Pp][A-Ka-k][._]?(?:0?[0-9]|1[0-5])[!o^v-]*$/.test(pin)
    : profile.firmware_generation === 'v1' && /^(true|t|1|yes|y)$/.test(flag) && /^[0-4]\.(?:[0-2]?[0-9]|3[01])[!o^v@]*$/.test(pin));
  if (malformed) return unknown_interface_profile('error',source);
  const enabled = (value: string | undefined): boolean => value !== undefined && /^(?:true|1|yes|on)$/i.test(value);
  const active = (pattern: RegExp): boolean => [...values].some(([key,value])=>pattern.test(key) && enabled(value));
  const outputs = profile.output_map ?? [];
  // Configured on/off modules, keyed by the M-code that turns each one on.
  const modules = [...values].flatMap(([key,value]) => {
    const name = /^switch\.([^.]+)\.enable$/.exec(key)?.[1];
    if (!name || !enabled(value)) return [];
    return [{on:(values.get(`switch.${name}.input_on_command`) ?? '').split(/[ \t]/)[0]!.toUpperCase(),wired:(values.get(`switch.${name}.output_pin`) ?? '').toLowerCase() !== 'nc'}];
  });
  const as_switch = new Set(outputs.filter(item=>item.kind === 'switch').map(item=>item.write.on_code));
  const extruder = active(/^extruder(?:\.[^.]+)?\.enable$/);
  const laser = active(/^laser\.enable$/) || enabled(values.get('laser_module_enable'));
  const spindle = active(/^spindle(?:\.[^.]+)?\.enable$/) || [...values].some(([key,value])=>/^switch\.[^.]+\.enable$/.test(key) && enabled(value) && /^M0?3(?:[ \t]|$)/i.test(values.get(key.replace(/enable$/,'input_on_command')) ?? '') && !as_switch.has('M3'));
  const heated_bed = [...values].some(([key,value])=>/^temperature_control\.[^.]+\.enable$/.test(key) && enabled(value) && (/(?:bed|heated_bed)\.enable$/.test(key) || values.get(key.replace(/enable$/,'designator'))?.toUpperCase() === 'B'));
  const fan = [...values].some(([key,value])=>/^switch\.[^.]+\.enable$/.test(key) && enabled(value) && (/\.(?:fan|fan[0-9]+)\.enable$/.test(key) || /^M106$/i.test(values.get(key.replace(/enable$/,'input_on_command')) ?? '')));
  // The controller cannot distinguish a plotter or lathe from arbitrary CNC wiring.
  // An optional author-declared UI hint supplies those identities without granting commands.
  const type = (values.get('ui.machine_type') ?? values.get('machine_type') ?? '').toLowerCase().split(/[, +]+/);
  // A spindle implies milling unless the declared type says the machine is a lathe.
  const output = (kind: string, code?: string): string => outputs.find(item=>item.kind === kind && (code === undefined || item.write.on_code === code))?.id ?? '';
  const unit = (id: string): string => outputs.find(item=>item.id === id)?.unit ?? '';
  const fans = outputs.filter(item => item.kind === 'fan' && output_dialect(profile, item))
    .map(({id,unit}) => ({id,unit}));
  // A mapping is listed unless every configured module on its M-code is on pin nc.
  const wired = (code: string): boolean => { const found = modules.filter(item=>item.on === code); return !found.length || found.some(item=>item.wired); };
  const devices = outputs.filter(item=>wired(item.write.on_code)).map(item => {
    const code = item.write.on_code, role = item.kind === 'heater' ? item.role ?? (code === 'M140' ? 'bed' : code === 'M141' ? 'chamber' : 'hotend') : item.role ?? '';
    return {kind:item.kind === 'heater' ? (role === 'hotend' ? 'hotend' : 'heater') : item.kind,id:item.id,label:item.label ?? item.id,unit:item.unit,role,...(item.tool === undefined ? {} : {tool:item.tool}),controllable:output_dialect(profile,item) !== undefined};
  });
  const mapped_codes = new Set(outputs.map(item=>item.write.on_code));
  const extruders = [...values].filter(([key,value])=>/^extruder\.[^.]+\.enable$/.test(key) && enabled(value)).length;
  const tool_count = Math.min(32,Math.max(extruders,devices.filter(item=>item.kind === 'hotend').length));
  const unmapped_count = modules.filter(item=>item.wired && !mapped_codes.has(item.on)).length;
  return {...unknown_interface_profile(values.size ? 'ready' : 'unknown',source),...(devices.length ? {devices} : {}),tool_count,unmapped_count,extruder,printer:extruder || type.includes('printer'),laser:laser || type.includes('laser'),spindle,heated_bed,fan:fan || fans.length > 0,probe,cnc:type.includes('cnc') || (spindle && !type.includes('lathe')),plotter:type.includes('plotter'),lathe:type.includes('lathe'),hotend_output:output('heater','M104'),bed_output:output('heater','M140'),fan_output:fans[0]?.id ?? '',spindle_output:output('spindle'),hotend_unit:unit(output('heater','M104')),bed_unit:unit(output('heater','M140')),fan_unit:fans[0]?.unit ?? '',...(fans.length ? {fan_outputs:fans} : {}),spindle_unit:unit(output('spindle'))};
}
