import { describe, expect, it } from 'bun:test';
import { decode_json, decode_request, encode_json } from '../abi/codec';
import { decode_asset_text } from '../abi/asset_text';
import { call_with_bytes, guest_span, type GuestExports } from '../abi/memory';
import { ByteQueue, DEFAULT_BUDGETS, intersect_declared_limits, validate_budgets } from '../limits';
import { authorize, valid_grants, type GrantSnapshot } from '../policy';
import { valid_from_worker } from '../browser/worker_protocol';
const bytes = (text: string): Uint8Array => new TextEncoder().encode(text);
const limits = { ...DEFAULT_BUDGETS };
const grants: GrantSnapshot = { declared: ['machine.movement'], host: ['machine.movement'], user: ['machine.movement'], machine: ['machine.movement'], active: true, revision: 1 };
describe('strict ABI envelopes', () => {
  for (const value of ['{"x":1,"x":2}', '{"x":1,"\\u0078":2}', '"\\ud800"', '9007199254740992', '1e999', 'true false', '[1,]', '\ufeff{}']) {
    it(`should reject malformed or ambiguous JSON ${JSON.stringify(value)}`, () => expect(decode_json(bytes(value), limits).ok).toBe(false));
  }
  it('should reject invalid UTF-8 rather than replace it', () => expect(decode_json(new Uint8Array([34, 0xc0, 0xaf, 34]), limits).ok).toBe(false));
  it('should preserve Unicode and plain mappings through encoding', () => {
    const value = { text: '🛠 €', nested: [null, false, -0.5] };
    const encoded = encode_json(value, limits); expect(encoded.ok).toBe(true);
    if (encoded.ok) expect(decode_json(encoded.value, limits)).toEqual({ ok: true, value });
  });
  it('should enforce depth and encoded byte ceilings', () => {
    expect(decode_json(bytes('[[[0]]]'), { ...limits, json_depth: 2 }).ok).toBe(false);
    expect(encode_json('€€', { ...limits, json_bytes: 7 }).ok).toBe(false);
  });
  it('should reject user-chosen request identifiers and unknown envelope fields', () => {
    const request = { abi_version: 1, request_id: 0, operation: 'state.get', payload: { key: 'x' } };
    expect(decode_request(bytes(JSON.stringify(request)), limits).ok).toBe(true);
    expect(decode_request(bytes(JSON.stringify({ ...request, request_id: 1 })), limits).ok).toBe(false);
    expect(decode_request(bytes(JSON.stringify({ ...request, origin: 'host' })), limits).ok).toBe(false);
  });
  it('should reject getters without invoking them', () => {
    let invoked = false;
    const value = Object.defineProperty({}, 'x', { enumerable: true, get() { invoked = true; return 1; } });
    expect(encode_json(value, limits).ok).toBe(false); expect(invoked).toBe(false);
  });
});
describe('budgets and ownership', () => {
  it('should intersect manifest ceilings and reject unknown limits', () => {
    const result = intersect_declared_limits(limits, { max_queue_depth: 2, max_memory_pages: 1 });
    expect(result.ok).toBe(true);
    if (result.ok) { expect(result.value.queue_depth).toBe(2); expect(result.value.pending_requests).toBe(2); expect(result.value.memory_pages).toBe(1); }
    expect(intersect_declared_limits(limits, { unknown: 2 }).ok).toBe(false);
    expect(validate_budgets({ queue_depth: 33 }).ok).toBe(false);
  });
  it('should copy queued bytes and reject overflow without losing the head', () => {
    const queue = new ByteQueue({ ...limits, queue_depth: 1 }); const input = bytes('first');
    expect(queue.push(input)).toBe(true); input[0] = 0;
    expect(queue.push(bytes('second'))).toBe(false);
    expect(new TextDecoder().decode(queue.shift())).toBe('first'); expect(queue.byte_length).toBe(0);
  });
  it('should re-acquire grown memory and free buffers after a trap', () => {
    const memory = new WebAssembly.Memory({ initial: 1, maximum: 2 }); const freed: number[][] = [];
    const guest: GuestExports = { memory, sc_alloc: () => { memory.grow(1); return 8; }, sc_free: (p, n) => { freed.push([p, n]); }, sc_init: () => { throw new Error('trap'); }, sc_on_event: () => 0, sc_shutdown: () => 0, sc_abi_version: () => 1 };
    expect(() => call_with_bytes(guest, 'sc_init', bytes('hello'))).toThrow('trap');
    expect(freed).toEqual([[8, 5]]); expect(Array.from(guest_span(memory, 8, 5)!)).toEqual(Array.from(bytes('hello')));
    expect(guest_span(memory, memory.buffer.byteLength + 1, 0)).toBeUndefined();
    expect(guest_span(memory, 0xffffffff, 2)).toBeUndefined();
  });
});
describe('capabilities and transport', () => {
  it('should require every authority and deny revocation', () => {
    const request = { abi_version: 1 as const, request_id: 0 as const, operation: 'machine.request' as const, payload: { intent: { kind: 'jog' } } };
    expect(authorize(request, grants).ok).toBe(true);
    for (const field of ['declared', 'host', 'user', 'machine'] as const) expect(authorize(request, { ...grants, [field]: [] }).ok).toBe(false);
    expect(authorize(request, { ...grants, active: false }).ok).toBe(false);
    expect(valid_grants({ ...grants, host: ['*'] })).toBe(false);
  });
  it('should allow active lifecycle finish without expanding capabilities', () => {
    expect(authorize({ abi_version: 1, request_id: 0, operation: 'lifecycle.finish', payload: {} }, { ...grants, declared: [] }).ok).toBe(true);
  });
  it('should enforce signed ABI status range on Worker completions', () => {
    const header = { protocol: 1, session_id: 1, generation: 1, sequence: 1, key: { session_id: 1, request_id: 1 }, kind: 'finished' };
    expect(valid_from_worker({ ...header, status: 0 }, 1024)).toBe(true);
    expect(valid_from_worker({ ...header, status: -2147483648 }, 1024)).toBe(true);
    expect(valid_from_worker({ ...header, status: -2147483649 }, 1024)).toBe(false);
  });
});
describe('ranged text assets', () => {
  it('should preserve incomplete scalar bytes and reject invalid partial scalars', () => {
    expect(decode_asset_text(new Uint8Array([65, 0xe2, 0x82]))).toEqual({ ok: true, value: { text: 'A', trailing_bytes: [0xe2, 0x82] } });
    expect(decode_asset_text(new Uint8Array([0xe0, 0x80])).ok).toBe(false);
    expect(decode_asset_text(new Uint8Array([0xed, 0xa0, 0x80])).ok).toBe(false);
  });
});
