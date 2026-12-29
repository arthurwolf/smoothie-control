import { describe, expect, it } from 'bun:test';
import { bounded_stream } from '../content/source';
import { http_package_source, package_url } from '../content/http_package_source';

describe('package network confinement', () => {
 it('should encode literal percent characters and refuse path traversal', () => {
  const root = new URL('https://example.invalid/content/');
  const literal = package_url(root, 'images/a%2fb.png');
  expect(literal.ok && literal.value.href).toBe('https://example.invalid/content/images/a%252fb.png');
  for (const path of ['../secret', '/secret', 'a/../../secret', 'a\\secret']) expect(package_url(root, path).ok).toBe(false);
 });
 it('should reject insecure or credential-bearing package roots before fetching', () => {
  let calls = 0; const fetcher = (async () => { calls++; return new Response(); }) as unknown as typeof fetch;
  for (const url of ['http://example.invalid/', 'https://user:pass@example.invalid/', 'https://example.invalid/file', 'https://example.invalid/?token=x']) {
   expect(http_package_source({ base: new URL(url), fetch: fetcher, origin: 'https://host.invalid', max_ms: 100 }).ok).toBe(false);
  }
  expect(calls).toBe(0);
 });
 it('should enforce CORS, omit credentials, forbid redirects and bound streamed bytes', async () => {
  let options: RequestInit | undefined; let cancelled = false;
  const fetcher = (async (_url: unknown, init?: RequestInit) => {
   options = init;
   return new Response(new ReadableStream<Uint8Array>({ start(controller) { controller.enqueue(new Uint8Array(5)); }, cancel() { cancelled = true; } }));
  }) as unknown as typeof fetch;
  const source = http_package_source({ base: new URL('https://example.invalid/'), fetch: fetcher, origin: 'https://host.invalid', max_ms: 1000 });
  if (!source.ok) throw new Error(source.error.code);
  const read = await source.value.read('package.yaml', 4, new AbortController().signal);
  expect(read.ok).toBe(false); expect(cancelled).toBe(true);
  expect(options).toMatchObject({ mode: 'cors', credentials: 'omit', redirect: 'error', cache: 'no-store' });
  source.value.dispose(); expect((await source.value.read('package.yaml', 4, new AbortController().signal)).ok).toBe(false);
 });
 it('should cancel an in-flight stream and release its reader when ownership aborts', async () => {
  let cancelled = false; const stream = new ReadableStream<Uint8Array>({ cancel() { cancelled = true; } });
  const owner = new AbortController(); const pending = bounded_stream(stream, 8, owner.signal); owner.abort();
  expect((await pending).ok).toBe(false); expect(cancelled).toBe(true); expect(stream.locked).toBe(false);
 });
});

it('should return independent bytes for one chunk and multiple fragments', async () => {
 for (const size of [0, 1, 2]) {
  const input = new Uint8Array([99, 1, 2, 88]);
  const stream = new ReadableStream<Uint8Array>({ start(controller) {
   controller.enqueue(new Uint8Array());
   for (let i=1;i<=size;i++) controller.enqueue(input.subarray(i,i+1));
   controller.close();
  }});
  const result = await bounded_stream(stream, size, new AbortController().signal);
  input.fill(0);
  expect(result).toEqual({ok:true,value:new Uint8Array([1,2].slice(0,size))});
  expect(stream.locked).toBe(false);
 }
});

describe('rejected HTTP file bodies', () => {
 it.each([200, 404])('should stop a rejected response before draining it for status %d', async status => {
  let cancelled = 0;
  let requests = 0;
  const fetcher = (async () => {
   ++requests;
   return new Response(new ReadableStream<Uint8Array>({ cancel() { ++cancelled; } }), {
    status, headers: { 'Content-Length': '1048576' },
   });
  }) as unknown as typeof fetch;
  const source = http_package_source({ base: new URL('https://files.invalid/'), origin: 'https://app.invalid', max_ms: 1000, fetch: fetcher });
  if (!source.ok) throw new Error(source.error.message);
  const signal = new AbortController().signal;
  expect((await source.value.read('file.bin', -1, signal)).ok).toBe(false);
  expect(requests).toBe(0);
  expect(await source.value.read('file.bin', 16, signal)).toMatchObject({
   ok: false, error: { code: status === 200 ? 'byte_limit' : 'package_http' },
  });
  expect(requests).toBe(1);
  expect(cancelled).toBe(1);
  source.value.dispose();
 });
});
