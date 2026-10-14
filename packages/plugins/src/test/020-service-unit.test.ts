import { describe, it, expect } from 'bun:test';
import type { PluginConfig, PluginEffect, PluginEvent, PluginRequest, RequestKey } from '../../../contracts/src/index';
import { SerialPluginService } from '../service';
import type { EnginePort } from '../engine';
import { DEFAULT_BUDGETS } from '../limits';
import { fixture_module } from './fixture-module';
const config: PluginConfig = { limits: { max_module_bytes: 524288, max_memory_pages: 32, max_stack_bytes: 32768, max_guest_calls: 8, max_event_bytes: 65536, max_queue_depth: 32, max_handles: 128, max_asset_bytes: 1024, max_scene_nodes: 256, execution_timeout_ms: 1000 }, capability_policy: { state: true, assets: true }, engine_options: { allow_untrusted: true, hard_interrupt_available: true } };
function harness(hard_interruption_supported = true) {
  const calls: Parameters<EnginePort['call']>[0][] = [], loads: Parameters<EnginePort['load']>[0][] = [], terminated: number[] = [];
  const engine: EnginePort = { hard_interruption_supported, load: input => { loads.push(input); return { ok: true, value: undefined }; }, call: input => { calls.push(input); return { ok: true, value: undefined }; }, update_grants: () => {}, terminate: id => { terminated.push(id); return hard_interruption_supported; }, dispose: () => {} };
  const service = new SerialPluginService(config, { ...DEFAULT_BUDGETS }); expect(service.bind_engine(engine).ok).toBe(true);
  const dispatch = (event: PluginEvent): readonly PluginEffect[] => { const result = service.dispatch(event); expect(result.ok).toBe(true); if (!result.ok) throw new Error(result.error.message); return result.value; };
  const request = (value: PluginRequest, key: RequestKey = { session_id: 99, request_id: 1 }): readonly PluginEffect[] => dispatch({ kind: 'request', now_ms: 0, key, request: value });
  const load = (trusted = false): readonly PluginEffect[] => {
    request({ kind: 'load', plugin_id: 'fixture', asset: { package_revision: 'revision', path: 'fixture.wasm' }, permissions: ['state', 'assets'] });
    return request({ kind: 'host_response', key: { session_id: 99, request_id: 1 }, result: { ok: true, value: null }, bytes: fixture_module(), integrity_verified: true, trusted });
  };
  const ready = (): void => { load(); dispatch({ kind: 'execution_finished', now_ms: 0, key: loads[0]!.key, result: { ok: true, value: null } }); expect(service.set_grants(1, { active: true, revision: 1, declared: ['state', 'assets'], host: ['state', 'assets'], user: ['state', 'assets'], machine: ['state', 'assets'] }).ok).toBe(true); request({ kind: 'start', plugin_id: 'fixture', entry: 'main' }, { session_id: 99, request_id: 2 }); };
  return { service, calls, loads, terminated, dispatch, request, load, ready };
}
describe('serialized plugin lifecycle', () => {
  it('should retire a failed engine load without invoking guest shutdown', () => {
    const h = harness(); h.load();
    h.dispatch({ kind: 'execution_finished', now_ms: 0, key: h.loads[0]!.key, result: { ok: false, error: { code: 'engine_load_failed', message: 'fixture rejection', retryable: false } } });
    expect(h.calls).toHaveLength(0); expect(h.terminated).toContain(1);
  });
  it('should await engine readiness before reporting load success', () => {
    const h = harness(); expect(h.load().some(e => e.kind === 'request_completed')).toBe(false);
    const effects = h.dispatch({ kind: 'execution_finished', key: h.loads[0]!.key, now_ms: 0, result: { ok: true, value: null } });
    expect(effects.filter(e => e.kind === 'request_completed')).toHaveLength(1);
  });
  it('should reject untrusted cooperative engines before loading the guest', () => {
    const h = harness(false); const effects = h.load(); expect(h.loads).toHaveLength(0);
    expect(effects.some(e => e.kind === 'request_completed' && !e.result.ok && e.result.error.code === 'containment_unavailable')).toBe(true);
  });
  it('should stage initialization effects and retire them without execution after an init trap', () => {
    const h = harness(); h.ready();
    const staged = h.dispatch({ kind: 'guest_request', session_id: 1, now_ms: 0, request: { operation: 'state.set', request_id: 1, payload: { key: 'x', value: 42 } } });
    expect(staged.some(e => e.kind === 'state_request')).toBe(false);
    const effects = h.dispatch({ kind: 'execution_trapped', key: h.calls[0]!.key, now_ms: 0, error: { code: 'guest_trap', message: 'fixture trap', retryable: false } });
    expect(effects.some(e => e.kind === 'state_request')).toBe(false);
    expect(effects.find(e => e.kind === 'retire_scope')).toMatchObject({ pending_keys: [{ session_id: 1, request_id: 1 }] });
  });
  it('should release staged requests after successful init and retire external keys on stop', () => {
    const h = harness(); h.ready();
    h.dispatch({ kind: 'guest_request', session_id: 1, now_ms: 0, request: { operation: 'state.get', request_id: 1, payload: { key: 'x' } } });
    const effects = h.dispatch({ kind: 'execution_finished', key: h.calls[0]!.key, now_ms: 0, result: { ok: true, value: null } });
    expect(effects.find(e => e.kind === 'state_request')).toMatchObject({ operation: 'get', key: { session_id: 1, request_id: 1 } });
    const stopped = h.request({ kind: 'stop', plugin_id: 'fixture' }, { session_id: 99, request_id: 3 });
    expect(stopped.find(e => e.kind === 'retire_scope')).toMatchObject({ pending_keys: [{ session_id: 1, request_id: 1 }] });
    const late = h.request({ kind: 'host_response', key: { session_id: 1, request_id: 1 }, result: { ok: true, value: 123 } });
    expect(late).toHaveLength(0); expect(h.service.diagnostics().late_callbacks).toBe(1);
  });
  it('should preserve ownership on cooperative timeout until actual return', () => {
    const h = harness(false); h.load(true);
    const effects = h.dispatch({ kind: 'deadline_expired', key: h.loads[0]!.key, now_ms: 1000 });
    expect(effects.some(e => e.kind === 'diagnostic' && e.error.code === 'containment_unavailable')).toBe(true);
    expect(effects.some(e => e.kind === 'retire_scope')).toBe(true);
  });
});
