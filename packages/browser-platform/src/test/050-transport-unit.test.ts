import { describe, expect, it } from 'bun:test';
import type { MachineEvent, RequestKey, TransportLimits } from '@smoothie-control/contracts';
import { HttpTransport } from '../transport/http_transport';
import { WebsocketTransport } from '../transport/websocket_transport';
import type { BrowserTransportEnvironment } from '../transport/types';

const key: RequestKey = { session_id: 1, request_id: 1 };
const limits: TransportLimits = { max_receive_bytes: 8, max_write_bytes: 8, max_queue_depth: 2, connect_timeout_ms: 100, read_timeout_ms: 100, write_timeout_ms: 100, max_receive_work_per_turn: 8 };
function harness(fetcher: typeof fetch) {
 const events: MachineEvent[] = [];
 const environment: BrowserTransportEnvironment = { origin: 'https://host.invalid', secure_context: true, fetch: fetcher, create_websocket: () => { throw new Error('Not used by HTTP tests'); } };
 return { events, environment, context: { limits, now_ms: () => 10, emit: (event: MachineEvent) => { events.push(event); return { ok: true as const, value: undefined }; } } };
}
describe('transport delivery truth and boundaries', () => {
 it('should reject escaped endpoints before sending any controller request', async () => {
  let calls = 0; const h = harness((async () => { calls++; return new Response('ok'); }) as unknown as typeof fetch);
  const transport = new HttpTransport(h.environment, h.context); expect((await transport.open(key, { kind: 'http', base_url: 'https://controller.invalid/root/' })).ok).toBe(true);
  await transport.request({ kind: 'http_request', key, path: '../outside', method: 'POST', body: new Uint8Array([1]), headers: {} });
  expect(calls).toBe(0); expect(h.events.at(-1)).toMatchObject({ kind: 'transport_error', delivery_state: 'not_sent' }); await transport.dispose();
 });
 it('should report uncertainty after a network failure and preserve HTTP errors as protocol responses', async () => {
  const h = harness((async () => { throw new TypeError('fetch failed'); }) as unknown as typeof fetch);
  const transport = new HttpTransport(h.environment, h.context); await transport.open(key, { kind: 'http', base_url: 'https://controller.invalid/' });
  await transport.request({ kind: 'http_request', key, path: 'command', method: 'POST', body: new Uint8Array([1]), headers: {} });
  expect(h.events.at(-1)).toMatchObject({ kind: 'transport_error', delivery_state: 'outcome_unknown' }); await transport.dispose();
  const next = harness((async () => new Response('no', { status: 503 })) as unknown as typeof fetch); const second = new HttpTransport(next.environment, next.context);
  await second.open(key, { kind: 'http', base_url: 'https://controller.invalid/' });
  await second.request({ kind: 'http_request', key, path: 'command', method: 'GET', body: new Uint8Array(), headers: {} });
  expect(next.events.at(-1)).toMatchObject({ kind: 'transport_response', response: { status: 503, delivery_state: 'sent_unacknowledged' } }); await second.dispose();
 });
 it('should abort owned HTTP work and never report a successful response after disposal', async () => {
  let started: (() => void) | undefined; const ready = new Promise<void>(resolve => { started = resolve; });
  const h = harness((async (_url: unknown, options?: RequestInit) => { started!(); return await new Promise<Response>((_resolve, reject) => { options!.signal!.addEventListener('abort', () => reject(new DOMException('Aborted', 'AbortError')), { once: true }); }); }) as unknown as typeof fetch);
  const transport = new HttpTransport(h.environment, h.context); await transport.open(key, { kind: 'http', base_url: 'https://controller.invalid/' });
  const request = transport.request({ kind: 'http_request', key, path: 'command', method: 'POST', body: new Uint8Array([1]), headers: {} });
  await ready; await transport.dispose(); await request;
  expect(h.events.at(-1)).toMatchObject({ kind: 'transport_error', delivery_state: 'outcome_unknown' });
  expect(h.events.some(event => event.kind === 'transport_response')).toBe(false);
 });
 it('should refuse insecure WebSocket endpoints without creating a socket', async () => {
  const h = harness(fetch); let sockets = 0;
  const transport = new WebsocketTransport({ ...h.environment, create_websocket: () => { sockets++; throw new Error('unexpected'); } }, h.context);
  expect((await transport.open(key, { kind: 'websocket', url: 'ws://controller.invalid/' })).ok).toBe(false); expect(sockets).toBe(0); await transport.dispose();
 });
 it('should refresh independent probe feedback before delivering unwrapped V2 status fields', async () => {
  const h=harness(fetch);
  const socket={onopen:null as WebSocket['onopen'],onmessage:null as WebSocket['onmessage'],close(){}};
  const facade=socket as unknown as WebSocket;
  const order:string[]=[];
  let finish!:()=>void;
  const delivered=new Promise<void>(resolve=>{finish=resolve;});
  const transport=new WebsocketTransport({...h.environment,create_websocket:()=>facade},{
   ...h.context,emit(event){
    if(event.kind==='transport_data'){
     order.push(new TextDecoder().decode(event.bytes));
     if(order.length>=3)finish();
    }
    return h.context.emit(event);
   }
  },async()=>{order.push('feedback');});
  const opened=transport.open(key,{kind:'websocket',url:'wss://controller.invalid/'});
  socket.onopen!.call(facade,new Event('open'));
  expect((await opened).ok).toBe(true);
  for(const data of ['Idle','|MPos:0'])socket.onmessage!.call(facade,new MessageEvent('message',{data}));
  await delivered;
  expect(order).toEqual(['Idle','feedback','|MPos:0']);
  await transport.dispose();
 });
 it('should charge queue delay once per fragmented status and reset at line boundaries',async()=>{
  const h=harness(fetch);
  const socket={onopen:null as WebSocket['onopen'],onmessage:null as WebSocket['onmessage'],close(){}};
  const facade=socket as unknown as WebSocket;
  let clock=0;
  const delays:number[]=[];
  let finish!:()=>void;
  const delivered=new Promise<void>(resolve=>{finish=resolve;});
  const transport=new WebsocketTransport({...h.environment,create_websocket:()=>facade},{
   ...h.context,limits:{...limits,max_queue_depth:4},now_ms:()=>clock,emit(event){
    const result=h.context.emit(event);
    if(h.events.filter(item=>item.kind==='transport_data').length===4)finish();
    return result;
   }
  },async(delay=0)=>{delays.push(delay);clock+=500;});
  const opened=transport.open(key,{kind:'websocket',url:'wss://controller.invalid/'});
  socket.onopen!.call(facade,new Event('open'));
  expect((await opened).ok).toBe(true);
  for(const data of ['Idle','|MPos:0','|F:0\n','Idle|S:0']){
   socket.onmessage!.call(facade,new MessageEvent('message',{data}));
   clock+=10;
  }
  await delivered;
  expect(delays).toEqual([40,510]);
  await transport.dispose();
 });
 it('should bound WebSocket sends and discard queued messages after retirement', async () => {
  const h = harness(fetch); const sent: Uint8Array[] = []; let closes = 0;
  const socket = {
   readyState: 1, bufferedAmount: 0, binaryType: 'blob',
   onopen: null as WebSocket['onopen'], onclose: null as WebSocket['onclose'],
   onerror: null as WebSocket['onerror'], onmessage: null as WebSocket['onmessage'],
   send(bytes: Uint8Array) { sent.push(bytes); }, close() { closes++; },
  };
  const facade = socket as unknown as WebSocket;
  const transport = new WebsocketTransport({ ...h.environment, create_websocket: () => facade }, h.context);
  const opened = transport.open(key, { kind: 'websocket', url: 'wss://controller.invalid/' });
  socket.onopen!.call(facade, new Event('open')); expect((await opened).ok).toBe(true);
  const bytes = new Uint8Array([1, 2]); await transport.write(key, bytes); bytes[0] = 99;
  expect([...sent[0]!]).toEqual([1, 2]); expect(h.events.at(-1)).toMatchObject({ kind: 'transport_write_completed', delivery_state: 'sent_unacknowledged' });
  socket.bufferedAmount = 8; await transport.write(key, new Uint8Array([3]));
  expect(sent).toHaveLength(1); expect(h.events.at(-1)).toMatchObject({ kind: 'transport_error', delivery_state: 'not_sent' });
  const late_message = socket.onmessage!;
  late_message.call(facade, new MessageEvent('message', { data: 'queued' }));
  await transport.dispose(); await transport.dispose();
  late_message.call(facade, new MessageEvent('message', { data: 'late' }));
  expect(h.events.some(event => event.kind === 'transport_data')).toBe(false);
  expect(closes).toBe(1); expect(socket.onmessage).toBeNull(); expect(socket.onerror).toBeNull();
 });
 it('should close oversized WebSocket receive messages with an uncertain delivery error', async () => {
  const h = harness(fetch); let closes = 0;
  let failed: (() => void) | undefined; const failure_received = new Promise<void>(resolve => { failed = resolve; });
  const socket = { binaryType: 'blob', onopen: null as WebSocket['onopen'], onclose: null as WebSocket['onclose'], onerror: null as WebSocket['onerror'], onmessage: null as WebSocket['onmessage'], close() { closes++; } };
  const facade = socket as unknown as WebSocket;
  const transport = new WebsocketTransport({ ...h.environment, create_websocket: () => facade }, { ...h.context, emit(event) { const result = h.context.emit(event); if (event.kind === 'transport_error') failed!(); return result; } });
  const opened = transport.open(key, { kind: 'websocket', url: 'wss://controller.invalid/' });
  socket.onopen!.call(facade, new Event('open')); await opened;
  socket.onmessage!.call(facade, new MessageEvent('message', { data: 'oversized-message' }));
  // Await the observable terminal event, rather than guessing promise-chain depth.
  await failure_received;
  await transport.dispose();
  expect(closes).toBeGreaterThan(0); expect(h.events.some(event => event.kind === 'transport_data')).toBe(false);
  expect(h.events).toContainEqual(expect.objectContaining({ kind: 'transport_error', delivery_state: 'outcome_unknown' }));
 });
});
