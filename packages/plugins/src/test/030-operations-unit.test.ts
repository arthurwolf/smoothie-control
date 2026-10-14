import { describe, expect, it } from 'bun:test';
import { route_operation, type OperationScope } from '../operations';
import type { GuestRequest } from '../abi/codec';
import { DEFAULT_BUDGETS } from '../limits';
const key = { session_id: 7, request_id: 42 };
const scope = (): OperationScope => ({ session_id: 7, plugin_id: 'fixture', package_revision: 'revision', package_id: 'package', dialogs: new Set(['own']), scene_revision: 0 });
function route(operation: GuestRequest['operation'], payload: GuestRequest['payload']) { return route_operation({ abi_version: 1, request_id: 0, operation, payload }, key, scope(), { ...DEFAULT_BUDGETS }); }
describe('cross-service operation routes', () => {
  it('should derive machine identity and reject guest authority claims', () => {
    const result = route('machine.request', { intent: { kind: 'jog', axis: 'X', delta: 1, feed_rate: 10 } });
    expect(result.ok).toBe(true);
    if (result.ok) expect(result.value.effects[0]).toMatchObject({ kind: 'machine_request', key, origin: { service: 'plugin', session_id: 7, plugin_id: 'fixture' } });
    expect(route('machine.request', { intent: { kind: 'home', axes: ['X'], grant_ref: 'guest' } }).ok).toBe(false);
    expect(route('machine.request', { intent: { kind: 'stop' }, origin: 'platform' }).ok).toBe(false);
  });
  it('should namespace state by host package and plugin identity', () => {
    for (const operation of ['state.get', 'state.set'] as const) {
      const result = route(operation, operation === 'state.get' ? { key: 'setting' } : { key: 'setting', value: 12 });
      expect(result.ok).toBe(true);
      if (result.ok) expect(result.value.effects[0]).toMatchObject({ kind: 'state_request', key, state_key: 'package/fixture/setting' });
    }
    expect(route('state.get', { key: '../other' }).ok).toBe(false);
  });
  it('should route navigation to the core and bound paths', () => {
    expect(route('navigation.request', { action: { kind: 'back' } }).ok).toBe(true);
    expect(route('navigation.request', { action: { kind: 'navigate', target: 'screens/target.yaml', mode: 'replace' } }).ok).toBe(true);
    expect(route('navigation.request', { action: { kind: 'navigate', target: '../escape.yaml', mode: 'push' } }).ok).toBe(false);
  });
  it('should scope dialog ownership and reject foreign closures', () => {
    const result = route('dialog.open', { dialog: { id: 'question', text: 'Fixture', choices: [{ id: 'ok', label: 'OK' }], cancelable: true } });
    expect(result.ok).toBe(true);
    if (result.ok) expect(result.value.effects[0]).toMatchObject({ kind: 'dialog_request', key, dialog: { id: '7:question' } });
    expect(route('dialog.close', { dialog_id: 'own' }).ok).toBe(true);
    expect(route('dialog.close', { dialog_id: '8:foreign' }).ok).toBe(false);
  });
  it('should request bounded sound without performing I/O', () => {
    expect(route('sound.play', { tone: { frequency_hz: 440, duration_ms: 20 } }).ok).toBe(true);
    expect(route('sound.play', { asset: 'sounds/fixture.wav' }).ok).toBe(true);
    expect(route('sound.play', { asset: 'sounds/fixture.wav', tone: { frequency_hz: 440, duration_ms: 20 } }).ok).toBe(false);
    expect(route('sound.play', { tone: { frequency_hz: 440, duration_ms: 10001 } }).ok).toBe(false);
  });
  it('should preserve asset offset and encoding and cap reads', () => {
    const result = route('asset.read', { path: 'assets/data.txt', offset: 5, length: 8, encoding: 'utf8' });
    expect(result.ok).toBe(true);
    if (result.ok) expect(result.value.effects[0]).toMatchObject({ kind: 'read_plugin_asset', key, offset: 5, max_bytes: 8, encoding: 'utf8', asset: { package_revision: 'revision', path: 'assets/data.txt' } });
    expect(route('asset.read', { path: 'data', offset: 0, length: 1025, encoding: 'bytes' }).ok).toBe(false);
    expect(route('asset.read', { path: 'data', offset: Number.MAX_SAFE_INTEGER, length: 1, encoding: 'bytes' }).ok).toBe(false);
  });
  it('should validate canonical scene definitions and emit keyed adoption effects', () => {
    const result = route('scene.present', { screen: { schema_version: '0.1', id: 'fixture', root: { id: 'root', kind: 'container' } } });
    expect(result.ok).toBe(true);
    if (result.ok) expect(result.value.effects[0]).toMatchObject({ kind: 'scene_changed', key, scene_revision: 1 });
    expect(route('scene.present', { screen: { schema_version: 'future', id: 'fixture', root: { id: 'root', kind: 'container' } } }).ok).toBe(false);
  });
  it('should retain lifecycle result for terminal delivery', () => {
    expect(route('lifecycle.finish', { result: { done: true } })).toEqual({ ok: true, value: { effects: [], finish: { done: true } } });
  });
});
