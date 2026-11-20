import {describe, expect, test} from "bun:test";
import {generate_screen_schema, primitive_fields_from_schema, schema_text} from "../lib/emit_schema.ts";
import {emit_yaml, lint_restricted_yaml, parse_yaml} from "../lib/yaml_io.ts";
import {find_unsupported_keywords, validate_against_ref} from "../lib/json_schema.ts";
import {build_bundle, canonical_json, sort_keys} from "../lib/model.ts";
import {navigation_block, update_navigation} from "../lib/emit_docs.ts";
import {is_text_output, type OutputFile} from "../lib/pipeline.ts";
import {codes, ENTRY_SCHEMA, NAVIGATION_TEXT, run, seed_entries, SCREEN_SCHEMA} from "./helpers.ts";
import type {JsonValue, RegistryEntry} from "../lib/types.ts";

const text_of = (result: ReturnType<typeof run>, suffix: string): string => {
 const file = result.files.find(item => item.path.endsWith(suffix))!;
 if (!is_text_output(file)) throw new Error(`${suffix} is a binary output`);
 return file.text;
};

describe("determinism", () => {
 test("two builds produce byte-identical files", () => {
  const first = run(seed_entries());
  const second = run(seed_entries());
  const content = (file: OutputFile): string | Uint8Array => is_text_output(file) ? file.text : file.bytes;
  expect(first.files.map(file => [file.path, content(file)])).toEqual(second.files.map(file => [file.path, content(file)]));
 });
 test("source order and key order do not change the canonical registry or the hash", () => {
  const entries = seed_entries();
  const reversed = [...entries].reverse().map(item => ({...item, entry: sort_keys(item.entry as unknown as JsonValue) as unknown as RegistryEntry}));
  const first = run(entries);
  const second = run(reversed);
  expect(first.sha256).toBe(second.sha256);
  expect(text_of(first, "registry.json")).toBe(text_of(second, "registry.json"));
  expect(text_of(first, "component_registry.inc")).toBe(text_of(second, "component_registry.inc"));
  expect(text_of(first, "component_registry.ts")).toBe(text_of(second, "component_registry.ts"));
 });
 test("the hash is embedded identically in every runtime output", () => {
  const result = run(seed_entries());
  for (const suffix of ["component_registry.ts", "component_registry.inc"]) expect(text_of(result, suffix)).toContain(result.sha256!);
  expect(JSON.parse(text_of(result, "registry.json")).sha256).toBe(result.sha256);
 });
 test("runtime outputs drop prose but registry.json keeps it", () => {
  const result = run(seed_entries());
  expect(text_of(result, "component_registry.ts")).not.toContain("A bordered surface");
  expect(text_of(result, "component_registry.inc")).not.toContain("A bordered surface");
  expect(text_of(result, "registry.json")).toContain("A bordered surface");
 });
 test("a registry change changes the hash", () => {
  const entries = seed_entries();
  const before = run(entries).sha256;
  (entries.find(item => item.entry.kind === "label")!.entry.props!.text as {max_length?: number}).max_length = 99;
  expect(run(entries).sha256).not.toBe(before);
 });
 test("generated pages exist for every kind plus the gallery and catalogue", () => {
  const paths = run(seed_entries()).files.map(file => file.path);
  for (const kind of ["badge", "card", "chip", "divider", "label", "progress_circular"]) expect(paths).toContain(`docs/ui-manual/pages/components/${kind}.md`);
  expect(paths).toContain("docs/ui-manual/pages/component-gallery.md");
  expect(paths).toContain("docs/ui-manual/pages/components.md");
 });
 test("pages keep Liquid-sensitive text inside raw blocks", () => {
  const page = text_of(run(seed_entries()), "components/chip.md");
  expect(page.indexOf("{% raw %}")).toBeLessThan(page.indexOf("{{state.dismissed}}"));
  expect(page.lastIndexOf("{% endraw %}")).toBeGreaterThan(page.lastIndexOf("{{"));
  expect(page).toMatch(/^---\ntitle: "Chip"\nsection: "Components"\ndescription: .*\npermalink: \/pages\/components\/chip\/\n---\n/u);
 });
});

describe("generated screen schema", () => {
 const bundle = build_bundle(new Map(seed_entries().map(item => [item.entry.kind, item.entry])));
 const generated = generate_screen_schema(SCREEN_SCHEMA, bundle);
 const defs = generated.$defs as Record<string, any>; // eslint-disable-line @typescript-eslint/no-explicit-any

 test("the thirteen primitive variants (canvas and svg included) and all other definitions are untouched", () => {
  const before = SCREEN_SCHEMA.$defs as Record<string, any>; // eslint-disable-line @typescript-eslint/no-explicit-any
  for (const name of ["json", "intent", "dialog", "action", "layout", "style", "draw"]) expect(defs[name]).toEqual(before[name]);
  const primitives = (defs.node.oneOf as unknown[]).slice(0, -1);
  const original = (before.node.oneOf as unknown[]).filter(item => !(item as {$ref?: string}).$ref);
  expect(primitives).toEqual(original);
  expect(primitives.length).toBe(13);
  expect((defs.node.oneOf as {$ref?: string}[]).at(-1)).toEqual({$ref: "#/$defs/library_component"});
 });
 test("generation is idempotent and an empty registry removes the library definitions", () => {
  expect(schema_text(generate_screen_schema(generated, bundle))).toBe(schema_text(generated));
  const emptied = generate_screen_schema(generated, build_bundle(new Map()));
  expect(schema_text(emptied)).toBe(schema_text(generate_screen_schema(SCREEN_SCHEMA, build_bundle(new Map()))));
  expect(emptied.$defs).not.toHaveProperty("library_component");
 });
 test("the checked-in schema serializes exactly like the generator (two spaces, trailing newline)", () => {
  expect(schema_text(JSON.parse(JSON.stringify(SCREEN_SCHEMA)))).toBe(schema_text(SCREEN_SCHEMA));
 });
 test("only supported JSON Schema keywords are used", () => {
  expect(find_unsupported_keywords(generated)).toEqual([]);
  expect(find_unsupported_keywords(ENTRY_SCHEMA)).toEqual([]);
 });
 test("library nodes validate and invalid ones are rejected", () => {
  const check = (node: unknown): number => validate_against_ref(generated, "#/$defs/node", node).length;
  expect(check({id: "a", kind: "chip", text: "PLA"})).toBe(0);
  expect(check({id: "a", kind: "chip", bindings: {text: "session.material"}})).toBe(0);
  expect(check({id: "a", kind: "chip"})).toBeGreaterThan(0);
  expect(check({id: "a", kind: "chip", text: "PLA", bogus: true})).toBeGreaterThan(0);
  expect(check({id: "a", kind: "chip", text: "PLA", tone: "purple"})).toBeGreaterThan(0);
  expect(check({id: "a", kind: "chip", text: "PLA", bindings: {tone: "x"}})).toBeGreaterThan(0);
  expect(check({id: "a", kind: "card", title: "T", children: [{id: "b", kind: "chip", text: "x"}]})).toBe(0);
  expect(check({id: "a", kind: "card", title: "T", children: [{id: "b", kind: "chip"}]})).toBeGreaterThan(0);
  expect(check({id: "a", kind: "nonsense"})).toBeGreaterThan(0);
  expect(check({id: "a", kind: "text", text: "hello"})).toBe(0);
 });
 test("every seed example validates against the generated schema", () => {
  for (const entry of bundle.kinds.map(kind => bundle.components[kind]!)) {
   expect(validate_against_ref(generated, "#/$defs/node", entry.example.minimal)).toEqual([]);
   expect(validate_against_ref(generated, "#/$defs/node", entry.example.complete)).toEqual([]);
  }
 });
 test("primitive field tables are read from the schema", () => {
  const fields = primitive_fields_from_schema(generated);
  expect(Object.keys(fields).sort()).toEqual(["button", "canvas", "container", "icon", "image", "list", "number_input", "progress", "svg", "text", "text_input", "toggle", "value"]);
  expect(fields.container!.has("children")).toBe(true);
 });
 test("the build reports no issue category for a fully valid seed registry", () => { expect(codes(run(seed_entries()))).toEqual([]); });
});

describe("navigation", () => {
 const entries = seed_entries().map(item => item.entry);
 test("the generated block is inserted before Guides and replaced in place", () => {
  const once = update_navigation(NAVIGATION_TEXT, entries);
  expect(once.indexOf("# BEGIN generated")).toBeLessThan(once.indexOf('- title: "Guides"'));
  expect(update_navigation(once, entries)).toBe(once);
  const fewer = update_navigation(once, entries.slice(0, 1));
  expect(fewer.match(/\/pages\/components\//gu)?.length).toBe(2);
  expect(update_navigation(once, [])).toBe(update_navigation(NAVIGATION_TEXT, []));
 });
 test("the output parses and keeps the primitive pages", () => {
  const parsed = Bun.YAML.parse(update_navigation(NAVIGATION_TEXT, entries)) as {title: string; pages: {url: string}[]}[];
  const urls = parsed.flatMap(group => group.pages.map(page => page.url));
  expect(urls).toContain("/pages/component-text/");
  expect(urls).toContain("/pages/components/card/");
  expect(urls).toContain("/pages/component-gallery/");
  expect(parsed.some(group => group.title.startsWith("Library: "))).toBe(true);
  expect(navigation_block(entries).startsWith("# BEGIN generated")).toBe(true);
 });
});

describe("YAML", () => {
 const samples: JsonValue[] = [
  {a: 1, b: "text", c: true, d: null, e: [1, 2, 3], f: {g: "x", h: [true, false]}},
  {note: "multi\nline\ntext", plain: "word", quoted: "has: colon", hash: "a # b", empty: "", number_like: "12", bool_like: "yes", null_like: "null", dashy: "- item"},
  {list: [{a: 1, b: [1, {c: 2}]}, "x", ["nested", "list"], {}], empty_list: [], empty_map: {}},
  {expr: "=-90 + 360 * clamp(({{value}} - {{min}}) / ({{max}} - {{min}}), 0, 1)", cond: "{{a}} != unset && {{b}} == true", unicode: "°C × ·"},
  {long: {items: ["alpha", "beta", "gamma", "delta", "epsilon", "zeta", "eta", "theta", "iota", "kappa", "lambda", "mu", "nu"]}},
  {enabled_when: "machine.connection_state == 'connected' && machine.capabilities.set_output == true && (machine.interface_profile.fan_output ?? '') != ''", list: ["a long sentence that has to be folded because it is longer than eighty characters in total length", "short"], nested: {deeper: {text: "another very long sentence that is also folded and contains unusual characters: # and ' and \" inside the text"}}},
  {doubled: "spaces  inside a long string stay quoted because folding would collapse the doubled spaces in this text", edge: " leading space on a long string also stays quoted because folding would lose the space in front of it ", tabbed: "tab\tinside a long string that is longer than eighty characters so that folding is considered but refused"},
 ];
 test("emitted YAML parses back to the same value", () => {
  for (const sample of samples) expect(Bun.YAML.parse(emit_yaml(sample))).toEqual(sample as never);
 });
 test("long single-line text is written as a folded block that decodes to the same string", () => {
  const long = "word ".repeat(30).trim();
  const text = emit_yaml({note: long, items: [long]});
  expect(text).toContain("note: >-");
  expect(text).toContain("- >-");
  expect(Math.max(...text.split("\n").map(row => row.length))).toBeLessThanOrEqual(80);
  expect(Bun.YAML.parse(text)).toEqual({note: long, items: [long]} as never);
  expect(emit_yaml({note: "short text"})).toBe("note: short text\n");
  expect(emit_yaml({doubled: "x  ".repeat(40)})).toContain("doubled: \"");
 });
 test("every seed example and template survives the round trip", () => {
  for (const { entry } of seed_entries()) {
   for (const value of [entry.example.minimal, entry.example.complete, entry.expand, entry.parts] as unknown as JsonValue[]) expect(Bun.YAML.parse(emit_yaml(value))).toEqual(value as never);
  }
 });
 test("the output lints clean as restricted YAML", () => {
  for (const sample of samples) expect(lint_restricted_yaml(emit_yaml(sample))).toEqual([]);
 });
 test("the linter rejects duplicate keys, anchors, tags, tabs and document markers", () => {
  expect(lint_restricted_yaml("a: 1\na: 2\n").length).toBe(1);
  expect(lint_restricted_yaml("a:\n  b: 1\n  b: 2\n").length).toBe(1);
  expect(lint_restricted_yaml("a: 1\nb:\n  a: 2\n")).toEqual([]);
  expect(lint_restricted_yaml("a: &x 1\n").length).toBeGreaterThan(0);
  expect(lint_restricted_yaml("a: *x\n").length).toBeGreaterThan(0);
  expect(lint_restricted_yaml("a: !!str 1\n").length).toBeGreaterThan(0);
  expect(lint_restricted_yaml("<<: {a: 1}\n").length).toBeGreaterThan(0);
  expect(lint_restricted_yaml("---\na: 1\n").length).toBeGreaterThan(0);
  expect(lint_restricted_yaml("a:\n\tb: 1\n").length).toBeGreaterThan(0);
  expect(lint_restricted_yaml("- a: 1\n  b: 2\n- a: 3\n")).toEqual([]);
  expect(lint_restricted_yaml("text: |\n  a: 1\n  a: 2\n")).toEqual([]);
 });
 test("parse_yaml throws on lint problems", () => { expect(() => parse_yaml("a: 1\na: 2\n")).toThrow(); });
 test("canonical json sorts keys at every depth", () => { expect(canonical_json({b: {d: 1, c: 2}, a: [{z: 1, y: 2}]})).toBe('{"a":[{"y":2,"z":1}],"b":{"c":2,"d":1}}'); });
});
