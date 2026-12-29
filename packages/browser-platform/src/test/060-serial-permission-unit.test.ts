import { describe, expect, it } from 'bun:test';
import type { MachineEvent, TransportLimits, Result } from '@smoothie-control/contracts';
import { SerialTransport } from '../transport/serial_transport';
import { TransportRegistry } from '../transport/transport_registry';
import { BrowserAuthorizationPolicy } from '../composition/authorization_policy';
import type { SerialPortFacade } from '../transport/types';

const key = { session_id: 1, request_id: 1 };
function unwrap<T>(result: Result<T>): T { if (!result.ok) throw new Error(result.error.code); return result.value; }
const limits: TransportLimits = { max_receive_bytes: 16, max_write_bytes: 16, max_queue_depth: 2, max_receive_work_per_turn: 16, connect_timeout_ms: 100, read_timeout_ms: 100, write_timeout_ms: 100 };
describe('serial permission and resource ownership', () => {
 it('should release both stream locks and close only the selected port after writes', async () => {
  const events: MachineEvent[] = []; const writes: number[][] = []; let closed = 0; let cancelled = 0;
  const port: SerialPortFacade = {
   readable: new ReadableStream<Uint8Array>({ cancel() { cancelled++; } }),
   writable: new WritableStream<Uint8Array>({ write(bytes) { writes.push([...bytes]); } }),
   async open(options) { expect(options.baudRate).toBe(115200); }, async close() { closed++; },
  };
  const transport = new SerialTransport(port, { limits, now_ms: () => 1, emit: event => { events.push(event); return { ok: true, value: undefined }; } });
  expect((await transport.open(key, { kind: 'serial', baud_rate: 115200 })).ok).toBe(true);
  const bytes = new Uint8Array([1, 2]); const write = transport.write({ ...key, request_id: 2 }, bytes); bytes[0] = 99; await write;
  expect(writes).toEqual([[1, 2]]); expect(events.at(-1)).toMatchObject({ kind: 'transport_write_completed', delivery_state: 'sent_unacknowledged', accepted_bytes: 2 });
  await transport.dispose(); await transport.dispose(); expect(closed).toBe(1); expect(cancelled).toBe(1);
  expect(port.readable!.locked).toBe(false); expect(port.writable!.locked).toBe(false);
  await transport.write(key, new Uint8Array([1])); expect(events.at(-1)).toMatchObject({ kind: 'transport_error', delivery_state: 'not_sent' });
 });
 it('should refuse fabricated serial tokens without opening or requesting a port', async () => {
  const events: MachineEvent[] = []; let permissions = 0;
  const registry = new TransportRegistry({ origin: 'https://host.invalid', secure_context: true, fetch, create_websocket: () => { throw new Error('Unexpected socket'); }, serial: {
   async requestPort() { permissions++; throw new Error('Unexpected permission'); }, async getPorts() { return []; }, addEventListener() {}, removeEventListener() {},
  } }, { limits, now_ms: () => 0, emit: event => { events.push(event); return { ok: true, value: undefined }; } }, () => 'host-token');
  await registry.route({ kind: 'open_transport', key, config: { kind: 'serial', baud_rate: 115200, port_id: 'content-forged-token' } });
  expect(permissions).toBe(0); expect(events.at(-1)).toMatchObject({ kind: 'transport_error', error: { code: 'serial_permission_required' }, delivery_state: 'not_sent' });
  await registry.route({ kind: 'close_transport', key });
  expect(events).toHaveLength(2);
  expect(events.at(-1)).toEqual({ kind: 'transport_closed', key, now_ms: 0 });
  await registry.route({ kind: 'write_bytes', key, bytes: new Uint8Array([1]) });
  expect(events.at(-1)).toMatchObject({ kind: 'transport_error', error: { code: 'transport_closed' }, delivery_state: 'not_sent' });
  await registry.dispose();
 });
 it('should distinguish chooser cancellation from denial and allow explicit retry', async () => {
  const refusals = ['NotFoundError', 'AbortError', 'SecurityError', 'NotAllowedError'];
  const port: SerialPortFacade = {
   readable: null, writable: null,
   async open() { throw new Error('Choosing a port must not open it'); },
   async close() {},
  };
  let requests = 0;
  let tokens = 0;
  const registry = new TransportRegistry({
   origin: 'https://host.invalid', secure_context: true, fetch,
   create_websocket: () => { throw new Error('Unexpected socket'); },
   serial: {
    async requestPort() {
     const name = refusals[requests++];
     if (name) throw new DOMException('Synthetic chooser refusal', name);
     return port;
    },
    async getPorts() { return []; }, addEventListener() {}, removeEventListener() {},
   },
  }, { limits, now_ms: () => 0, emit: () => { throw new Error('Unexpected transport event'); } },
  () => { tokens++; return 'chosen-port'; });
  for (const code of ['cancelled', 'cancelled', 'permission_denied', 'permission_denied']) {
   expect(await registry.pick_serial_port()).toMatchObject({ ok: false, error: { code } });
  }
  expect(tokens).toBe(0);
  expect(await registry.pick_serial_port()).toEqual({ ok: true, value: 'chosen-port' });
  expect(requests).toBe(5);
  expect(tokens).toBe(1);
  await registry.dispose();
 });
 it('should keep a long pickup bound to one run until expiry or cancellation',()=>{
  const policy=new BrowserAuthorizationPolicy(()=>'pickup');
  const owner={service:'core' as const,session_id:1,screen_instance_id:2,node_id:'probe_start'};
  const selection={session:1,routine:'fit_probe',run:4,values:{},options:{}};
  const start={kind:'probe_cycle' as const,target:'start' as const,selection};
  const grant=unwrap(policy.mint_probe(owner,start,0));
  expect(unwrap(policy.authorize(grant,owner,start,32000)).allowed).toBe(true);
  expect(policy.authorize(grant,owner,{...start,selection:{...selection,run:5}},32000).ok).toBe(false);
  expect(policy.authorize(grant,owner,{...start,target:'apply'},32000).ok).toBe(false);
  expect(unwrap(policy.authorize(grant,owner,start,300000)).allowed).toBe(false);
  policy.revoke(grant);
  expect(policy.authorize(grant,owner,start,33000).ok).toBe(false);
 });
 it('should bind grants to owner identity, permitted intent, expiry and revocation', () => {
  const policy = new BrowserAuthorizationPolicy(() => 'opaque-test-token');
  const origin = { service: 'core' as const, session_id: 1, screen_instance_id: 9 };
  const grant = unwrap(policy.mint(origin, ['stop'], 100));
  const intent = { kind: 'stop' as const };
  const valid = policy.authorize(grant, origin, intent, 99); expect(valid.ok && valid.value.allowed).toBe(true);
  expect(policy.authorize(grant, { ...origin, screen_instance_id: 10 }, intent, 99).ok).toBe(false);
  const expired = policy.authorize(grant, origin, intent, 100); expect(expired.ok && expired.value.allowed).toBe(false);
  policy.revoke(grant); expect(policy.authorize(grant, origin, intent, 0).ok).toBe(false);
 });
 it('should preserve existing grants and retry an entropy collision without aliasing owners', () => {
  const tokens = ['collision', 'collision', 'unique'];
  const policy = new BrowserAuthorizationPolicy(() => tokens.shift() ?? 'exhausted');
  const first_owner = { service: 'core' as const, session_id: 1, screen_instance_id: 1 };
  const second_owner = { service: 'core' as const, session_id: 1, screen_instance_id: 2 };
  const first = unwrap(policy.mint(first_owner, ['stop'], 100));
  const second = unwrap(policy.mint(second_owner, ['stop'], 100));
  const original = policy.authorize(first, first_owner, { kind: 'stop' }, 1);
  expect(original.ok && original.value.allowed).toBe(true);
  expect(second.token).not.toBe(first.token);
 });
 it('should fail boundedly on exhausted or throwing entropy without revoking a live grant', () => {
  let calls = 0; const policy = new BrowserAuthorizationPolicy(() => { calls++; return 'same'; });
  const owner = { service: 'platform' as const, session_id: 1 };
  const first = unwrap(policy.mint(owner, ['disconnect'], 100));
  expect(policy.mint(owner, ['disconnect'], 100).ok).toBe(false); expect(calls).toBe(9);
  const allowed = policy.authorize(first, owner, { kind: 'disconnect' }, 1); expect(allowed.ok && allowed.value.allowed).toBe(true);
  const broken = new BrowserAuthorizationPolicy(() => { throw new Error('unavailable'); });
  expect(broken.mint(owner, ['disconnect'], 100)).toMatchObject({ ok: false, error: { code: 'grant_entropy' } });
 });
});
