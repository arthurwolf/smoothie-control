/**
 * Binary component registry "SCRG" version 1: the runtime projection of every kind in a compact, lazily decodable
 * form. The firmware embeds it (component_registry.bin.inc) and the on-device compiler module will read the same
 * bytes from data/system/ (plan Phase 6). The C++ decoder is native/core/src/registry_binary.cpp; the layout below
 * is the contract between the two and is documented in contracts/components/README.md.
 *
 * All integers are little-endian. Layout, in this order and without gaps:
 *
 *   header (32 bytes)
 *     u8[4] magic "SCRG"   u16 version (1)        u16 flags (0)
 *     u32 kind_count       u32 string_count
 *     u32 string_table_offset                      u32 kind_index_offset
 *     u32 records_offset   u32 total_bytes (the whole buffer)
 *   string table at string_table_offset
 *     u32 end[string_count] (cumulative end of string i, relative to the first string byte), then the UTF-8 bytes;
 *     strings are unique and sorted by byte order, so a smaller id always means a smaller string
 *   kind index at kind_index_offset, sorted by kind name
 *     kind_count x {u32 name_string, u32 record_offset (relative to records_offset), u32 record_bytes}
 *     records are contiguous and in index order
 *   records at records_offset: one encoded value (the kind's definition object) per kind
 *
 * Value encoding (tag byte, then payload; counts and ids are unsigned LEB128 varints):
 *   0 null | 1 false | 2 true | 3 integer (zigzag varint, |n| <= 2^53) | 4 float64 (8 bytes, finite)
 *   5 string (varint id) | 6 array (varint count, values) | 7 object (varint count, then varint key id + value pairs
 *   with strictly increasing key ids, which is the C++ std::map key order)
 */
// Ours
import type {JsonObject, JsonValue} from "./types.ts";

export const REGISTRY_BINARY_MAGIC = "SCRG";
export const REGISTRY_BINARY_VERSION = 1;
export const REGISTRY_BINARY_HEADER_BYTES = 32;
const INDEX_ENTRY_BYTES = 12;
const MAX_DEPTH = 96;

/** Value tags of the record encoding. */
export const VALUE_TAG = Object.freeze({null: 0, false: 1, true: 2, integer: 3, float64: 4, string: 5, array: 6, object: 7});

const encoder = new TextEncoder();
const strict_decoder = new TextDecoder("utf-8", {fatal: true});

/** Byte-order comparison of two strings' UTF-8 forms (the order of C++ std::string and std::map). */
function compare_utf8(left: string, right: string): number {
 return Buffer.compare(Buffer.from(left, "utf8"), Buffer.from(right, "utf8"));
}

/** Growable little-endian byte writer. */
class ByteWriter {
 private buffer = new Uint8Array(1 << 16);
 private length = 0;

 /** Ensures room for `extra` more bytes. */
 private reserve(extra: number): void {
  if (this.length + extra <= this.buffer.length) return;
  let capacity = this.buffer.length * 2;
  while (capacity < this.length + extra) capacity *= 2;
  const grown = new Uint8Array(capacity);
  grown.set(this.buffer.subarray(0, this.length));
  this.buffer = grown;
 }

 /** Appends one byte. */
 byte(value: number): void { this.reserve(1); this.buffer[this.length++] = value & 0xff; }

 /** Appends raw bytes. */
 bytes(value: Uint8Array): void { this.reserve(value.length); this.buffer.set(value, this.length); this.length += value.length; }

 /** Appends an unsigned 32-bit integer. */
 u32(value: number): void {
  if (!Number.isInteger(value) || value < 0 || value > 0xffffffff) throw new Error(`registry_binary.ts:u32, ${value} does not fit in 32 bits`);
  for (let shift = 0; shift < 32; shift += 8) this.byte(Math.floor(value / 2 ** shift));
 }

 /** Appends an unsigned LEB128 varint. */
 varint(value: bigint): void {
  let rest = value;
  do {
   const low = Number(rest & 0x7fn);
   rest >>= 7n;
   this.byte(rest === 0n ? low : low | 0x80);
  } while (rest !== 0n);
 }

 /** Overwrites a previously written u32. */
 patch_u32(at: number, value: number): void {
  for (let index = 0; index < 4; index++) this.buffer[at + index] = Math.floor(value / 2 ** (8 * index)) & 0xff;
 }

 get size(): number { return this.length; }

 /** The written bytes (a copy). */
 result(): Uint8Array { return this.buffer.slice(0, this.length); }
}

/** Collects every string (object key or string value) used by `value`. */
function collect_strings(value: JsonValue, into: Set<string>): void {
 if (typeof value === "string") { into.add(value); return; }
 if (Array.isArray(value)) { for (const item of value as readonly JsonValue[]) collect_strings(item, into); return; }
 if (value !== null && typeof value === "object") {
  for (const [key, item] of Object.entries(value as JsonObject)) { into.add(key); collect_strings(item, into); }
 }
}

/** True when `value` is stored with the integer tag (exact, and not negative zero). */
function is_compact_integer(value: number): boolean { return Number.isSafeInteger(value) && !Object.is(value, -0); }

/** Encodes one value into `out`. */
function write_value(out: ByteWriter, value: JsonValue, ids: ReadonlyMap<string, number>, depth: number): void {
 if (depth > MAX_DEPTH) throw new Error("registry_binary.ts:write_value, definition nesting exceeds the decoder depth limit");
 if (value === null) { out.byte(VALUE_TAG.null); return; }
 if (value === false) { out.byte(VALUE_TAG.false); return; }
 if (value === true) { out.byte(VALUE_TAG.true); return; }
 if (typeof value === "number") {
  if (!Number.isFinite(value)) throw new Error(`registry_binary.ts:write_value, non-finite number ${value}`);
  if (is_compact_integer(value)) {
   const integer = BigInt(value);
   out.byte(VALUE_TAG.integer);
   out.varint(integer >= 0n ? integer << 1n : ((-integer) << 1n) - 1n);
   return;
  }
  const bytes = new Uint8Array(8);
  new DataView(bytes.buffer).setFloat64(0, value, true);
  out.byte(VALUE_TAG.float64);
  out.bytes(bytes);
  return;
 }
 if (typeof value === "string") { out.byte(VALUE_TAG.string); out.varint(BigInt(ids.get(value) as number)); return; }
 if (Array.isArray(value)) {
  const items = value as readonly JsonValue[];
  out.byte(VALUE_TAG.array);
  out.varint(BigInt(items.length));
  for (const item of items) write_value(out, item, ids, depth + 1);
  return;
 }
 const entries = Object.entries(value as JsonObject).sort(([left], [right]) => compare_utf8(left, right));
 out.byte(VALUE_TAG.object);
 out.varint(BigInt(entries.length));
 for (const [key, item] of entries) {
  out.varint(BigInt(ids.get(key) as number));
  write_value(out, item, ids, depth + 1);
 }
}

/**
 * Encodes the runtime projection of every kind (`{kind: definition}`, the same objects the C++ JSON include embeds).
 * Deterministic: the output depends only on the definitions, not on key or insertion order.
 */
export function encode_binary_registry(components: Readonly<Record<string, JsonObject>>): Uint8Array {
 const kinds = Object.keys(components).sort(compare_utf8);
 const strings = new Set<string>(kinds);
 for (const kind of kinds) collect_strings(components[kind] as JsonValue, strings);
 const table = [...strings].sort(compare_utf8);
 const ids = new Map<string, number>(table.map((text, index) => [text, index]));

 const records: Uint8Array[] = [];
 for (const kind of kinds) {
  const record = new ByteWriter();
  write_value(record, components[kind] as JsonValue, ids, 0);
  records.push(record.result());
 }

 const out = new ByteWriter();
 out.bytes(encoder.encode(REGISTRY_BINARY_MAGIC));
 out.byte(REGISTRY_BINARY_VERSION & 0xff);
 out.byte(REGISTRY_BINARY_VERSION >> 8);
 out.byte(0);
 out.byte(0);
 out.u32(kinds.length);
 out.u32(table.length);
 const offsets_at = out.size;
 for (let index = 0; index < 4; index++) out.u32(0);

 const string_table_offset = out.size;
 const encoded_strings = table.map(text => encoder.encode(text));
 let end = 0;
 for (const bytes of encoded_strings) { end += bytes.length; out.u32(end); }
 for (const bytes of encoded_strings) out.bytes(bytes);

 const kind_index_offset = out.size;
 let record_offset = 0;
 kinds.forEach((kind, index) => {
  const record = records[index] as Uint8Array;
  out.u32(ids.get(kind) as number);
  out.u32(record_offset);
  out.u32(record.length);
  record_offset += record.length;
 });

 const records_offset = out.size;
 for (const record of records) out.bytes(record);
 out.patch_u32(offsets_at, string_table_offset);
 out.patch_u32(offsets_at + 4, kind_index_offset);
 out.patch_u32(offsets_at + 8, records_offset);
 out.patch_u32(offsets_at + 12, out.size);
 return out.result();
}

// ---- reference decoder (tooling and tests; the device uses native/core/src/registry_binary.cpp) ------------------

/** Outcome of decoding a binary registry: every kind's definition, or why the bytes are not a valid registry. */
export type BinaryRegistryDecode = {readonly ok: true; readonly components: Readonly<Record<string, JsonObject>>} | {readonly ok: false; readonly problem: string};

/** Bounded little-endian reader over one byte range. */
class ByteReader {
 position: number;

 constructor(private readonly bytes: Uint8Array, start: number, private readonly end: number) { this.position = start; }

 /** Reads one byte, or undefined at the end of the range. */
 byte(): number | undefined { return this.position < this.end ? this.bytes[this.position++] : undefined; }

 /** Reads an unsigned LEB128 varint of at most 64 bits. */
 varint(): bigint | undefined {
  let value = 0n;
  for (let shift = 0n; shift < 64n; shift += 7n) {
   const next = this.byte();
   if (next === undefined) return undefined;
   value |= BigInt(next & 0x7f) << shift;
   if ((next & 0x80) === 0) return value;
  }
  return undefined;
 }

 get remaining(): number { return this.end - this.position; }
}

/** Reads a u32 at `at`. */
function read_u32(bytes: Uint8Array, at: number): number {
 return ((bytes[at] as number) | ((bytes[at + 1] as number) << 8) | ((bytes[at + 2] as number) << 16)) + (bytes[at + 3] as number) * 0x1000000;
}

/** Decodes a whole binary registry, checking the same structural rules as the C++ decoder. */
export function decode_binary_registry(bytes: Uint8Array): BinaryRegistryDecode {
 const fail = (problem: string): BinaryRegistryDecode => ({ok: false, problem});
 if (bytes.length < REGISTRY_BINARY_HEADER_BYTES) return fail("shorter than the header");
 if (new TextDecoder().decode(bytes.subarray(0, 4)) !== REGISTRY_BINARY_MAGIC) return fail("bad magic");
 if (((bytes[4] as number) | ((bytes[5] as number) << 8)) !== REGISTRY_BINARY_VERSION) return fail("unsupported version");
 if (bytes[6] !== 0 || bytes[7] !== 0) return fail("unknown flags");
 const kind_count = read_u32(bytes, 8);
 const string_count = read_u32(bytes, 12);
 const string_table_offset = read_u32(bytes, 16);
 const kind_index_offset = read_u32(bytes, 20);
 const records_offset = read_u32(bytes, 24);
 if (read_u32(bytes, 28) !== bytes.length) return fail("total size differs from the buffer");
 if (string_table_offset !== REGISTRY_BINARY_HEADER_BYTES) return fail("string table does not follow the header");
 const string_bytes = string_table_offset + 4 * string_count;
 if (string_bytes > bytes.length) return fail("string table out of bounds");
 const strings: string[] = [];
 let previous_end = 0;
 for (let index = 0; index < string_count; index++) {
  const end = read_u32(bytes, string_table_offset + 4 * index);
  if (end < previous_end || string_bytes + end > bytes.length) return fail("string offsets out of order");
  try { strings.push(strict_decoder.decode(bytes.subarray(string_bytes + previous_end, string_bytes + end))); } catch { return fail("string is not UTF-8"); }
  previous_end = end;
 }
 if (string_bytes + previous_end !== kind_index_offset) return fail("kind index does not follow the strings");
 if (kind_index_offset + INDEX_ENTRY_BYTES * kind_count !== records_offset) return fail("records do not follow the kind index");
 const components: Record<string, JsonObject> = {};
 let expected_offset = 0;
 let previous_name = -1;
 for (let index = 0; index < kind_count; index++) {
  const at = kind_index_offset + INDEX_ENTRY_BYTES * index;
  const name = read_u32(bytes, at);
  const offset = read_u32(bytes, at + 4);
  const length = read_u32(bytes, at + 8);
  if (name >= string_count || name <= previous_name) return fail("kind index is not sorted");
  if (offset !== expected_offset || records_offset + offset + length > bytes.length) return fail("record out of place");
  const reader = new ByteReader(bytes, records_offset + offset, records_offset + offset + length);
  const value = read_value(reader, strings, 0);
  if (value === undefined || reader.remaining !== 0 || value === null || typeof value !== "object" || Array.isArray(value)) return fail(`record of ${strings[name]} is corrupt`);
  components[strings[name] as string] = value as JsonObject;
  previous_name = name;
  expected_offset = offset + length;
 }
 if (records_offset + expected_offset !== bytes.length) return fail("trailing bytes after the records");
 return {ok: true, components};
}

/** Decodes one value; undefined when the bytes are corrupt. */
function read_value(reader: ByteReader, strings: readonly string[], depth: number): JsonValue | undefined {
 if (depth > MAX_DEPTH) return undefined;
 const tag = reader.byte();
 switch (tag) {
  case VALUE_TAG.null: return null;
  case VALUE_TAG.false: return false;
  case VALUE_TAG.true: return true;
  case VALUE_TAG.integer: {
   const zigzag = reader.varint();
   if (zigzag === undefined) return undefined;
   const integer = (zigzag & 1n) === 0n ? zigzag >> 1n : -((zigzag + 1n) >> 1n);
   if (integer > 2n ** 53n || integer < -(2n ** 53n)) return undefined;
   return Number(integer);
  }
  case VALUE_TAG.float64: {
   if (reader.remaining < 8) return undefined;
   const view = new DataView(new ArrayBuffer(8));
   for (let index = 0; index < 8; index++) view.setUint8(index, reader.byte() as number);
   const number = view.getFloat64(0, true);
   return Number.isFinite(number) ? number : undefined;
  }
  case VALUE_TAG.string: {
   const id = reader.varint();
   return id !== undefined && id < BigInt(strings.length) ? strings[Number(id)] : undefined;
  }
  case VALUE_TAG.array: {
   const count = reader.varint();
   if (count === undefined || count > BigInt(reader.remaining)) return undefined;
   const items: JsonValue[] = [];
   for (let index = 0; index < Number(count); index++) {
    const item = read_value(reader, strings, depth + 1);
    if (item === undefined) return undefined;
    items.push(item);
   }
   return items;
  }
  case VALUE_TAG.object: {
   const count = reader.varint();
   if (count === undefined || count > BigInt(reader.remaining)) return undefined;
   const object: {[key: string]: JsonValue} = {};
   let previous = -1n;
   for (let index = 0; index < Number(count); index++) {
    const id = reader.varint();
    if (id === undefined || id <= previous || id >= BigInt(strings.length)) return undefined;
    const item = read_value(reader, strings, depth + 1);
    if (item === undefined) return undefined;
    object[strings[Number(id)] as string] = item;
    previous = id;
   }
   return object;
  }
  default: return undefined;
 }
}
