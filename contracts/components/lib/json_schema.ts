/**
 * Bounded JSON Schema (draft 2020-12 subset) validator used by the component registry tooling.
 * The repository has no JSON Schema library installed (no node_modules at the root), so the registry
 * schema and the generated screen schema are limited to the keywords implemented here. A test asserts
 * that both schemas use nothing else, so an unsupported constraint can never silently pass.
 */
// Ours
import type {JsonValue} from "./types.ts";

/** One validation failure; `path` is a JSON pointer into the instance. */
export interface SchemaIssue {readonly path: string; readonly message: string}

/** Validation keywords this implementation enforces. */
export const ENFORCED_KEYWORDS: readonly string[] = Object.freeze([
 "type", "enum", "const", "minimum", "maximum", "exclusiveMinimum", "exclusiveMaximum", "minLength", "maxLength", "pattern",
 "items", "minItems", "maxItems", "uniqueItems", "properties", "required", "additionalProperties", "patternProperties",
 "propertyNames", "minProperties", "maxProperties", "oneOf", "anyOf", "allOf", "not", "if", "then", "else", "$ref",
 "unevaluatedProperties",
]);
/** Keywords that are annotations only (never enforced, never wrong to carry). */
export const ANNOTATION_KEYWORDS: readonly string[] = Object.freeze(["$schema", "$id", "$comment", "$defs", "title", "description", "default", "examples"]);

type Schema = boolean | {readonly [key: string]: unknown};
const is_record = (value: unknown): value is {readonly [key: string]: unknown} => typeof value === "object" && value !== null && !Array.isArray(value);

/** Structural deep equality of two JSON values (key order independent). */
export function json_equal(left: unknown, right: unknown): boolean {
 if (left === right) return true;
 if (Array.isArray(left)) return Array.isArray(right) && left.length === right.length && left.every((item, index) => json_equal(item, right[index]));
 if (is_record(left) && is_record(right)) {
  const keys = Object.keys(left);
  return keys.length === Object.keys(right).length && keys.every(key => Object.hasOwn(right, key) && json_equal(left[key], right[key]));
 }
 return false;
}

function type_matches(type: string, value: unknown): boolean {
 switch (type) {
  case "string": return typeof value === "string";
  case "number": return typeof value === "number" && Number.isFinite(value);
  case "integer": return typeof value === "number" && Number.isInteger(value);
  case "boolean": return typeof value === "boolean";
  case "null": return value === null;
  case "array": return Array.isArray(value);
  case "object": return is_record(value);
  default: return false;
 }
}

interface Context {readonly root: Schema; readonly patterns: Map<string, RegExp>; depth: number}
interface Outcome {readonly issues: SchemaIssue[]; readonly evaluated: Set<string>}

function regex_for(context: Context, source: string): RegExp {
 let compiled = context.patterns.get(source);
 if (!compiled) { compiled = new RegExp(source, "u"); context.patterns.set(source, compiled); }
 return compiled;
}

function resolve_ref(context: Context, reference: string): Schema | undefined {
 if (!reference.startsWith("#")) return undefined;
 let current: unknown = context.root;
 for (const raw of reference.slice(1).split("/").filter(part => part !== "")) {
  const part = raw.replace(/~1/gu, "/").replace(/~0/gu, "~");
  if (!is_record(current) || !Object.hasOwn(current, part)) return undefined;
  current = current[part];
 }
 return typeof current === "boolean" || is_record(current) ? current : undefined;
}

function visit(schema: Schema, value: unknown, path: string, context: Context): Outcome {
 const issues: SchemaIssue[] = [];
 const evaluated = new Set<string>();
 if (schema === true) { if (is_record(value)) for (const key of Object.keys(value)) evaluated.add(key); return {issues, evaluated}; }
 if (schema === false) return {issues: [{path, message: "no value is allowed here"}], evaluated};
 if (++context.depth > 64) { context.depth--; return {issues: [{path, message: "schema nesting too deep"}], evaluated}; }
 const fail = (message: string): void => { issues.push({path, message}); };
 const absorb = (outcome: Outcome): void => { issues.push(...outcome.issues); for (const key of outcome.evaluated) evaluated.add(key); };

 if (typeof schema.$ref === "string") {
  const target = resolve_ref(context, schema.$ref);
  if (target === undefined) fail(`unresolvable reference ${schema.$ref}`); else absorb(visit(target, value, path, context));
 }
 if (schema.type !== undefined) {
  const types = Array.isArray(schema.type) ? schema.type.map(String) : [String(schema.type)];
  if (!types.some(type => type_matches(type, value))) fail(`expected ${types.join(" or ")}`);
 }
 if (Array.isArray(schema.enum) && !schema.enum.some(candidate => json_equal(candidate, value))) fail(`must be one of ${schema.enum.map(candidate => JSON.stringify(candidate)).join(", ")}`);
 if (Object.hasOwn(schema, "const") && !json_equal(schema.const, value)) fail(`must equal ${JSON.stringify(schema.const)}`);
 if (typeof value === "number") {
  if (typeof schema.minimum === "number" && value < schema.minimum) fail(`must be >= ${schema.minimum}`);
  if (typeof schema.maximum === "number" && value > schema.maximum) fail(`must be <= ${schema.maximum}`);
  if (typeof schema.exclusiveMinimum === "number" && value <= schema.exclusiveMinimum) fail(`must be > ${schema.exclusiveMinimum}`);
  if (typeof schema.exclusiveMaximum === "number" && value >= schema.exclusiveMaximum) fail(`must be < ${schema.exclusiveMaximum}`);
 }
 if (typeof value === "string") {
  const length = Array.from(value).length;
  if (typeof schema.minLength === "number" && length < schema.minLength) fail(`must have at least ${schema.minLength} characters`);
  if (typeof schema.maxLength === "number" && length > schema.maxLength) fail(`must have at most ${schema.maxLength} characters`);
  if (typeof schema.pattern === "string" && !regex_for(context, schema.pattern).test(value)) fail(`must match pattern ${schema.pattern}`);
 }
 if (Array.isArray(value)) {
  if (typeof schema.minItems === "number" && value.length < schema.minItems) fail(`must have at least ${schema.minItems} items`);
  if (typeof schema.maxItems === "number" && value.length > schema.maxItems) fail(`must have at most ${schema.maxItems} items`);
  if (schema.uniqueItems === true) for (let i = 0; i < value.length; i++) for (let j = i + 1; j < value.length; j++) if (json_equal(value[i], value[j])) { fail(`items ${i} and ${j} are identical`); i = value.length; break; }
  if (schema.items !== undefined) value.forEach((item, index) => absorb(visit(schema.items as Schema, item, `${path}/${index}`, context)));
 }
 if (is_record(value)) {
  const keys = Object.keys(value);
  if (typeof schema.minProperties === "number" && keys.length < schema.minProperties) fail(`must have at least ${schema.minProperties} properties`);
  if (typeof schema.maxProperties === "number" && keys.length > schema.maxProperties) fail(`must have at most ${schema.maxProperties} properties`);
  if (Array.isArray(schema.required)) for (const name of schema.required) if (typeof name === "string" && !Object.hasOwn(value, name)) fail(`missing required property "${name}"`);
  const properties = is_record(schema.properties) ? schema.properties : {};
  const patterns = is_record(schema.patternProperties) ? schema.patternProperties : {};
  for (const key of keys) {
   const child = `${path}/${key.replace(/~/gu, "~0").replace(/\//gu, "~1")}`;
   if (schema.propertyNames !== undefined) for (const issue of visit(schema.propertyNames as Schema, key, child, context).issues) issues.push({path: child, message: `property name ${JSON.stringify(key)}: ${issue.message}`});
   let matched = false;
   if (Object.hasOwn(properties, key)) { matched = true; evaluated.add(key); absorb(visit(properties[key] as Schema, value[key], child, context)); }
   for (const [source, sub] of Object.entries(patterns)) if (regex_for(context, source).test(key)) { matched = true; evaluated.add(key); absorb(visit(sub as Schema, value[key], child, context)); }
   if (!matched && schema.additionalProperties !== undefined) {
    if (schema.additionalProperties === false) issues.push({path: child, message: `unknown property "${key}"`});
    else { evaluated.add(key); absorb(visit(schema.additionalProperties as Schema, value[key], child, context)); }
   }
  }
 }
 if (Array.isArray(schema.allOf)) for (const sub of schema.allOf) absorb(visit(sub as Schema, value, path, context));
 if (Array.isArray(schema.anyOf)) {
  const branches = schema.anyOf.map(sub => visit(sub as Schema, value, path, context));
  const passing = branches.filter(branch => branch.issues.length === 0);
  if (passing.length === 0) fail(`matches none of the ${branches.length} alternatives (${branches.map(branch => branch.issues[0]?.message ?? "?").join("; ")})`);
  for (const branch of passing) for (const key of branch.evaluated) evaluated.add(key);
 }
 if (Array.isArray(schema.oneOf)) {
  const branches = schema.oneOf.map(sub => visit(sub as Schema, value, path, context));
  const passing = branches.filter(branch => branch.issues.length === 0);
  if (passing.length !== 1) fail(passing.length === 0 ? `matches none of the ${branches.length} alternatives (${branches.map(branch => branch.issues[0]?.message ?? "?").join("; ")})` : `matches ${passing.length} alternatives, expected exactly one`);
  else for (const key of passing[0]?.evaluated ?? []) evaluated.add(key);
 }
 if (schema.not !== undefined && visit(schema.not as Schema, value, path, context).issues.length === 0) fail("must not match the excluded schema");
 if (schema.if !== undefined) {
  const condition = visit(schema.if as Schema, value, path, context);
  if (condition.issues.length === 0) {
   for (const key of condition.evaluated) evaluated.add(key);
   if (schema.then !== undefined) absorb(visit(schema.then as Schema, value, path, context));
  } else if (schema.else !== undefined) absorb(visit(schema.else as Schema, value, path, context));
 }
 if (schema.unevaluatedProperties !== undefined && is_record(value)) {
  for (const key of Object.keys(value)) {
   if (evaluated.has(key)) continue;
   const child = `${path}/${key.replace(/~/gu, "~0").replace(/\//gu, "~1")}`;
   if (schema.unevaluatedProperties === false) issues.push({path: child, message: `unknown property "${key}"`});
   else { evaluated.add(key); absorb(visit(schema.unevaluatedProperties as Schema, value[key], child, context)); }
  }
 }
 context.depth--;
 return {issues, evaluated};
}

/** Validates `value` against `schema` (or against `root` itself when `schema` is omitted). */
export function validate_schema(root: Schema, value: unknown, schema: Schema = root): SchemaIssue[] {
 return visit(schema, value, "", {root, patterns: new Map(), depth: 0}).issues;
}

/** Validates against the schema found at a local `$ref` such as "#/$defs/node". */
export function validate_against_ref(root: Schema, reference: string, value: unknown): SchemaIssue[] {
 return validate_schema(root, value, {$ref: reference});
}

/** Every distinct keyword that appears in a schema document but is neither enforced nor an annotation. */
export function find_unsupported_keywords(root: unknown): string[] {
 const unsupported = new Set<string>();
 const known = new Set([...ENFORCED_KEYWORDS, ...ANNOTATION_KEYWORDS]);
 const schema_maps = new Set(["properties", "patternProperties", "$defs"]);
 const schema_children = new Set(["items", "additionalProperties", "propertyNames", "not", "if", "then", "else", "unevaluatedProperties"]);
 const schema_lists = new Set(["oneOf", "anyOf", "allOf"]);
 const walk = (schema: unknown): void => {
  if (!is_record(schema)) return;
  for (const [key, child] of Object.entries(schema)) {
   if (!known.has(key)) unsupported.add(key);
   if (key === "enum" || key === "const" || key === "default" || key === "examples") continue;
   if (schema_maps.has(key) && is_record(child)) {
    // The generated screen schema stores a map of per-kind schemas under $defs/components/properties.
    for (const sub of Object.values(child)) walk(sub);
   } else if (schema_children.has(key)) walk(child);
   else if (schema_lists.has(key) && Array.isArray(child)) child.forEach(walk);
  }
 };
 walk(root);
 return [...unsupported].sort();
}

/** Narrow a parsed YAML/JSON value to JsonValue (throws on undefined, functions, non-finite numbers). */
export function assert_json_value(value: unknown, path = "$"): JsonValue {
 if (value === null || typeof value === "string" || typeof value === "boolean") return value;
 if (typeof value === "number") { if (!Number.isFinite(value)) throw new Error(`${path}: non-finite number`); return value; }
 if (Array.isArray(value)) return value.map((item, index) => assert_json_value(item, `${path}[${index}]`));
 if (is_record(value)) { const out: {[key: string]: JsonValue} = {}; for (const [key, item] of Object.entries(value)) out[key] = assert_json_value(item, `${path}.${key}`); return out; }
 throw new Error(`${path}: unsupported value of type ${typeof value}`);
}
