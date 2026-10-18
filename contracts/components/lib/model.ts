/**
 * Canonical forms of the registry: sorted-key JSON, the bundle with its sha256, and the prose-free
 * runtime projection embedded in the TypeScript and C++ outputs.
 */
// External
import {createHash} from "node:crypto";
// Ours
import type {JsonObject, JsonValue, RegistryBundle, RegistryEntry, RegistryProp, ValueTable} from "./types.ts";

/** Deep copy with every object's keys in code-point order; arrays keep their order. */
export function sort_keys(value: JsonValue): JsonValue {
 if (Array.isArray(value)) return (value as readonly JsonValue[]).map(sort_keys);
 if (value !== null && typeof value === "object") {
  const source = value as {readonly [key: string]: JsonValue};
  const out: {[key: string]: JsonValue} = {};
  for (const key of Object.keys(source).sort()) out[key] = sort_keys(source[key] as JsonValue);
  return out;
 }
 return value;
}

/** Compact canonical JSON text (sorted keys, no whitespace). */
export function canonical_json(value: JsonValue): string { return JSON.stringify(sort_keys(value)); }

/** Pretty canonical JSON (sorted keys, two-space indent, trailing newline). */
export function pretty_json(value: JsonValue): string { return `${JSON.stringify(sort_keys(value), null, 2)}\n`; }

export function sha256_hex(text: string): string { return createHash("sha256").update(text).digest("hex"); }

/** Builds the canonical bundle. The hash covers the compact canonical JSON of {components, kinds, schema_version}. */
export function build_bundle(entries: ReadonlyMap<string, RegistryEntry>): RegistryBundle {
 const kinds = [...entries.keys()].sort();
 const components: {[kind: string]: RegistryEntry} = {};
 for (const kind of kinds) components[kind] = sort_keys(entries.get(kind) as unknown as JsonValue) as unknown as RegistryEntry;
 const body = {schema_version: "0.1" as const, kinds, components};
 const sha256 = sha256_hex(canonical_json(body as unknown as JsonValue));
 return {...body, sha256};
}

/** The registry.json document: the bundle itself. */
export function bundle_json(bundle: RegistryBundle): string { return pretty_json(bundle as unknown as JsonValue); }

// ---- runtime projection ---------------------------------------------------------------------------------------------
/** Prop as the runtime needs it: no documentation. */
export type RuntimeProp = Omit<RegistryProp, "doc" | "values" | "fields"> & {readonly values?: readonly string[] | Readonly<Record<string, Readonly<Record<string, string | number | boolean>>>>; readonly fields?: Readonly<Record<string, RuntimeProp>>};

function strip_table(table: ValueTable): Record<string, Record<string, string | number | boolean>> {
 const out: Record<string, Record<string, string | number | boolean>> = {};
 for (const [name, row] of Object.entries(table)) {
  const fields: Record<string, string | number | boolean> = {};
  for (const [field, value] of Object.entries(row)) if (field !== "doc") fields[field] = value;
  out[name] = fields;
 }
 return out;
}

function strip_prop(prop: RegistryProp): RuntimeProp {
 const {doc: _doc, values, fields, ...rest} = prop;
 const out: {-readonly [K in keyof RuntimeProp]: RuntimeProp[K]} = {...rest};
 if (values !== undefined) out.values = Array.isArray(values) ? [...(values as readonly string[])] : strip_table(values as ValueTable);
 if (fields !== undefined) out.fields = Object.fromEntries(Object.entries(fields).map(([name, sub]) => [name, strip_prop(sub)]));
 return out;
}

/** Projection of an entry for the runtimes: prose, examples and panel/safety notes are removed. */
export function runtime_projection(entry: RegistryEntry): JsonObject {
 const out: {[key: string]: JsonValue} = {kind: entry.kind, category: entry.category};
 const map = <T>(source: Readonly<Record<string, T>> | undefined, convert: (item: T) => JsonValue): JsonValue | undefined =>
  source === undefined ? undefined : Object.fromEntries(Object.entries(source).map(([name, item]) => [name, convert(item)]));
 const put = (key: string, value: JsonValue | undefined): void => { if (value !== undefined) out[key] = value; };
 put("props", map(entry.props, item => strip_prop(item) as unknown as JsonValue));
 put("types", map(entry.types, record => Object.fromEntries(Object.entries(record).map(([name, prop]) => [name, strip_prop(prop) as unknown as JsonValue]))));
 put("slots", map(entry.slots, (slot): JsonValue => (slot.max_items === undefined ? {} : {max_items: slot.max_items})));
 put("common", entry.common === undefined ? undefined : [...entry.common]);
 if (entry.variants) out.variants = {default: entry.variants.default, values: strip_table(entry.variants.values)};
 if (entry.sizes) out.sizes = {default: entry.sizes.default, values: strip_table(entry.sizes.values)};
 put("parts", map(entry.parts, part => {
  const projected: {[key: string]: JsonValue} = {};
  if (part.defaults) projected.defaults = {...part.defaults};
  if (part.variants) projected.variants = Object.fromEntries(Object.entries(part.variants).map(([name, style]) => [name, {...style}]));
  return projected;
 }));
 put("events", map(entry.events, () => ({})));
 put("state", map(entry.state, state => {
  const projected: {[key: string]: JsonValue} = {scope: state.scope};
  if (state.key !== undefined) projected.key = state.key;
  if (state.default !== undefined) projected.default = state.default;
  if (state.per_item === true) projected.per_item = true;
  return projected;
 }));
 if (entry.a11y) {
  const a11y: {[key: string]: JsonValue} = {};
  if (entry.a11y.role !== undefined) a11y.role = entry.a11y.role;
  if (entry.a11y.label_required !== undefined) a11y.label_required = entry.a11y.label_required;
  if (entry.a11y.label_from !== undefined) a11y.label_from = entry.a11y.label_from;
  out.a11y = a11y;
 }
 out.expand = entry.expand;
 return sort_keys(out) as JsonObject;
}

/** Runtime projections of every kind, sorted by kind. */
export function runtime_components(bundle: RegistryBundle): Record<string, JsonObject> {
 const out: Record<string, JsonObject> = {};
 for (const kind of bundle.kinds) out[kind] = runtime_projection(bundle.components[kind] as RegistryEntry);
 return out;
}
