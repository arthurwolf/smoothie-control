import type { Result } from '@smoothie-control/contracts';
import type { Budgets } from '../limits';
import { failure } from './errors';
interface FunctionType { parameters: number[]; results: number[]; }
const I32 = 0x7f, F64 = 0x7c;
const IMPORTS: Record<string, FunctionType> = { host_request: { parameters: [I32,I32], results: [I32] }, host_read_event: { parameters: [I32,I32], results: [I32] }, host_log: { parameters: [I32,I32,I32], results: [I32] }, host_now_ms: { parameters: [], results: [F64] } };
const EXPORTS: Record<string, FunctionType> = { sc_abi_version: { parameters: [], results: [I32] }, sc_alloc: { parameters: [I32], results: [I32] }, sc_free: { parameters: [I32,I32], results: [] }, sc_init: { parameters: [I32,I32], results: [I32] }, sc_on_event: { parameters: [I32,I32], results: [I32] }, sc_shutdown: { parameters: [], results: [I32] } };
/** Admission inspector, not a replacement for engine bytecode validation. No instantiation occurs here. */
export function inspect_module(bytes: Uint8Array, limits: Budgets): Result<void> {
  if (bytes.length > limits.module_bytes) return failure('resource_exhausted', 'Wasm module bytes');
  let cursor = 8, end = bytes.length;
  const types: FunctionType[] = [], functions: number[] = [], exports = new Map<string, { kind: number; index: number }>();
  let memories = 0, defined_functions = 0, code_bodies = 0;
  const byte = (): number => { if (cursor >= end) throw new Error('Truncated section'); const value=bytes[cursor++];if(value===undefined)throw new Error('Truncated module');return value; };
  const u32 = (): number => { let output = 0; for (let n = 0; n < 5; n++) { const v = byte(); if (n === 4 && v > 15) throw new Error('Integer overflow'); output += (v & 127) * 2 ** (7 * n); if (!(v & 128)) return output; } throw new Error('Invalid LEB'); };
  const name = (): string => { const size = u32(); if (size > 256 || size > end - cursor) throw new Error('Name limit'); const value = new TextDecoder('utf-8', { fatal: true, ignoreBOM:true }).decode(bytes.subarray(cursor, cursor + size)); cursor += size; return value; };
  const vector = (): number[] => { const count = u32(); if (count > 16) throw new Error('Signature limit'); return Array.from({ length: count }, byte); };
  const raw=(count:number):void=>{if(count>end-cursor)throw new Error('Truncated instruction');cursor+=count;};
  const signed=(maximum:number):void=>{for(let n=0;n<maximum;n++){if(!(byte()&128))return;}throw new Error('Signed LEB overflow');};
  const memory_index=():void=>{if(u32()!==0)throw new Error('Only memory/table zero supported');};
  const instruction=(opcode:number):void=>{
    if([0x02,0x03,0x04].includes(opcode)){signed(5);return;}
    if([0x0c,0x0d,0x10,0x20,0x21,0x22,0x23,0x24,0xd2].includes(opcode)){u32();return;}
    if(opcode===0x0e){const count=u32();if(count>4096)throw new Error('Branch table limit');for(let n=0;n<=count;n++)u32();return;}
    if(opcode===0x11){u32();memory_index();return;}
    if(opcode===0x1c){if(u32()!==1||![0x7f,0x7e,0x7d,0x7c].includes(byte()))throw new Error('Typed select type');return;}
    if(opcode===0x25||opcode===0x26||opcode===0x3f||opcode===0x40){memory_index();return;}
    if(opcode>=0x28&&opcode<=0x3e){u32();u32();return;}
    if(opcode===0x41){signed(5);return;}if(opcode===0x42){signed(10);return;}
    if(opcode===0x43){raw(4);return;}if(opcode===0x44){raw(8);return;}
    if(opcode===0xd0){if(byte()!==0x70)throw new Error('Only funcref supported');return;}
    if(opcode===0xfc){const extension=u32();if(extension<=7)return;if(extension===8||extension===12){u32();memory_index();return;}if(extension===9||extension===13){u32();return;}if(extension===10||extension===14){memory_index();memory_index();return;}if([11,15,16,17].includes(extension)){memory_index();return;}throw new Error('Unsupported bulk instruction');}
    if([0x00,0x01,0x05,0x0b,0x0f,0x1a,0x1b,0xd1].includes(opcode)||opcode>=0x45&&opcode<=0xc4)return;
    throw new Error('Unsupported instruction: SIMD, threads, GC, exceptions and tail calls are disabled');
  };
  const match = (actual: FunctionType | undefined, expected: FunctionType): boolean => actual !== undefined && actual.parameters.join() === expected.parameters.join() && actual.results.join() === expected.results.join();
  try {
    if (bytes.length < 8 || bytes.slice(0,8).join() !== '0,97,115,109,1,0,0,0') throw new Error('Expected Wasm v1 binary');
    const seen = new Set<number>(); let previous = 0;
    while (cursor < bytes.length) {
      end = bytes.length; const section = byte(), size = u32(); if (size > end - cursor) throw new Error('Truncated section'); end = cursor + size;
      if (section !== 0) { if (seen.has(section)) throw new Error('Duplicate section'); seen.add(section); if (section !== 12 && section < previous) throw new Error('Section order'); if (section !== 12) previous = section; }
      if (section === 8) throw new Error('Wasm start section prohibited');
      if (section > 12) throw new Error('Unsupported Wasm extension');
      if(section===0){const custom=name();if(custom.startsWith('dylink'))throw new Error('Dynamic linking prohibited');cursor=end;}
      else if (section === 1) { const count = u32(); if (count > 4096) throw new Error('Type count'); for (let n = 0; n < count; n++) { if (byte() !== 0x60) throw new Error('Unsupported type'); const parameters=vector(),results=vector();if([...parameters,...results].some(type=>![0x7f,0x7e,0x7d,0x7c].includes(type)))throw new Error('Unsupported value type');types.push({ parameters, results }); } }
      else if (section === 2) {
        const count = u32(); if (count > 4) throw new Error('Import count'); const names = new Set<string>();
        for (let n = 0; n < count; n++) {
          const module = name(), field = name(), kind = byte();
          if (module !== 'smoothie_control_v1' || kind !== 0 || names.has(field) || !Object.hasOwn(IMPORTS, field)) throw new Error('Unsupported import');
          names.add(field); const type = u32(),expected=IMPORTS[field]; if (!expected||!match(types[type], expected)) throw new Error('Import signature'); functions.push(type);
        }
      } else if (section === 3) { const count = u32(); defined_functions = count; if (count > 16384) throw new Error('Function count'); for (let n = 0; n < count; n++) functions.push(u32()); }
      else if (section === 4) {
        const count=u32();if(count>1)throw new Error('Table count limit');
        for(let n=0;n<count;n++){if(byte()!==0x70||u32()!==1)throw new Error('Bounded funcref table required');const initial=u32(),maximum=u32();if(initial>maximum||maximum>4096)throw new Error('Table element budget');}
      } else if (section === 5) {
        memories = u32(); if (memories !== 1 || u32() !== 1) throw new Error('One unshared bounded wasm32 memory required');
        const initial = u32(), maximum = u32(); if (initial > maximum || maximum > limits.memory_pages) throw new Error('Memory page budget');
      } else if(section===6){const count=u32();if(count>4096)throw new Error('Global count');for(let n=0;n<count;n++){if(![0x7f,0x7e,0x7d,0x7c,0x70].includes(byte())||byte()>1)throw new Error('Global type');let opcode=byte();while(opcode!==0x0b){if(![0x41,0x42,0x43,0x44,0x23,0xd0,0xd2].includes(opcode))throw new Error('Unsupported constant expression');instruction(opcode);opcode=byte();}}}
      else if(section===10){const count=u32();code_bodies=count;if(count>16384)throw new Error('Code count');const section_end=end;for(let n=0;n<count;n++){const size=u32();if(size>end-cursor)throw new Error('Code body size');end=cursor+size;const groups=u32();if(groups>4096)throw new Error('Local groups');let locals=0;for(let group=0;group<groups;group++){locals+=u32();if(locals>4096||![0x7f,0x7e,0x7d,0x7c,0x70].includes(byte()))throw new Error('Local budget/type');}while(cursor<end)instruction(byte());end=section_end;}}
      else if (section === 7) {
        const count = u32(); if (count > 4096) throw new Error('Export count');
        for (let n = 0; n < count; n++) { const field = name(); if (exports.has(field)) throw new Error('Duplicate export'); exports.set(field, { kind: byte(), index: u32() }); }
      } else { cursor = end; }
      if (cursor !== end) throw new Error('Section trailing bytes');
    }
    if (defined_functions !== code_bodies) throw new Error('Function/code count mismatch');
    if (memories !== 1 || exports.get('memory')?.kind !== 2 || exports.get('memory')?.index !== 0) throw new Error('Missing memory export');
    for (const [name, signature] of Object.entries(EXPORTS)) { const entry = exports.get(name),type=entry?functions[entry.index]:undefined; if (!entry || entry.kind !== 0 || type===undefined || !match(types[type], signature)) throw new Error(`Missing or invalid export ${name}`); }
    return { ok: true, value: undefined };
  } catch (error: unknown) { return failure('unsupported_module', error instanceof Error ? error.message : 'Invalid Wasm binary'); }
}
