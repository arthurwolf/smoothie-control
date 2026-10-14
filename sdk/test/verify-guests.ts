/** Runtime ABI interoperability harness. Requests are captured in memory; no machine I/O exists. */
import { strict as assert } from 'node:assert';
import { decode_request } from '../../packages/plugins/src/abi/codec';
import { inspect_module } from '../../packages/plugins/src/abi/module';
import { call_with_bytes, guest_span, type GuestExports } from '../../packages/plugins/src/abi/memory';
import { DEFAULT_BUDGETS } from '../../packages/plugins/src/limits';
import { route_operation, type OperationScope } from '../../packages/plugins/src/operations';
import { finalize_assemblyscript } from '../assemblyscript/finalize';
const directory = Bun.argv[2];
if (!directory) throw new Error('Pass the directory containing compiled SDK test guests');
const selected = Bun.argv.slice(3);
const languages = ['c', 'cpp', 'assemblyscript', 'rust'] as const;
if (selected.some(language => !languages.includes(language as typeof languages[number])) || new Set(selected).size !== selected.length) throw new Error('Language selection must contain distinct supported language names');
const encoder = new TextEncoder();
for (const [language, expected_requests] of [['c', 10], ['cpp', 10], ['assemblyscript', 10], ['rust', 10]] as const) {
 if (selected.length && !selected.includes(language)) continue;
 for (const delivery_mode of ['push', 'pull'] as const) {
  for (const scenario of ['success', 'host_error', 'retirement'] as const) {
  const file: ReturnType<typeof Bun.file> = Bun.file(`${directory}/${language}.wasm`);
  if (!(await file.exists())) throw new Error(`Missing required ${language} compiled fixture`);
  const bytes: Uint8Array = new Uint8Array(await file.arrayBuffer());
  if(language==='assemblyscript'&&delivery_mode==='push'&&scenario==='success'){
    const raw: ReturnType<typeof Bun.file>=Bun.file(`${directory}/assemblyscript-raw.wasm`);assert.equal(await raw.exists(),true,'Raw compiler output required for finalizer qualification');
    assert.deepEqual(finalize_assemblyscript(new Uint8Array(await raw.arrayBuffer())),bytes,'Current finalizer reproduces accepted compiled artifact');
  }
  const inspection = inspect_module(bytes, { ...DEFAULT_BUDGETS }); assert.equal(inspection.ok, true, JSON.stringify(inspection));
  let guest: GuestExports & { fixture_completions(): number; fixture_failures(): number; fixture_retired(): number; fixture_invalid_results(): number; fixture_has_state(): number };
  const scope: OperationScope = { session_id: 1, plugin_id: 'fixture', package_id: 'package', package_revision: 'fixture', scene_revision: 0, dialogs: new Set(), used_dialogs: new Set() };
  const events: Uint8Array[] = [];
  const requests: ReturnType<typeof decode_request>[] = [];
  const imports = { smoothie_control_v1: {
    host_request: (ptr: number, length: number): number => {
      const span = guest_span(guest.memory, ptr >>> 0, length >>> 0); assert.ok(span);
      const request = decode_request(span.slice(), { ...DEFAULT_BUDGETS }); assert.equal(request.ok, true, JSON.stringify(request));
      if (!request.ok) return -1;
      const routed = route_operation(request.value, { session_id: 1, request_id: requests.length + 1 }, scope, { ...DEFAULT_BUDGETS });
      assert.equal(routed.ok, true, `${language} operation payload: ${JSON.stringify(routed)}`);
      if (!routed.ok) return -1;
      if (routed.value.opened_dialog) { scope.dialogs.add(routed.value.opened_dialog); scope.used_dialogs!.add(routed.value.opened_dialog); }
      if (routed.value.scene_revision) scope.scene_revision = routed.value.scene_revision;
      requests.push(request); return requests.length;
    },
    host_read_event: (pointer: number, capacity: number): number => {
      const event = events[0]; if (!event) return 0;
      if (!pointer && !capacity) return event.length;
      if (capacity < event.length) return -2;
      const target = guest_span(guest.memory, pointer >>> 0, event.length); if (!target) return -1;
      target.set(event); events.shift(); return event.length;
    },
    host_log: (): number => 0,
    host_now_ms: (): number => 123.5,
  } };
  const instance = await WebAssembly.instantiate(new Uint8Array(bytes).buffer, imports);
  guest = instance.instance.exports as unknown as typeof guest;
  assert.equal(guest.sc_abi_version(), 1);
  const deliver = (bytes: Uint8Array): number => {
    if (delivery_mode === 'push') return call_with_bytes(guest, 'sc_on_event', bytes);
    events.push(bytes); const status = guest.sc_on_event(0, 0); assert.equal(events.length, 0, `${language} pull consumption`); return status;
  };
  const initialization = encoder.encode(JSON.stringify({ abi_version: 1, instance_id: 1, session_id: 1, package_revision: 'fixture', locale: null, theme_id: null, viewport: null, entry: 'test', payload: null, capabilities: ['state', 'navigation', 'dialogs', 'machine.observe', 'sound', 'assets', 'scene'], limits: { ...DEFAULT_BUDGETS }, delivery_mode }));
  assert.equal(call_with_bytes(guest, 'sc_init', initialization), 0, `${language} initialization`);
  assert.equal(requests.length, expected_requests, `${language} accepted requests`);
  assert.equal(guest.fixture_has_state(), 1, `${language} initial capability`);
  for (let index = 0; scenario !== 'retirement' && index < requests.length; index++) {
    const response = encoder.encode(JSON.stringify(scenario === 'success'
      ? { abi_version: 1, request_id: index + 1, ok: true, result: { text: '€ 🛠', values: [null, true, 42] } }
      : { abi_version: 1, request_id: index + 1, ok: false, error: { code: 'permission_denied', message: 'Denied € 🛠', retryable: false, details: { delivery_state: 'not_sent' } } }));
    assert.equal(deliver(response), 0, `${language} completion ${index + 1}`);
    assert.ok(deliver(response) < 0, `${language} duplicate terminal rejected`);
  }
  assert.equal(guest.fixture_completions(), scenario === 'retirement' ? 0 : expected_requests, `${language} callback ownership`);
  const revoked = encoder.encode(JSON.stringify({ abi_version: 1, request_id: 0, event: 'capabilities_changed', sequence: 1, payload: { active: false, capabilities: [] } }));
  assert.equal(deliver(revoked), 0, `${language} revocation delivery`);
  assert.equal(guest.fixture_has_state(), 0, `${language} revoked capability`);
  assert.ok(deliver(revoked) < 0, `${language} replayed event rejected`);
  assert.equal(guest.sc_shutdown(), 0, `${language} shutdown`);
  assert.equal(guest.sc_shutdown(), 0, `${language} repeated shutdown`);
  assert.equal(guest.fixture_completions(), expected_requests, `${language} exactly once callbacks`);
  assert.equal(guest.fixture_failures(), scenario === 'success' ? 0 : expected_requests, `${language} error ownership`);
  assert.equal(guest.fixture_retired(), scenario === 'retirement' ? expected_requests : 0, `${language} retirement callbacks`);
  assert.equal(guest.fixture_invalid_results(), 0, `${language} typed error views`);
  const allocations: number[] = [];
  for (let index = 0; index < 32; index++) { const pointer = guest.sc_alloc(1024) >>> 0; assert.ok(pointer, `${language} reclaimed allocation ${index}`); allocations.push(pointer); }
  assert.equal(guest.sc_alloc(1024), 0, `${language} allocation ledger ceiling`);
  guest.sc_free(allocations[0]!, 1023);
  assert.equal(guest.sc_alloc(1024), 0, `${language} mismatched free preserves ownership`);
  for (const pointer of allocations) guest.sc_free(pointer, 1024);
  const reused = guest.sc_alloc(1024) >>> 0; assert.ok(reused, `${language} released ledger reuse`); guest.sc_free(reused, 1024);
  assert.ok(guest.sc_on_event(0, 0) < 0, `${language} retired admission`);
  console.log(JSON.stringify({ type: 'summary', language, delivery_mode, scenario, requests: requests.length, callbacks: guest.fixture_completions(), duplicate_rejection: true, revocation_replay_rejection: true, allocation_ledger_reused: true, result: 'passed' }));
  }
 }
}
