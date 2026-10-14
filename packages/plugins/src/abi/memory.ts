/** Guest memory is reacquired for every access because guest calls may grow it. */
export function guest_span(memory: WebAssembly.Memory, ptr: number, length: number): Uint8Array | undefined {
  if (!Number.isInteger(ptr) || !Number.isInteger(length) || ptr < 0 || length < 0 || ptr > 0xffffffff || length > 0xffffffff) return undefined;
  const size = memory.buffer.byteLength;
  if (ptr > size || length > size - ptr) return undefined;
  return new Uint8Array(memory.buffer, ptr, length);
}
export interface GuestExports {
  memory: WebAssembly.Memory; sc_abi_version(): number; sc_alloc(size: number): number;
  sc_free(ptr: number, size: number): void; sc_init(ptr: number, size: number): number;
  sc_on_event(ptr: number, size: number): number; sc_shutdown(): number;
}
/** Copy/call/free is a single serialized ownership interval. Caller guards traps. */
export function call_with_bytes(exports: GuestExports, method: 'sc_init' | 'sc_on_event', bytes: Uint8Array, invoke: (body:()=>number)=>number = body=>body()): number {
  const ptr = exports.sc_alloc(bytes.length) >>> 0;
  if (!ptr) throw new Error('Guest allocation failed');
  try {
    const span = guest_span(exports.memory, ptr, bytes.length);
    if (!span) throw new Error('Allocator returned an invalid span');
    span.set(bytes); const status = invoke(()=>exports[method](ptr, bytes.length));
    if (!guest_span(exports.memory, ptr, bytes.length)) throw new Error('Guest allocation invalidated');
    if (!Number.isInteger(status) || status > 0) throw new Error('Invalid guest export status');
    return status;
  } finally { exports.sc_free(ptr, bytes.length); }
}
