import type { JsonValue, MachineProfile, OutputMapping } from '@smoothie-control/contracts';
import { parse_interface_profile } from '../../packages/machine/src/interface_profile';

const configFiles = import.meta.glob<string>('../fixtures/machines/*/config.ini', { eager: true, query: '?raw', import: 'default' });

const machineNames: Record<string, string> = {
    'cnc-mill': '5-axis CNC mill',
    'cnc-router': 'CNC router',
    'cartesian-printer': 'Cartesian printer',
    'delta-printer': 'Delta printer',
    'pick-and-place': 'Pick and place',
    'co2-laser': 'CO₂ laser cutter',
    'vinyl-cutter': 'Vinyl cutter',
    'cnc-lathe': 'CNC lathe',
    'pen-plotter': 'Pen plotter',
    'corexy-printer': 'CoreXY printer',
    'pcb-mill': 'PCB mill',
    'paste-dispenser': 'Paste dispenser',
    'devices-none': 'No fans, switches or heaters',
    'devices-one': 'One of each',
    'devices-three': 'Three of each',
    'devices-many': 'Many of each',
};

export interface ReviewConfig {
    readonly id: string;
    readonly label: string;
    readonly profile: ReturnType<typeof parse_interface_profile>;
    readonly axisMap: MachineProfile['axis_map'];
    readonly axisLimits: NonNullable<MachineProfile['axis_limits']>;
    readonly diagnostics: Readonly<Record<string, JsonValue>>;
    readonly temperatureSwitches: readonly { sensor: string; output: string; threshold: number }[];
    readonly outputs: readonly OutputMapping[];
    readonly toolCount: number;
    readonly coolant: boolean;
    readonly chamberLight: boolean;
    readonly network: boolean;
}

/** Read the actuator and output entries needed to build the synthetic panel's mapping. */
function readSections(text: string): Map<string, Map<string, string>> {
    const sections = new Map<string, Map<string, string>>();
    let section: Map<string, string> | undefined;
    for (const raw of text.split('\n')) {
        const line = raw.split(/[;#]/, 1)[0]?.trim() ?? '';
        if (!line) continue;
        if (line.startsWith('[') && line.endsWith(']')) {
            section = new Map();
            sections.set(line.slice(1, -1), section);
            continue;
        }
        const assignment = /^([^=]+)=(.*)$/.exec(line);
        if (assignment) section?.set(assignment[1]!.trim(), assignment[2]!.trim());
    }
    return sections;
}

/** Build only in-memory output mappings. The production parser derives availability from the config text. */
function makeConfig(id: string, label: string, text: string): ReviewConfig {
    const sections = readSections(text);
    const actuators = ['alpha', 'beta', 'gamma', 'delta', 'epsilon', 'zeta'];
    const extruders = sections.get('extruder');
    const toolCount = [...extruders ?? []].filter(([key, value]) => key.endsWith('.enable') && value === 'true').length;
    const axisMap = Object.fromEntries([...'XYZABC'].flatMap((axis, index) =>
        sections.get('actuator')?.has(actuators[index] + '.steps_per_mm') ? [[axis, axis.toLowerCase()]] : []));
    const linearTravel: Record<string, number> = { x: 250, y: 200, z: 150 };
    const axisLimits = Object.fromEntries(Object.entries(axisMap).map(([wire, axis]) => {
        const motor = actuators['XYZABC'.indexOf(wire)];
        const max_feed_rate = Number(sections.get('actuator')?.get(motor + '.max_rate'));
        return [axis, { min: 0, max: linearTravel[axis] ?? 360, max_feed_rate }];
    }));
    const temperatureSwitches = [...sections.get('temperature switch') ?? []].flatMap(([key, value]) => {
        if (!key.endsWith('.enable') || value !== 'true') return [];
        const id = key.slice(0, -7);
        const rules = sections.get('temperature switch')!;
        const output = rules.get(id + '.switch');
        const threshold = Number(rules.get(id + '.threshold_temp'));
        return output && Number.isFinite(threshold) ? [{ sensor: id, output, threshold }] : [];
    });
    // This text comes only from bundled synthetic configs, so it can be inspected through review replies.
    const diagnostics = Object.fromEntries([...sections].map(([name, section]) => [name, Object.fromEntries(section)]));
    const outputs: OutputMapping[] = [];
    for (const [key, value] of sections.get('temperature control') ?? []) {
        if (!key.endsWith('.enable') || value !== 'true') continue;
        const id = key.slice(0, -7);
        if (!/^hotend\d*$|^bed$|^chamber$/.test(id)) continue;
        const tool = /^hotend(\d*)$/.exec(id);
        outputs.push({ id, kind: 'heater', unit: 'celsius', min: 0, max: id === 'bed' ? 120 : id === 'chamber' ? 80 : 300,
            ...(tool && toolCount > 1 ? { tool: Number(tool[1] || 0) } : {}),
            write: { on_code: id === 'bed' ? 'M140' : id === 'chamber' ? 'M141' : 'M104', parameter: 'S' } });
    }
    const switches = sections.get('switch');
    for (const [key, value] of switches ?? []) {
        if (!key.endsWith('.enable') || value !== 'true') continue;
        const id = key.slice(0, -7);
        const on = switches?.get(id + '.input_on_command');
        const off = switches?.get(id + '.input_off_command');
        if (/^fan\d*$/.test(id) || on === 'M106') {
            const digital = switches?.get(id + '.output_type') === 'digital';
            const subcode = Number(switches?.get(id + '.subcode') ?? 0);
            const suffix = subcode > 0 ? '.' + subcode : '';
            outputs.push({ id, kind: 'fan', unit: digital ? 'bool' : 'pwm', min: 0, max: digital ? 1 : 255,
                write: { on_code: (on ?? 'M106') + suffix, off_code: (off ?? 'M107') + suffix, parameter: 'S' } });
        } else if (on && /^M3(\.\d+)?$/.test(on)) {
            const normalized = sections.get('ui')?.get('spindle_unit') === 'normalized';
            outputs.push({ id, kind: 'spindle', unit: normalized ? 'normalized' : 'rpm', min: 0, max: normalized ? 1 : 24000,
                write: { on_code: on, off_code: off ?? 'M5' + on.slice(2), parameter: 'S' } });
        } else if (on && off && on !== off) {
            outputs.push({ id, kind: 'switch', unit: 'switch', min: 0, max: 1, write: { on_code: on, off_code: off, parameter: 'S' } });
        }
    }
    const profile = parse_interface_profile(text, {
        id, family: 'smoothieware', firmware_generation: 'v2', transport: { kind: 'serial', baud_rate: 115200 },
        capabilities: {}, axis_map: axisMap, units: {}, output_map: outputs,
    }, id + '/config.ini');
    if (profile.status !== 'ready') throw new Error('Review configuration could not be parsed: ' + id);
    return { id, label, profile, axisMap, axisLimits, diagnostics, temperatureSwitches, outputs, toolCount,
        coolant: switches?.get('flood.enable') === 'true' || switches?.get('mist.enable') === 'true',
        chamberLight: switches?.get('chamber_light.enable') === 'true',
        network: sections.get('network')?.get('enable') === 'true' };
}

export const reviewConfigs = Object.entries(machineNames).map(([id, label]) => {
    const text = configFiles[`../fixtures/machines/${id}/config.ini`];
    if (text === undefined) throw new Error('Missing review configuration: ' + id);
    return makeConfig(id, label, text);
});
