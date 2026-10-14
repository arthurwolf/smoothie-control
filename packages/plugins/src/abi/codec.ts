import type { Result, JsonValue } from '@smoothie-control/contracts';
import { failure } from './errors';
import type { Budgets } from '../limits';
export type Json = JsonValue;
export interface GuestRequest { abi_version: 1; request_id: 0; operation: Operation; payload: { [key: string]: Json }; }
export const OPERATIONS = ['scene.present','navigation.request','dialog.open','dialog.close','state.get','state.set','machine.request','sound.play','asset.read','lifecycle.finish'] as const;
export type Operation = typeof OPERATIONS[number];
/** A small JSON reader rejects duplicate keys and bounds recursion before allocating children. */
export function decode_json(bytes: Uint8Array, limits: Budgets): Result<Json> {
  if (bytes.length > limits.json_bytes) return failure('resource_exhausted', 'JSON byte limit');
  let text: string;
  try { text = new TextDecoder('utf-8', { fatal: true, ignoreBOM:true }).decode(bytes); } catch { return failure('invalid_encoding', 'Expected strict UTF-8'); }
  let position = 0, nodes = 0;
  const whitespace = (): void => { while (/[ \r\n\t]/.test(text[position] ?? '\0')) position++; };
  const string = (): string => {
    const begin = position++;
    while (position < text.length) {
      const ch = text.charAt(position++);
      if (ch === '"') {
        const value: unknown = JSON.parse(text.slice(begin, position));
        if (typeof value !== 'string' || /[\uD800-\uDBFF](?![\uDC00-\uDFFF])|(?<![\uD800-\uDBFF])[\uDC00-\uDFFF]/u.test(value)) throw new Error('Invalid Unicode scalar');
        return value;
      }
      if (ch === '\\') position++;
      else if (ch.charCodeAt(0) < 32) throw new Error('Control character');
    }
    throw new Error('Unterminated string');
  };
  const value = (depth: number): Json => {
    whitespace(); if (depth > limits.json_depth || ++nodes > limits.json_bytes) throw new Error('JSON structure limit');
    const ch = text[position];
    if (ch === '"') return string();
    if (ch === '{') {
      position++; whitespace(); let properties=0; const object: { [key: string]: Json } = Object.create(null);
      if (text[position] === '}') { position++; return object; }
      for (;;) {
        whitespace(); if (text[position] !== '"') throw new Error('Expected key');
        const key = string(); if (++properties>256)throw new Error('Mapping property limit'); if (Object.hasOwn(object, key)) throw new Error('Duplicate key');
        whitespace(); if (text[position++] !== ':') throw new Error('Expected colon');
        object[key] = value(depth + 1); whitespace(); const delimiter = text[position++];
        if (delimiter === '}') return object;
        if (delimiter !== ',') throw new Error('Expected comma');
      }
    }
    if (ch === '[') {
      position++; whitespace(); const array: Json[] = [];
      if (text[position] === ']') { position++; return array; }
      for (;;) { array.push(value(depth + 1)); whitespace(); const delimiter = text[position++]; if (delimiter === ']') return array; if (delimiter !== ',') throw new Error('Expected comma'); }
    }
    for (const [literal, parsed] of [['true', true], ['false', false], ['null', null]] as const) {
      if (text.startsWith(literal, position)) { position += literal.length; return parsed; }
    }
    const number = /^-?(?:0|[1-9][0-9]*)(?:\.[0-9]+)?(?:[eE][+-]?[0-9]+)?/.exec(text.slice(position));
    if (!number) throw new Error('Expected value');
    position += number[0].length; const parsed = Number(number[0]);
    if (!Number.isFinite(parsed) || (Number.isInteger(parsed) && !Number.isSafeInteger(parsed))) throw new Error('Number out of range');
    return parsed;
  };
  try { const parsed = value(0); whitespace(); if (position !== text.length) return failure('invalid_envelope', 'Trailing JSON'); return { ok: true, value: parsed }; }
  catch (error: unknown) { return failure('invalid_envelope', error instanceof Error ? error.message : 'Invalid JSON'); }
}
/** Narrow plain JSON mappings, excluding arrays and null. */
export function is_record(value: unknown): value is { [key: string]: Json } { return value !== null && typeof value === 'object' && !Array.isArray(value); }
/** Reject ordinary unknown fields; operation schemas are deliberately closed. */
export function fields(value: { [key: string]: Json }, allowed: readonly string[], required: readonly string[]): boolean {
  return Object.keys(value).every(key => allowed.includes(key)) && required.every(key => Object.hasOwn(value, key));
}
/** Validate the request envelope; operation-specific semantics are checked before effects. */
export function decode_request(bytes: Uint8Array, limits: Budgets): Result<GuestRequest> {
  const parsed = decode_json(bytes, limits); if (!parsed.ok) return parsed;
  const object = parsed.value;
  if (!is_record(object) || !fields(object, ['abi_version','request_id','operation','payload'], ['abi_version','request_id','operation','payload'])) return failure('invalid_envelope', 'Request fields');
  if (object.abi_version !== 1) return failure('unsupported_abi', 'ABI must be 1');
  if (object.request_id !== 0) return failure('invalid_identity', 'Guest request_id must be zero');
  if (typeof object.operation !== 'string' || !OPERATIONS.includes(object.operation as Operation)) return failure('unsupported_operation', 'Unknown plugin operation');
  if (!is_record(object.payload)) return failure('invalid_payload', 'Payload must be an object');
  return { ok: true, value: object as unknown as GuestRequest };
}
/** Reserve encoded UTF-8 bytes incrementally; never stringify an unbounded platform value first. */
export function encode_json(value: Json, limits: Budgets): Result<Uint8Array> {
  try {
    const pieces:string[]=[];let used=0,nodes=0;
    const append=(text:string):void=>{const size=new TextEncoder().encode(text).length;if(size>limits.json_bytes-used)throw new Error('JSON byte limit');used+=size;pieces.push(text);};
    const string=(text:string):void=>{
      if(text.length>limits.json_bytes||/[\uD800-\uDBFF](?![\uDC00-\uDFFF])|(?<![\uD800-\uDBFF])[\uDC00-\uDFFF]/u.test(text))throw new Error('Invalid Unicode scalar or string limit');
      append(JSON.stringify(text));
    };
    const visit=(item:Json,depth:number):void=>{
      if(depth>limits.json_depth||++nodes>limits.json_bytes)throw new Error('JSON structure limit');
      if(item===null){append('null');return;}
      if(typeof item==='boolean'){append(item?'true':'false');return;}
      if(typeof item==='number'){if(!Number.isFinite(item)||Number.isInteger(item)&&!Number.isSafeInteger(item))throw new Error('Number range');append(String(item));return;}
      if(typeof item==='string'){string(item);return;}
      if(Array.isArray(item)){append('[');let first=true;for(const child of item){if(!first)append(',');first=false;visit(child,depth+1);}append(']');return;}
      if(!is_record(item)||![Object.prototype,null].includes(Object.getPrototypeOf(item)))throw new Error('Expected plain JSON mapping');
      const keys=Object.keys(item);if(keys.length>256)throw new Error('Mapping property limit');append('{');
      let first=true;for(const key of keys){if(!first)append(',');first=false;string(key);append(':');const descriptor=Object.getOwnPropertyDescriptor(item,key);if(!descriptor||!('value' in descriptor))throw new Error('JSON accessor prohibited');visit(descriptor.value,depth+1);}append('}');
    };
    visit(value,0);return {ok:true,value:new TextEncoder().encode(pieces.join(''))};
  } catch { return failure('invalid_envelope', 'Cannot encode bounded JSON'); }
}
