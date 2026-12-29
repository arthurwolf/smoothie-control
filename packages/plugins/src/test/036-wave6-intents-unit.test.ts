import { describe, expect, it } from 'bun:test';
import { route_operation, type OperationScope } from '../operations';
import { required_capability } from '../policy';
import type { GuestRequest } from '../abi/codec';
import { DEFAULT_BUDGETS } from '../limits';
const key = { session_id: 7, request_id: 42 };
const scope = (): OperationScope => ({ session_id: 7, plugin_id: 'fixture', interface_id: 'revision', package_id: 'package', dialogs: new Set(['own']), scene_revision: 0 });
const route = (intent: object) => route_operation({ abi_version: 1, request_id: 0, operation: 'machine.request', payload: { intent } } as GuestRequest, key, scope(), { ...DEFAULT_BUDGETS });
const capability = (intent: object) => required_capability({ abi_version: 1, request_id: 0, operation: 'machine.request', payload: { intent } } as GuestRequest);

/** Wave 6 machine intents reach plugins as closed canonical shapes with distinct capabilities. */
describe('wave 6 machine intents', () => {
  it('should accept the five canonical intents', () => {
    for (const intent of [{ kind: 'set_override', target: 'feed', percent: 110 }, { kind: 'set_babystep', axis: 'z', delta: 0.05 }, { kind: 'set_z_offset', value: -0.2 }, { kind: 'set_tool', tool: 2 }, { kind: 'set_work_offset', index: 2 }, { kind: 'set_work_offset', index: 2, zero_axes: ['x', 'y'] }]) expect(route(intent).ok).toBe(true);
  });
  it('should reject unknown fields, authority claims, wrong types and bad axes', () => {
    for (const intent of [{ kind: 'set_override', target: 'feed', percent: 'high' }, { kind: 'set_override', target: 'feed' }, { kind: 'set_override', target: 'feed', percent: Infinity }, { kind: 'set_tool', tool: 1, grant_ref: 'guest' }, { kind: 'set_babystep', axis: 'z', delta: null }, { kind: 'set_work_offset', index: 1, zero_axes: 'x' }, { kind: 'set_work_offset', index: 1, zero_axes: [1] }, { kind: 'set_work_offset', index: 1, zero_axes: ['a', 'b', 'c', 'd'] }, { kind: 'set_z_offset', value: 'x', extra: 1 }]) expect(route(intent).ok).toBe(false);
  });
  it('should map each intent to a mutation capability and never to observe', () => {
    expect(capability({ kind: 'set_override' })).toBe('machine.output');
    expect(capability({ kind: 'set_z_offset' })).toBe('machine.output');
    expect(capability({ kind: 'set_tool' })).toBe('machine.output');
    expect(capability({ kind: 'set_work_offset' })).toBe('machine.output');
    expect(capability({ kind: 'set_babystep' })).toBe('machine.movement');
  });
});

it('should distinguish observation, job changes, movement and unknown requests', () => {
  expect(capability({kind:'query'})).toBe('machine.observe');
  expect(capability({kind:'probe_search'})).toBe('machine.movement');
  expect(capability({kind:'job_move'})).toBe('machine.job');
  expect(capability({kind:'job_delete'})).toBe('machine.job');
  expect(capability({kind:'unlock'})).toBe('machine.console');
  expect(capability({kind:'unknown'})).toBe('');
});
