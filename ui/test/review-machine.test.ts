import { expect, it } from 'bun:test';
import { createReviewMachine } from '../src/review_machine';
import type { MachineSnapshot, MachineIntent, CoreEffect } from '@smoothie-control/contracts';
import type { ReviewConfig } from '../src/review_configs';

/** Synthetic review snapshot with one temperature switch and a cold heater. */
function sample(validity = 'known') {
    const machine = createReviewMachine({
        temperatures: { bed: { value: 20, validity } }, outputs: {}, targets: {},
    } as unknown as MachineSnapshot, {
        outputs: [{ id: 'bed', kind: 'heater' }, { id: 'fan', max: 1, unit: 'normalized' }],
        temperatureSwitches: [{ sensor: 'bed', output: 'fan', threshold: 40 }],
    } as unknown as ReviewConfig);
    function apply(intent: MachineIntent) {
        const [state, completion] = machine.handle({ kind: 'machine_request', intent } as Extract<CoreEffect, { kind: 'machine_request' }>, 100);
        if (state?.kind !== 'machine_snapshot' || completion?.kind !== 'machine_completed') throw Error('Missing response');
        return { snapshot: state.snapshot, ok: completion.result.ok };
    }
    return { apply, machine };
}
it('should distinguish observed operations from unsupported review requests', () => {
    const { apply } = sample();
    expect(apply({ kind: 'probe_search', axis: 'Z', delta: -1, feed_rate: 5 }).ok).toBe(false);
    for (const target of ['review', 'start', 'discard', 'apply'] as const) {
        expect(apply({ kind: 'probe_cycle', target }).ok).toBe(false);
    }
    expect(apply({ kind: 'job_delete', path: 'example' }).ok).toBe(false);
    expect(apply({ kind: 'unlock' }).snapshot.machine_state).toBe('Idle');
});
it('should select identical work systems from console and typed requests', () => {
    const { apply } = sample();
    for (const [index, text] of ['G54','G55','G56','G57','G58','G59','G59.1','G59.2','G59.3'].entries()) {
        const typed = apply({ kind: 'set_work_offset', index: index + 1 });
        const console = apply({ kind: 'console_command', text });
        expect(console.ok && typed.ok).toBe(true);
        expect(console.snapshot.work_offset).toEqual(typed.snapshot.work_offset);
        expect(console.snapshot.work_offset?.value).toBe(index + 1);
    }
    expect(apply({ kind: 'set_work_offset', index: 10 }).ok).toBe(false);
});
it('should switch fans on measured crossings and leave stale readings alone', () => {
    const heat = { kind: 'set_output', output_id: 'bed', value: 60, unit: 'celsius' } as const;
    const { apply, machine } = sample();
    const { snapshot } = apply(heat);
    expect(snapshot.temperatures.bed?.value).toBe(20);
    expect(snapshot.targets?.bed?.value).toBe(60);
    for (const [now, fan] of [[600, 0], [1100, 1], [2100, 1]] as const) {
        const event = machine.advance(now);
        if (event?.kind !== 'machine_snapshot') throw Error('Missing update');
        expect(event.snapshot.outputs.fan?.value).toBe(fan);
    }
    expect(machine.sampling()).toBe(false);
    const stale = sample('stale');
    expect(stale.apply(heat).snapshot.temperatures.bed?.validity).toBe('stale');
    expect(stale.machine.advance(1000)).toBeUndefined();
});
