/** Isolated real-browser qualification. Requires bundles from the remote compiler job. */
import { strict as assert } from 'node:assert';
import { mkdir } from 'node:fs/promises';
const [bundle_directory, profile_directory, executable = '/usr/bin/google-chrome', guest_directory] = Bun.argv.slice(2);
if (!bundle_directory || !profile_directory) throw new Error('Pass compiled bundle directory and task-owned browser profile directory');
await mkdir(profile_directory, { recursive: true });
const server = Bun.serve({ hostname: '127.0.0.1', port: 0, fetch(request) {
  const path = new URL(request.url).pathname;
  if (path === '/') return new Response('<!doctype html><meta charset="utf-8"><title>Wasm plugin qualification</title><script type="module" src="/main.js"></script>', { headers: { 'Content-Type': 'text/html' } });
  if (guest_directory && /^\/guests\/(?:c|cpp|assemblyscript|rust)\.wasm$/.test(path)) return new Response(Bun.file(`${guest_directory}/${path.slice('/guests/'.length)}`), { headers: { 'Content-Type': 'application/wasm' } });
  if (path !== '/main.js' && path !== '/worker.js') return new Response('Not found', { status: 404 });
  return new Response(Bun.file(`${bundle_directory}${path}`), { headers: { 'Content-Type': 'text/javascript' } });
} });
const chrome = Bun.spawn([executable, '--headless=new', '--no-sandbox', '--disable-dev-shm-usage', '--no-first-run', '--no-default-browser-check', '--remote-debugging-port=0', `--user-data-dir=${profile_directory}`, 'about:blank'], { stdout: 'ignore', stderr: 'pipe' });
let socket: WebSocket | undefined;
let next_id = 0;
const pending = new Map<number, { resolve(value: Record<string, unknown>): void; reject(error: Error): void }>();
const errors: string[] = [];
async function command(method: string, params: Record<string, unknown> = {}, session_id?: string): Promise<Record<string, unknown>> {
  const id = ++next_id;
  const result = new Promise<Record<string, unknown>>((resolve, reject) => { pending.set(id, { resolve, reject }); });
  socket!.send(JSON.stringify({ id, method, params, ...(session_id ? { sessionId: session_id } : {}) }));
  return result;
}
try {
  const endpoint = await new Promise<string>((resolve, reject) => {
    void chrome.exited.then(code => reject(new Error(`Chrome exited before readiness: ${code}`)));
    void (async () => {
      const reader = chrome.stderr.getReader(); let text = '';
      for (;;) {
        const read = await reader.read(); if (read.done) break;
        text += new TextDecoder().decode(read.value);
        const match = /DevTools listening on (ws:\/\/[^\s]+)/.exec(text);
        if (match) { resolve(match[1]!); break; }
        text = text.slice(-8192);
      }
      reader.releaseLock();
    })().catch(reject);
  });
  socket = new WebSocket(endpoint);
  socket.addEventListener('message', event => {
    const message = JSON.parse(String(event.data)) as { id?: number; result?: Record<string, unknown>; error?: { message: string }; method?: string; params?: unknown };
    if (message.method === 'Runtime.exceptionThrown') errors.push(JSON.stringify(message.params));
    if (!message.id) return;
    const waiter = pending.get(message.id); if (!waiter) return;
    pending.delete(message.id);
    if (message.error) waiter.reject(new Error(message.error.message)); else waiter.resolve(message.result ?? {});
  });
  socket.addEventListener('close', () => { for (const waiter of pending.values()) waiter.reject(new Error('Chrome debugging connection closed')); pending.clear(); });
  await new Promise<void>((resolve, reject) => { socket!.addEventListener('open', () => resolve(), { once: true }); socket!.addEventListener('error', () => reject(new Error('Chrome debugging connection failed')), { once: true }); });
  const target = await command('Target.createTarget', { url: 'about:blank' });
  const attached = await command('Target.attachToTarget', { targetId: target.targetId, flatten: true });
  const session_id = String(attached.sessionId);
  await command('Runtime.enable', {}, session_id);
  await command('Page.enable', {}, session_id);
  await command('Page.navigate', { url: `http://127.0.0.1:${server.port}/` }, session_id);
  const result = await command('Runtime.evaluate', { expression: '(async()=>{ if(document.readyState!=="complete") await new Promise(resolve=>window.addEventListener("load",resolve,{once:true})); return await globalThis.qualify_browser("/worker.js"); })()', awaitPromise: true, returnByValue: true }, session_id);
  assert.equal(result.exceptionDetails, undefined, JSON.stringify(result));
  const remote = result.result as { value?: { passed: number; cases: string[] } };
  assert.equal(remote.value?.passed, 3, JSON.stringify(remote));
  let sdk:unknown;
  if(guest_directory){
    const result=await command('Runtime.evaluate',{expression:'globalThis.qualify_sdk_guests("/worker.js","/guests")',awaitPromise:true,returnByValue:true},session_id);
    assert.equal(result.exceptionDetails,undefined,JSON.stringify(result));
    const remote=result.result as {value?:{passed:number;cases:string[]}};assert.equal(remote.value?.passed,8,JSON.stringify(remote));sdk=remote.value;
  }
  assert.deepEqual(errors, [], 'Browser runtime exceptions');
  console.log(JSON.stringify({ type: 'summary', suite: 'Chrome Worker containment and SDK bridge', browser: await command('Browser.getVersion'), ...remote.value, ...(sdk?{sdk}:{}), result: 'passed' }));
} finally {
  socket?.close(); chrome.kill(); await chrome.exited; server.stop(true);
}
