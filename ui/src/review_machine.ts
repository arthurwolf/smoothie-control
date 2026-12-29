// Ours
import type { ReviewConfig } from './review_configs';
import type { CoreEffect, CoreEvent, JsonValue, MachineSnapshot, Measurement, Result } from '@smoothie-control/contracts';

/** A simulated machine owned by one reviewer session; it never accesses a transport. */
export function createReviewMachine(initial: MachineSnapshot, config: ReviewConfig): {
    advance(now: number): CoreEvent | undefined;
    sampling(): boolean;
    handle(effect: Extract<CoreEffect, { kind: 'machine_request' }>, now: number): readonly CoreEvent[];
} {
    let snapshot: MachineSnapshot = structuredClone(initial);

    /** Construct a fresh simulated observation. */
    function measurement(value: number, unit: string, now: number): Measurement {
        return { value, unit, observed_at: now, validity: 'known' };
    }

    /** Resolve controller wire letters to the profile's stable axis identifiers. */
    function axis_id(axis: string): string {
        return snapshot.configured_axes?.[axis.toUpperCase()] ?? axis.toLowerCase();
    }

    /** Update all coordinate views together so navigation and readouts agree. */
    function set_axis(axis: string, value: number, now: number): void {
        axis = axis_id(axis);
        const point = measurement(value, snapshot.axes[axis]?.unit ?? 'mm', now);
        snapshot = { ...snapshot, axes: { ...snapshot.axes, [axis]: point },
            work_axes: { ...snapshot.work_axes, [axis]: point },
            machine_axes: { ...snapshot.machine_axes, [axis]: point },
            status_work_axes: { ...snapshot.status_work_axes, [axis]: point },
            status_machine_axes: { ...snapshot.status_machine_axes, [axis]: point } };
    }

    /** Serialize the observation records in a controller reply. */
    function observations(values: Readonly<Record<string, Measurement>> | undefined): JsonValue {
        return Object.fromEntries(Object.entries(values ?? {}).map(([id, value]) => [id, { ...value }]));
    }

    /** Report configured axes and output mappings using the machine service's reply shape. */
    function profileReply(): JsonValue {
        return { profile_id: config.id, firmware_generation: 'v2', firmware_version: 'review simulation',
            reported_firmware_version: 'review simulation', configured_capabilities: { ...snapshot.capabilities },
            protocol_capabilities: { ...snapshot.capabilities }, authorization: 'review_simulation',
            observed_restrictions: snapshot.machine_state,
            axes: Object.entries(config.axisMap).map(([wire, id]) => ({
                id, wire_axis: wire, unit: snapshot.axes[id]?.unit ?? 'mm', position_coordinates: 'work',
                homing_observation: 'query.homing', limits: { ...config.axisLimits[id] },
            })),
            outputs: config.outputs.map(({ id, kind, unit, min, max }) => ({
                id, kind, unit, min, max, readable: true, writable: true,
            })),
        };
    }

    /** Apply a simulated halt observation without involving a controller. */
    function stopMachine(code: string): void {
        snapshot = { ...snapshot, machine_state: 'Alarm', job: { ...snapshot.job, state: 'stopped' },
            alarms: [{ code, message: 'Simulated emergency stop' }] };
    }

    const moving = new Map<string, number>();
    const systems = ['G54', 'G55', 'G56', 'G57', 'G58', 'G59', 'G59.1', 'G59.2', 'G59.3'];

    /** Select by canonical index, regardless of command source. */
    function selectSystem(index: number, now: number): boolean {
        if (!Number.isInteger(index) || index < 1 || index > systems.length) return false;
        snapshot = { ...snapshot, work_offset: measurement(index, 'index', now) };
        return true;
    }

    /** An accepted target is independent of the last sensor reading. */
    function target(id: string, value: number, now: number): void {
        snapshot = { ...snapshot, targets: { ...snapshot.targets, [id]: measurement(value, 'celsius', now) } };
        const reading = snapshot.temperatures[id];
        if (reading?.validity === 'known' && reading.value !== null && reading.value !== Math.max(value, 20)) moving.set(id, now);
        else moving.delete(id);
    }

    /** Deterministic accelerated sampling for review, bounded below by room temperature. */
    function advance(now: number): CoreEvent | undefined {
        let changed = false;
        for (const [id, start] of moving) {
            const value = snapshot.temperatures[id]?.value;
            const requested = snapshot.targets?.[id]?.value;
            if (value == null || requested == null || now <= start) continue;
            const delta = Math.max(requested, 20) - value;
            const step = (now - start) * 0.02;
            const done = Math.abs(delta) <= step;
            setTemperature(id, done ? Math.max(requested, 20) : value + Math.sign(delta) * step, now);
            if (done) moving.delete(id);
            else moving.set(id, now);
            changed = true;
        }
        if (!changed) return undefined;
        snapshot = { ...snapshot, timestamp: now };
        return { kind: 'machine_snapshot', snapshot: structuredClone(snapshot), now_ms: now };
    }

    /** Update a simulated heater observation and apply its configured temperature switch. */
    function setTemperature(id: string, value: number, now: number): void {
        const reading = measurement(value, 'celsius', now);
        snapshot = { ...snapshot, temperatures: { ...snapshot.temperatures, [id]: reading } };
        for (const rule of config.temperatureSwitches) {
            if (rule.sensor !== id) continue;
            const on = value >= rule.threshold;
            const mapping = config.outputs.find(output => output.id === rule.output);
            if (!mapping) continue;
            snapshot = { ...snapshot, outputs: { ...snapshot.outputs,
                [rule.output]: measurement(on ? mapping.max : 0, mapping.unit, now) },
                fans: snapshot.fans?.map(fan => fan.id === rule.output
                    ? { ...fan, percent: measurement(on ? 100 : 0, '%', now) } : fan) };
        }
    }

    /** Apply one intent and emit the resulting snapshot before its completion. */
    function handle(effect: Extract<CoreEffect, { kind: 'machine_request' }>, now: number): readonly CoreEvent[] {
        const intent = effect.intent;
        let value: JsonValue = { operation: intent.kind, observed: true };
        let result: Result<JsonValue> | undefined;
        switch (intent.kind) {
            case 'unlock': snapshot = { ...snapshot, machine_state: 'Idle', alarms: [] }; break;
            case 'job_move':
            case 'job_delete':
            case 'probe_search':
            case 'probe_cycle':
                result = { ok: false, error: { code: 'unsupported_intent', message: 'Review cannot simulate ' + intent.kind, retryable: false } };
                break;
            case 'connect': snapshot = { ...snapshot, connection_state: 'connected', machine_state: 'Idle' }; break;
            case 'disconnect': moving.clear(); snapshot = { ...snapshot, connection_state: 'disconnected', machine_state: 'unknown' }; break;
            case 'refresh_status': break;
            case 'query': {
                const query = intent.query_kind;
                if (query === 'firmware_identity') value = { generation: 'v2', firmware_version: 'review simulation' };
                else if (query === 'machine_config' && snapshot.interface_profile) {
                    const profile = { ...snapshot.interface_profile, status: 'ready' as const };
                    snapshot = { ...snapshot, interface_profile: profile };
                    const { fan_outputs, ...fields } = profile;
                    value = { ...fields, ...(fan_outputs ? { fan_outputs: fan_outputs.map(fan => ({ ...fan })) } : {}),
                        review_configuration: { ...config.diagnostics } };
                }
                else if (query === 'profile' || query === 'capabilities') value = profileReply();
                else if (query === 'homing') value = { homed: { ...snapshot.homed } };
                else if (query === 'position') value = { axes: observations(snapshot.axes) };
                else if (query === 'temperature') value = { temperatures: observations(snapshot.temperatures), targets: observations(snapshot.targets) };
                else if (query === 'endstops') value = { endstops: { ...snapshot.endstops }, probe: snapshot.probe ?? null };
                else if (query === 'job_progress' || query === 'job_time') value = { state: snapshot.job.state, path: snapshot.job.path ?? null, percent: snapshot.job.percent?.value ?? null, elapsed_s: snapshot.job.elapsed_s?.value ?? null, remaining_s: snapshot.job.remaining_s?.value ?? null };
                else if (['status', 'modal_state'].includes(query)) value = { operation: query, observed: true };
                else result = { ok: false, error: { code: 'unsupported_query', message: `Review simulation does not support query ${query}`, retryable: false } };
                break;
            }
            case 'home': {
                const axes = intent.axes.length ? intent.axes.map(axis_id) : Object.keys(snapshot.axes);
                for (const axis of axes) set_axis(axis, 0, now);
                snapshot = { ...snapshot, homed: { ...snapshot.homed, ...Object.fromEntries(axes.map(axis => [axis, 'known_homed' as const])) } };
                break;
            }
            case 'jog': set_axis(intent.axis, (snapshot.axes[axis_id(intent.axis)]?.value ?? 0) + intent.delta, now); break;
            case 'move_absolute_xy': set_axis('X', intent.absolute_target.x, now); set_axis('Y', intent.absolute_target.y, now); break;
            case 'set_output': {
                const reading = measurement(intent.value, intent.unit, now);
                const id = intent.output_id;
                if (config.outputs.some(output => output.id === id && output.kind === 'heater')) {
                    target(id, intent.value, now);
                    break;
                }
                snapshot = { ...snapshot, outputs: { ...snapshot.outputs, [id]: reading }, targets: { ...snapshot.targets, [id]: reading } };
                if (id === snapshot.interface_profile?.spindle_output || id === 'spindle') snapshot = { ...snapshot, spindle: { speed: reading } };
                if (id === 'laser') snapshot = { ...snapshot, laser: { power: reading } };
                if (snapshot.fans?.some(fan => fan.id === id)) {
                    const percent = measurement(intent.unit === 'pwm' ? intent.value * 100 / 255 : intent.value * 100, '%', now);
                    snapshot = { ...snapshot, fans: snapshot.fans.map(fan => fan.id === id ? { ...fan, percent } : fan) };
                }
                break;
            }
            case 'job_list': {
                const listing = snapshot.job_listing ?? { entries: [], complete: true };
                snapshot = { ...snapshot, job_listing: listing };
                value = { entries: listing.entries.map(entry => ({ ...entry })), complete: listing.complete, size_available: false };
                break;
            }
            case 'job_select': snapshot = { ...snapshot, job: { ...snapshot.job, path: intent.path, state: 'selected' } }; break;
            case 'job_start': snapshot = { ...snapshot, machine_state: 'Run', job: { ...snapshot.job, path: intent.path ?? snapshot.job.path, state: 'running' } }; break;
            case 'job_pause': snapshot = { ...snapshot, machine_state: 'Hold', job: { ...snapshot.job, state: 'paused' } }; break;
            case 'job_resume': snapshot = { ...snapshot, machine_state: 'Run', job: { ...snapshot.job, state: 'running' } }; break;
            case 'job_cancel': snapshot = { ...snapshot, machine_state: 'Idle', job: { ...snapshot.job, state: 'cancelled' } }; break;
            case 'stop': stopMachine('review_stop'); value = { halt_reported: true, physical_stop_verified: false }; break;
            case 'set_override': snapshot = { ...snapshot, overrides: { ...snapshot.overrides, [intent.target]: measurement(intent.percent, '%', now) } }; break;
            case 'set_babystep': set_axis(intent.axis, (snapshot.axes[axis_id(intent.axis)]?.value ?? 0) + intent.delta, now); break;
            case 'set_z_offset': set_axis('Z', intent.value, now); break;
            case 'set_tool': snapshot = { ...snapshot, tool: measurement(intent.tool, '', now) }; break;
            case 'set_work_offset': {
                if (!selectSystem(intent.index, now)) {
                    result = { ok: false, error: { code: 'invalid_work_system', message: 'Select G54 through G59.3.', retryable: false } };
                    break;
                }
                for (const axis of intent.zero_axes ?? []) set_axis(axis, 0, now);
                break;
            }
            case 'console_command': {
                const command = intent.text.trim().toUpperCase();
                const fanCommand = /^M(106|107)(?:\.(\d+))?(?: S(\d+))?$/.exec(command);
                if (command === 'M999' || command === '$X') snapshot = { ...snapshot, machine_state: 'Idle', alarms: [] };
                else if (command === 'M112') stopMachine('review_stop');
                else if (command === 'M119') value = { endstops: { ...snapshot.endstops }, probe: snapshot.probe ?? null };
                else if (command === 'M906' || command === 'M907') value = { currents: config.diagnostics['current control'] ?? null };
                else if (command === 'G29' && config.diagnostics.zprobe) {
                    const settings = config.diagnostics.zprobe;
                    const strategy = typeof settings === 'object' && settings !== null && 'leveling' in settings ? settings.leveling ?? null : null;
                    value = { strategy, simulated: true, deviation_mm: 0.06 };
                }
                else if (command === 'G30' && snapshot.interface_profile?.probe) {
                    snapshot = { ...snapshot, probe: 'triggered' };
                    value = { probe: 'triggered', z: snapshot.axes.z?.value ?? null };
                }
                else if (command === 'M8' || command === 'M7' || command === 'M9') {
                    const on = command !== 'M9';
                    snapshot = { ...snapshot, coolant: on ? 'on' : 'off', outputs: { ...snapshot.outputs,
                        coolant_flood: measurement(command === 'M8' ? 1 : 0, 'bool', now) } };
                }
                else if (systems.includes(command)) selectSystem(systems.indexOf(command) + 1, now);
                else if (/^T\d+$/.test(command)) snapshot = { ...snapshot, tool: measurement(Number(command.slice(1)), '', now) };
                else if (command === 'G28') { for (const axis of Object.keys(snapshot.axes)) set_axis(axis, 0, now); snapshot = { ...snapshot, homed: Object.fromEntries(Object.keys(snapshot.axes).map(axis => [axis, 'known_homed' as const])) }; }
                else if (command === 'M105' || command === 'M114' || command === 'M84' || command === 'M701' || command === 'M702') value = { operation: 'console_command', observed: true };
                else if (fanCommand) {
                    const id = snapshot.fans?.[Number(fanCommand[2] ?? 0)]?.id;
                    if (!id) {
                        result = { ok: false, error: { code: 'missing_output', message: 'The sample has no matching fan output.', retryable: false } };
                        break;
                    }
                    const pwm = fanCommand[1] === '107' ? 0 : Math.min(255, Number(fanCommand[3] ?? 255));
                    const unit = snapshot.outputs[id]?.unit ?? 'pwm';
                    const output = measurement(unit === 'bool' ? Number(pwm > 0) : pwm, unit, now);
                    snapshot = { ...snapshot, outputs: { ...snapshot.outputs, [id]: output },
                        fans: snapshot.fans?.map(fan => fan.id === id ? { ...fan, percent: measurement(pwm * 100 / 255, '%', now) } : fan) };
                }
                else if (/^M(?:104|140) S\d+$/.test(command)) {
                    const id = command.startsWith('M104') ? snapshot.interface_profile?.hotend_output : snapshot.interface_profile?.bed_output;
                    if (id) target(id, Number(command.slice(6)), now);
                    else result = { ok: false, error: { code: 'missing_output', message: 'The sample has no matching heater.', retryable: false } };
                }
                else result = { ok: false, error: { code: 'unsupported_command', message: 'This console command is not simulated in review.', retryable: false } };
                break;
            }
            default: {
                const unexpected: never = intent;
                result = { ok: false, error: { code: 'unsupported_intent', message: 'Unknown review operation ' + String(unexpected), retryable: false } };
            }
        }
        snapshot = { ...snapshot, timestamp: now };
        return [
            { kind: 'machine_snapshot', snapshot: structuredClone(snapshot), now_ms: now },
            { kind: 'machine_completed', key: effect.key, result: result ?? { ok: true, value }, delivery_state: 'not_sent', now_ms: now },
        ];
    }
    return { handle, advance, sampling: () => moving.size > 0 };
}
