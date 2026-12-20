/** The binary component registry (SCRG v1): exact round trip of the real registry and fail-closed structural checks. */
// External
import {describe, expect, test} from "bun:test";
// Ours
import {canonical_json, runtime_components} from "../lib/model.ts";
import {decode_binary_registry, encode_binary_registry, REGISTRY_BINARY_HEADER_BYTES} from "../lib/registry_binary.ts";
import {is_text_output, OUTPUT_PATHS} from "../lib/pipeline.ts";
import type {JsonObject, JsonValue} from "../lib/types.ts";
import {run, seed_entries} from "./helpers.ts";

const RESULT = run(seed_entries());
const binary_output = RESULT.files.find(file => file.path === OUTPUT_PATHS.binary_registry);
const BYTES = binary_output !== undefined && !is_text_output(binary_output) ? binary_output.bytes : new Uint8Array();

/** The runtime projection exactly as the JSON include embeds it (canonical JSON, re-read). */
function canonical_components(): Record<string, JsonObject> {
 const registry = RESULT.files.find(file => file.path === OUTPUT_PATHS.registry);
 if (registry === undefined || !is_text_output(registry)) throw new Error("registry.json missing from the pipeline output");
 const components = runtime_components(JSON.parse(registry.text));
 const out: Record<string, JsonObject> = {};
 for (const [kind, value] of Object.entries(components)) out[kind] = JSON.parse(canonical_json(value as JsonValue)) as JsonObject;
 return out;
}

/** Copy of `bytes` with one byte xor-ed. */
function flipped(bytes: Uint8Array, at: number, mask = 0xff): Uint8Array {
 const copy = bytes.slice();
 copy[at] = (copy[at] as number) ^ mask;
 return copy;
}

describe("binary component registry", () => {
 test("the pipeline emits the .screg bytes and a matching C++ include", () => {
  expect(BYTES.length).toBeGreaterThan(REGISTRY_BINARY_HEADER_BYTES);
  const include = RESULT.files.find(file => file.path === OUTPUT_PATHS.cpp_binary);
  expect(include !== undefined && is_text_output(include)).toBe(true);
  if (include === undefined || !is_text_output(include)) return;
  expect(include.text).toContain(`kByteCount = ${BYTES.length};`);
  expect(include.text).toContain(RESULT.binary_sha256!);
  expect(include.text).toContain(RESULT.sha256!);
 });
 test("every kind decodes to exactly the JSON projection", () => {
  const decoded = decode_binary_registry(BYTES);
  expect(decoded.ok).toBe(true);
  if (!decoded.ok) return;
  const expected = canonical_components();
  expect(Object.keys(decoded.components)).toEqual(Object.keys(expected));
  expect(canonical_json(decoded.components as unknown as JsonValue)).toBe(canonical_json(expected as unknown as JsonValue));
 });
 test("encoding is deterministic and independent of key order", () => {
  const components = canonical_components();
  const reversed: Record<string, JsonObject> = {};
  for (const kind of Object.keys(components).reverse()) reversed[kind] = Object.fromEntries(Object.entries(components[kind] as JsonObject).reverse()) as JsonObject;
  expect(Buffer.from(encode_binary_registry(reversed)).equals(Buffer.from(BYTES))).toBe(true);
 });
 test("numbers, negative zero and non-ASCII text survive exactly", () => {
  const value = {kind: "z", n: [0, -0, 1, -1, 2 ** 53, -(2 ** 53), 0.1, -1.5e300, 5e-324, 2 ** 60], t: "é ☃ \u{1F600}", "é": null, a: true, b: false};
  const decoded = decode_binary_registry(encode_binary_registry({z: value as unknown as JsonObject}));
  expect(decoded.ok).toBe(true);
  if (!decoded.ok) return;
  const z = decoded.components.z as unknown as typeof value;
  expect(z.n.map(item => Object.is(item, -0) ? "-0" : item)).toEqual(value.n.map(item => Object.is(item, -0) ? "-0" : item));
  expect(z.t).toBe(value.t);
  expect(Object.keys(z).sort()).toEqual(Object.keys(value).sort());
 });
 test("structural corruption is rejected", () => {
  for (const at of [0, 4, 6, 8, 12, 16, 20, 24, 28, REGISTRY_BINARY_HEADER_BYTES + 3]) expect(decode_binary_registry(flipped(BYTES, at)).ok).toBe(false);
  expect(decode_binary_registry(BYTES.subarray(0, BYTES.length - 1)).ok).toBe(false);
  expect(decode_binary_registry(new Uint8Array()).ok).toBe(false);
 });
});

test("archived definitions never enter the active registry, schema or runtime binary", async () => {
 const archived = new Bun.Glob("archive/**/*.yaml").scanSync({cwd: import.meta.dir + "/.."});
 const active = new Set(seed_entries().map(item => item.entry.kind));
 const decoded = decode_binary_registry(BYTES);
 if (!decoded.ok) throw new Error("Cannot decode active registry");
 const schema = JSON.parse(await Bun.file(import.meta.dir + "/../../schema/screen.schema.json").text());
 const names = [...archived].map(path => path.split("/").pop()!.slice(0, -5));
 expect(names).toContain("step_selector");
 for (const name of names) {
  expect(active.has(name)).toBe(false);
  expect(Object.hasOwn(schema.$defs.components.properties, name)).toBe(false);
  expect(Object.hasOwn(decoded.components, name)).toBe(false);
 }
});
