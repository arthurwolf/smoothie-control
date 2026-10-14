import type { Result } from '@smoothie-control/contracts';
import { failure } from './abi/errors';
/** Private engine budget; canonical configuration is translated at the entrypoint. */
export interface Budgets {
  instances: number; module_bytes: number; memory_pages: number; stack_bytes: number;
  json_bytes: number; queue_depth: number; pending_requests: number; queue_bytes: number;
  json_depth: number; scene_nodes: number; handles: number; asset_bytes: number;
  calls_per_turn: number; deadline_ms: number; log_bytes: number; logs_per_second: number;
}
export const DEFAULT_BUDGETS: Readonly<Budgets> = Object.freeze({ instances: 1, module_bytes: 524288, memory_pages: 32, stack_bytes: 32768, json_bytes: 65536, queue_depth: 32, pending_requests: 32, queue_bytes: 262144, json_depth: 24, scene_nodes: 256, handles: 128, asset_bytes: 1024, calls_per_turn: 8, deadline_ms: 1000, log_bytes: 1024, logs_per_second: 20 });
/** This ABI implementation admits reductions from its finite portable ceilings. */
export function validate_budgets(input: Partial<Budgets>): Result<Budgets> {
  const output = { ...DEFAULT_BUDGETS, ...input };
  for (const [key, value] of Object.entries(output)) {
    if (!Number.isSafeInteger(value) || value < 1 || value > 0x7fffffff) return failure('invalid_limits', `Invalid plugin budget ${key}`);
  }
  if (Object.keys(input).some(key=>!(key in DEFAULT_BUDGETS)))return failure('invalid_limits','Unknown plugin budget');
  for(const key of ['instances','module_bytes','memory_pages','json_bytes','queue_depth','pending_requests','queue_bytes','json_depth','scene_nodes','handles','asset_bytes','log_bytes','logs_per_second'] as const)if(output[key]>DEFAULT_BUDGETS[key])return failure('invalid_limits',`Portable ceiling exceeded: ${key}`);
  if (output.calls_per_turn>32||output.stack_bytes>1048576||output.deadline_ms>30000||output.memory_pages > 32768 || output.asset_bytes > 1024 || output.json_depth > 64 || output.json_bytes > output.queue_bytes) return failure('invalid_limits', 'Unsafe plugin budget combination');
  return { ok: true, value: output };
}
/** FIFO with byte accounting. Nonreplaceable events are never silently evicted. */
export class ByteQueue {
  private items: Uint8Array[] = [];
  private bytes = 0;
  constructor(private readonly limits: Budgets) {}
  push(bytes: Uint8Array): boolean {
    if (bytes.length > this.limits.json_bytes || this.items.length >= this.limits.queue_depth || bytes.length > this.limits.queue_bytes - this.bytes) return false;
    this.items.push(bytes.slice()); this.bytes += bytes.length; return true;
  }
  peek(): Uint8Array | undefined { return this.items[0]; }
  shift(): Uint8Array | undefined { const item = this.items.shift(); if (item) this.bytes -= item.length; return item; }
  clear(): void { this.items = []; this.bytes = 0; }
  get byte_length():number{return this.bytes;}
  get length(): number { return this.items.length; }
}

/** Manifest limit names are the canonical PluginLimits fields; unknown names fail closed. */
export function intersect_declared_limits(host:Budgets, declared:Readonly<Record<string,number>>|undefined):Result<Budgets>{
  const output={...host};
  const names:Record<string,keyof Budgets>={max_module_bytes:'module_bytes',max_memory_pages:'memory_pages',max_stack_bytes:'stack_bytes',max_guest_calls:'calls_per_turn',max_event_bytes:'json_bytes',max_queue_depth:'queue_depth',max_handles:'handles',max_asset_bytes:'asset_bytes',max_scene_nodes:'scene_nodes',execution_timeout_ms:'deadline_ms'};
  for(const [name,value] of Object.entries(declared??{})){
    const key=Object.hasOwn(names,name)?names[name]:undefined;if(!key||!Number.isSafeInteger(value)||value<1||value>0x7fffffff)return failure('invalid_limits','Unknown or invalid declared plugin limit');
    output[key]=Math.min(output[key],value);
  }
  output.pending_requests=Math.min(output.pending_requests,output.queue_depth);
  return validate_budgets(output);
}
