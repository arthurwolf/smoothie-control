// Review-only simulated observations. These never reach a machine or persist settings.
import type { CoreEvent, HostRoot, JsonValue, MachineSnapshot, Measurement } from '@smoothie-control/contracts';
import type { DisplayPreset } from '@smoothie-control/browser-platform/displays';
import type { Screen } from './model';
import { reviewConfigs, type ReviewConfig } from './review_configs';

export interface ReviewSample {
    readonly id: string;
    readonly config: ReviewConfig;
    readonly snapshot: MachineSnapshot;
    readonly roots: Partial<Record<HostRoot, JsonValue>>;
    readonly capabilities: Readonly<Record<string, boolean>>;
    readonly machineFeedback: (event: Extract<CoreEvent, { kind: 'machine_completed' }>, pause: boolean) => CoreEvent;
    readonly writeSetting: (key: string, value: JsonValue, now: number) => readonly CoreEvent[];
}

/** Construct deterministic, non-persistent data for reviewing authored screens. */
export function createReviewSample(display: DisplayPreset, mode: 'connected' | 'disconnected', now: number, config: ReviewConfig = reviewConfigs[0]!, screen?: Screen): ReviewSample {
    const connected = mode === 'connected';
    const measure = (value: number, unit: string): Measurement => ({ value, unit, observed_at: now, validity: 'known' });
    const capabilities = { target_pi: display.id === 'pi-touch', motion: connected };
    const profile = config.profile;
    const supported = ['jog', 'home', 'move_absolute_xy', 'set_output', 'override', 'tool', 'work_offset', 'z_offset',
        'babystep', 'console', 'job_pause', 'job_start', 'job.list', 'job.select', 'job.start', 'job.pause', 'job.resume',
        'job.cancel', 'stop', 'query.machine_config', 'query.firmware_identity', 'query.homing', 'query.status', 'babystep.during_job',
        'override.feed', 'override.speed', 'override.flow', 'jog.rotary'];
    const machineCapabilities = Object.fromEntries(supported.map(key => [key, connected]));
    machineCapabilities.set_output = connected && config.outputs.length > 0;
    machineCapabilities['override.flow'] = connected && profile.extruder;
    machineCapabilities['override.speed'] = connected && profile.laser && !profile.extruder;
    machineCapabilities.tool = connected && (profile.cnc || profile.lathe || config.toolCount > 1);
    machineCapabilities['jog.rotary'] = connected && 'A' in config.axisMap;
    const positions: Readonly<Record<string, number>> = { x: 42.5, y: 18.25, z: 3.2, a: 45, b: 15, c: 0 };
    const axes = Object.fromEntries(Object.values(config.axisMap).map(id =>
        [id, measure(positions[id] ?? 0, /^[abc]$/.test(id) ? 'degree' : 'mm')]));
    const targets = Object.fromEntries(config.outputs.filter(output => output.kind === 'heater').map(output =>
        [output.id, measure(output.id === 'bed' ? 60 : 210, output.unit)]));
    const temperatures = Object.fromEntries(Object.entries(targets).map(([id, target]) =>
        [id, measure(id === 'bed' ? 60 : 205, target.unit)]));
    const outputs = Object.fromEntries(config.outputs.map(output => [output.id,
        measure(output.kind === 'heater' ? 55 : output.unit === 'normalized' ? 0.65 : Math.round(output.max * 0.65), output.kind === 'heater' ? '%' : output.unit)]));
    // The three-device sample leaves its last fan and switch unreported, so previews show the unknown state.
    if (config.id === 'devices-three') for (const kind of ['fan', 'switch'] as const) {
        const last = config.outputs.filter(output => output.kind === kind).at(-1);
        if (last) delete outputs[last.id];
    }
    const fans = config.outputs.filter(output => output.kind === 'fan').map(output =>
        ({ id: output.id, percent: measure(65, '%'), rpm: measure(1600, 'rpm') }));
    const jobState = /(?:^|\/)(?:run-(?:cnc|printer|laser|plotter|lathe)|running|cancel-confirm|babystep)\.yaml$/.test(screen?.path ?? '')
        ? 'running' : /(?:^|\/)(?:job-recovery|paused)\.yaml$/.test(screen?.path ?? '') ? 'paused' : 'idle';
    const machineState = jobState === 'running' ? 'Run' : jobState === 'paused' ? 'Hold' : 'Idle';
    const snapshot: MachineSnapshot = connected ? {
        session_id: 1, connection_state: 'connected', machine_state: machineState, timestamp: now,
        capabilities: machineCapabilities, axes, work_axes: axes, machine_axes: axes, status_work_axes: axes, status_machine_axes: axes,
        configured_axes: config.axisMap,
        configured_axis_limits: config.axisLimits,
        homed: Object.fromEntries(Object.keys(axes).map(id => [id, 'known_homed'])),
        endstops: Object.fromEntries(Object.keys(axes).map(id => [id, 'open'])),
        outputs: { ...outputs, ...(config.chamberLight ? { chamber_light: measure(1, 'bool') } : {}),
            ...(config.coolant ? { coolant_flood: measure(0, 'bool') } : {}) },
        temperatures, targets,
        job: { state: jobState, path: 'example.gcode', progress: measure(10322, 'byte'), total: measure(24576, 'byte'), percent: measure(42, '%'), elapsed_s: measure(720, 's'), remaining_s: measure(990, 's'), layer: measure(12, ''), layer_count: measure(30, '') },
        job_listing: { complete: true, entries: [{ path: 'example.gcode', kind: 'unknown', selectable: true }, { path: 'parts', kind: 'directory', selectable: false }] },
        alarms: [], interface_profile: profile, overrides: { feed: measure(100, '%'), speed: measure(100, '%'), flow: measure(100, '%') },
        ...(profile.spindle && outputs[profile.spindle_output] ? { spindle: { speed: outputs[profile.spindle_output] } } : {}),
        ...(profile.laser ? { laser: { power: measure(35, '%') } } : {}),
        tool: measure(config.toolCount === 1 ? 0 : 1, ''), work_offset: measure(1, 'index'),
        ...(profile.probe ? { probe: 'open' as const } : {}),
        door: 'closed', ...(config.coolant ? { coolant: 'off' as const } : {}), light: 'on', sd_present: true,
        power: { state: 'on', voltage: measure(24, 'V'), current: measure(2.4, 'A') },
        ...(config.network ? { network: { connected: true, ssid: 'Workshop WiFi', ip: '192.0.2.10', rssi: measure(-48, 'dBm') } } : {}),
        fans,
    } : { session_id: 0, connection_state: 'disconnected', machine_state: 'unknown', timestamp: now,
        capabilities: machineCapabilities, axes: {}, outputs: {}, temperatures: {}, job: { state: 'unknown' }, alarms: [] };
    const programName = 'example.gcode';
    const mountedName = 'bracket.gcode';
    const localPrograms: Record<string, number> = { [programName]: 24576 };
    const library = () => ({
        available: connected,
        entries: connected ? Object.keys(localPrograms).map(key => ({ key, label: key })) : [],
        bytes_by_name: connected ? { ...localPrograms } : {},
        truncated: false,
    });
    const media = { type: 'result', entries: [{ key: mountedName, label: mountedName }],
        listed_keys: { [mountedName]: true }, truncated: false };
    const destination = { key: 'home.yaml', label: 'Home' };
    const roots: Partial<Record<HostRoot, JsonValue>> = {
        settings: { available: true, display: { brightness: 80, timeout_s: 0, reduced_motion: false }, sound: { enabled: true },
            gestures: { available: connected, profile_label: 'Review panel', long_ms: 500, gap_ms: 250,
                selected_slot: 'select.short', selected_available: connected, selected_action: 'navigate',
                slot_entries: [{ key: 'select.short', label: 'Select · short press' }],
                action_entries: [{ key: 'navigate', label: 'Open screen' }], destinations: [destination],
                action_parameters: { path: destination.key }, macros: [] },
            favorites: { available: connected, selected_id: 'home', label: destination.label, kind: 'screen',
                path: destination.key, entries: [{ key: 'home', label: destination.label }],
                destinations: [destination], macros: [] },
            wifi: { enabled: true, ssid: 'Workshop WiFi', password: '' }, live: { enabled: true },
            interfaces: { count: 2, active: 'builtin:universal', entries: { '0': { id: 'builtin:universal', title: 'Universal', description: 'General machine controls' }, '1': { id: 'review:printer', title: 'Printer', description: 'Printer controls' } } } },
        network: connected ? { state: 'connected', internet: 'online', ssid: 'Workshop WiFi', ip: '192.0.2.10', rssi: -48, scanning: false,
            networks: [{ ssid: 'Workshop WiFi', rssi: -48, secure: true }, { ssid: 'Guest', rssi: -65, secure: false }],
            ethernet: { state: 'connected', mode: 'dhcp', carrier: true, ip: '192.0.2.11', applying: false }, login: { enabled: false, applying: false } }
            : { state: 'disconnected', internet: 'unknown', scanning: false, networks: [], ethernet: { state: 'disconnected', mode: 'dhcp', carrier: false, applying: false }, login: { enabled: false, applying: false } },
        live: connected ? { status: 'ok', source: 'review sample', updated_ms: now, iss_lat: 28.5, iss_lon: -42.1, iss_time: 1700000000, people_in_space: 7, craft_count: 1,
            ip_test: 'success', public_ip: '198.51.100.10', controller_identity: { status: 'ready', generation: 'v2', firmware_version: 'sample', device_binding: 'installation_marker' },
            controller_profile: { generation: 'v2', transport: 'serial', endpoint: 'review', baud: 115200, axes: Object.keys(config.axisMap).join('') }, controller_connection_enabled: true,
            program_library: library(), program_media: media }
            : { status: 'idle', controller_identity: { status: 'unknown' }, controller_connection_enabled: false,
                program_library: { available: false, entries: [], bytes_by_name: {}, truncated: false }, program_media: { type: 'idle', entries: [], listed_keys: [], truncated: false } },
    };
    let network = roots.network;
    let live = roots.live;
    let liveEnabled = true;
    const onlineNetwork = { state: 'connected', internet: 'online', ssid: 'Workshop WiFi', ip: '192.0.2.10', rssi: -48,
        scanning: false, networks: [{ ssid: 'Workshop WiFi', rssi: -48, secure: true }, { ssid: 'Guest', rssi: -65, secure: false }] };
    /** Simulate host commands locally; no network or persistent storage is used. */
    const writeSetting = (key: string, value: JsonValue, time: number): readonly CoreEvent[] => {
        const events: CoreEvent[] = [];
        const publish = (root: HostRoot, rootValue: JsonValue): void => {
            events.push({ kind: 'host_root_changed', root, value: rootValue, now_ms: time });
        };
        if (key === 'live.enabled' && typeof value === 'boolean') {
            liveEnabled = value;
            live = value && connected ? roots.live : { status: 'idle' };
            if (live !== undefined) publish('live', live);
        } else if (value === true && key === 'network.scan') {
            network = { ...(network as Record<string, JsonValue>), scanning: false, networks: onlineNetwork.networks };
            publish('network', network);
        } else if (value === true && (key === 'network.connect' || key === 'network.disconnect')) {
            network = key === 'network.connect' ? onlineNetwork : { state: 'disconnected', internet: 'unknown', scanning: false, networks: onlineNetwork.networks };
            publish('network', network);
            live = key === 'network.connect' && liveEnabled ? (roots.live ?? { status: 'idle' }) : { status: 'idle' };
            publish('live', live);
        } else if (connected && key.startsWith('program_library.')) {
            const state = live as Record<string, JsonValue>;
            if (key === 'program_library.refresh') live = { ...state, program_library: library() };
            else if (key === 'program_library.scan_media') live = { ...state, program_media: media };
            else if (key === 'program_library.import_media' && value === mountedName) {
                localPrograms[mountedName] = 16384;
                live = { ...state, program_library: library(), program_media_import: { type: 'result' } };
            } else if (typeof value === 'string' && Object.hasOwn(localPrograms, value)) {
                if (key === 'program_library.review') live = { ...state, program_transfer: null,
                    program_review: { type: 'result', filename: value, program_bytes: localPrograms[value] ?? 0,
                        programmed_endpoint_bounds_mm: { X: [0, 80], Y: [0, 60], Z: [-2, 8] } } };
                else if (key === 'program_library.transfer') live = { ...state,
                    program_transfer: { type: 'verified', message: 'Sample transfer verified' } };
                else if (key === 'program_library.select') live = { ...state,
                    program_transfer: { type: 'selected', message: 'Sample program selected on controller' } };
            }
            if (live !== undefined && live !== state) publish('live', live);
        } else if (value === true && key === 'network.test') {
            const online = (network as Record<string, JsonValue>).internet === 'online';
            live = { ...(live as Record<string, JsonValue>), ip_test: online ? 'success' : 'failure',
                ...(online ? { public_ip: '198.51.100.10' } : { ip_test_error: 'Review network is offline' }) };
            publish('live', live);
        }
        return events;
    };
    const machineFeedback: ReviewSample['machineFeedback'] = (event, pause) => {
        const feedback = { ok: event.result.ok, delivery: event.delivery_state,
            ...(event.result.ok ? {} : { code: event.result.error.code, message: event.result.error.message }) };
        live = { ...(live as Record<string, JsonValue>), machine_request_result: feedback,
            ...(pause ? { pause_request_result: feedback } : {}) };
        return { kind: 'host_root_changed', root: 'live', value: live, now_ms: event.now_ms };
    };
    return { config, machineFeedback, id: mode === 'connected' ? 'review-v2-' + config.id : 'review-v2-disconnected', snapshot, roots, capabilities, writeSetting };
}
