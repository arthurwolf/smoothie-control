import {describe, expect, test} from "bun:test";
import {entries_from_document} from "../lib/load.ts";
import {emit_cpp_include} from "../lib/emit_native.ts";
import {build_bundle} from "../lib/model.ts";
import {is_text_output} from "../lib/pipeline.ts";
import {codes, entry_of, run, run_mutated, seed_entries, SEED_LOAD_ISSUES} from "./helpers.ts";
import type {Issue, RegistryEntry} from "../lib/types.ts";

describe("seed registry", () => {
 test("loads and validates without issues", () => {
  expect(SEED_LOAD_ISSUES).toEqual([]);
  const result = run(seed_entries());
  expect(result.issues).toEqual([]);
  // The registry grew past the six seed kinds; the seed kinds must stay present.
  expect(result.kinds).toEqual(expect.arrayContaining(["badge", "card", "chip", "divider", "label", "progress_circular"]));
 });
});

describe("schema level failures", () => {
 test("a prop without documentation is rejected", () => { expect(codes(run_mutated("label", entry => { delete entry.props.text.doc; }))).toContain("schema"); });
 test("an unknown prop type is rejected", () => { expect(codes(run_mutated("label", entry => { entry.props.text.type = "colour"; }))).toContain("schema"); });
 test("an unknown top-level key is rejected", () => { expect(codes(run_mutated("label", entry => { entry.colour = "red"; }))).toContain("schema"); });
 test("a non snake_case kind is rejected", () => { expect(codes(run_mutated("label", entry => { entry.kind = "Label"; }))).toContain("schema"); });
 test("a missing example is rejected", () => { expect(codes(run_mutated("label", entry => { delete entry.example; }))).toContain("schema"); });
});

describe("registry level failures", () => {
 test("duplicate kinds", () => {
  const entries = seed_entries();
  const copy = structuredClone(entries.find(item => item.entry.kind === "label")!);
  expect(codes(run([...entries, {...copy, source: "other/label.yaml"}]))).toContain("duplicate_kind");
 });
 test("primitive names are reserved", () => { expect(codes(run_mutated("label", entry => { entry.kind = "text"; }))).toContain("primitive_kind"); });
 test("props may not shadow common fields", () => {
  expect(codes(run_mutated("label", entry => { entry.props.layout = {type: "string", doc: "Shadows the layout field."}; }))).toContain("prop_reserved");
 });
 test("a prop is required or defaulted, not both", () => {
  expect(codes(run_mutated("label", entry => { entry.props.text.default = "x"; }))).toContain("prop_required_default");
 });
 test("enum defaults must be members", () => { expect(codes(run_mutated("label", entry => { entry.props.tone.default = "purple"; }))).toContain("prop_default_type"); });
 test("lists need max_items", () => {
  expect(codes(run_mutated("label", entry => { entry.props.names = {type: "list<string>", doc: "A list without bounds."}; }))).toContain("prop_list_bounds");
 });
 test("bindable is limited to scalar types", () => {
  expect(codes(run_mutated("label", entry => { entry.props.icon.bindable = true; }))).toContain("prop_bindable_type");
 });
 test("value table rows must share fields", () => {
  expect(codes(run_mutated("badge", entry => { delete entry.props.tone.values.error.on; }))).toContain("table_fields_inconsistent");
 });
 test("sizes need px", () => { expect(codes(run_mutated("chip", entry => { delete entry.sizes.values.small.px; }))).toContain("sizes_px"); });
 test("a root part is required", () => {
  expect(codes(run_mutated("label", entry => { delete entry.parts.root; }))).toEqual(expect.arrayContaining(["part_root"]));
 });
 test("unknown theme tokens are rejected", () => {
  expect(codes(run_mutated("label", entry => { entry.parts.text.defaults.text_role = "gigantic"; }))).toContain("part_token");
 });
 test("variant overrides must name a variant", () => {
  expect(codes(run_mutated("card", entry => { entry.parts.root.variants.glassy = {background: "surface"}; }))).toContain("part_variant");
 });
 test("actuating components must document safety", () => {
  expect(codes(run_mutated("label", entry => { entry.actuates = true; }))).toContain("actuates_safety");
 });
 test("label_from must name a literal text prop", () => {
  expect(codes(run_mutated("card", entry => { entry.a11y.label_from = "subtitle"; }))).toContain("a11y_label_from");
 });
});

describe("template failures", () => {
 test("unknown placeholders", () => { expect(codes(run_mutated("label", entry => { entry.expand.children[1].text = "{{missing}}"; }))).toContain("template_placeholder"); });
 test("bindable props only in mappable or expression positions", () => {
  expect(codes(run_mutated("label", entry => { entry.expand.children[1].text = "Value: {{text}}"; }))).toContain("template_bindable");
 });
 test("bindable props may only be compared with unset", () => {
  expect(codes(run_mutated("chip", entry => { entry.expand.children[2].if = "{{text}} == 'x'"; }))).toContain("template_if_bindable");
 });
 test("template nodes carry no style or id", () => {
  expect(codes(run_mutated("label", entry => { entry.expand.children[1].style = {foreground: "accent"}; }))).toContain("template_style");
  expect(codes(run_mutated("label", entry => { entry.expand.children[1].id = "x"; }))).toContain("template_id");
 });
 test("undeclared parts", () => { expect(codes(run_mutated("label", entry => { entry.expand.children[1].part = "ghost"; }))).toContain("part_unknown"); });
 test("unused parts", () => {
  expect(codes(run_mutated("label", entry => { entry.parts.extra = {doc: "A part nothing uses."}; }))).toContain("part_unused");
 });
 test("duplicate parts collide on generated ids", () => {
  expect(codes(run_mutated("label", entry => { entry.expand.children[0].part = "text"; }))).toContain("part_duplicate");
 });
 test("unknown field for the target kind", () => { expect(codes(run_mutated("label", entry => { entry.expand.children[1].bogus = 1; }))).toContain("template_field"); });
 test("unknown kind in a template", () => { expect(codes(run_mutated("label", entry => { entry.expand.children[1].kind = "gizmo"; }))).toContain("template_kind"); });
 test("emit of an undeclared event", () => {
  expect(codes(run_mutated("chip", entry => { entry.expand.children[2].events.activate[0] = {emit: "vanish"}; }))).toContain("event_unknown");
 });
 test("declared events must be emitted", () => {
  expect(codes(run_mutated("chip", entry => { entry.events.extra = {doc: "Never emitted anywhere."}; }))).toContain("event_unused");
 });
 test("slots must exist and be used", () => {
  expect(codes(run_mutated("card", entry => { entry.expand.children[1] = {slot: "nowhere"}; }))).toContain("slot_unknown");
  expect(codes(run_mutated("card", entry => { entry.slots.footer = {doc: "A slot nothing places."}; }))).toContain("slot_unused");
 });
 test("state auto filter needs a state_key prop", () => {
  expect(codes(run_mutated("chip", entry => { entry.state.dismissed.key = "{{text|auto}}"; }))).toContain("state_auto");
 });
 test("malformed expressions", () => {
  expect(codes(run_mutated("progress_circular", entry => { entry.expand.draw[1].end_angle = "=-90 + (360"; }))).toContain("template_expression");
 });
 test("unknown draw kinds", () => {
  expect(codes(run_mutated("progress_circular", entry => { entry.expand.draw[0].kind = "blob"; }))).toContain("template_draw");
 });
 test("part colors must name a declared part", () => {
  expect(codes(run_mutated("progress_circular", entry => { entry.expand.draw[0].color = "part:ghost"; }))).toContain("part_unknown");
 });
 test("the expansion budget is enforced", () => {
  const result = run_mutated("label", entry => {
   entry.props.rows = {type: "list<string>", max_items: 512, doc: "A bounded list that multiplies the template."};
   entry.parts.row = {doc: "One repeated row of the list."};
   entry.expand.children.push({kind: "container", part: "row", for: {each: "rows", as: "r"}, children: [{kind: "text", part: "text2", text: "{{r}}"}, {kind: "text", part: "text3", text: "{{r}}"}]});
   entry.parts.text2 = {doc: "Repeated text."};
   entry.parts.text3 = {doc: "Repeated text."};
  });
  expect(codes(result)).toContain("template_budget");
 });
 test("library cycles are detected", () => {
  const entries = seed_entries();
  const base = entry_of("label");
  const a: RegistryEntry = {...base, kind: "cycle_a", expand: {kind: "cycle_b", part: "root"}} as unknown as RegistryEntry;
  const b: RegistryEntry = {...base, kind: "cycle_b", expand: {kind: "cycle_a", part: "root"}} as unknown as RegistryEntry;
  const only = (entry: RegistryEntry): RegistryEntry => ({...entry, props: {}, parts: {root: {doc: "The only part."}}, example: {caption: "Cycle fixture.", minimal: {id: "x", kind: entry.kind}, complete: {id: "x", kind: entry.kind}}} as unknown as RegistryEntry);
  const result = run([...entries, {entry: only(a), source: "layout/cycle_a.yaml"}, {entry: only(b), source: "layout/cycle_b.yaml"}]);
  expect(codes(result)).toContain("template_cycle");
 });
});

describe("examples", () => {
 test("examples must validate against the generated screen schema", () => {
  expect(codes(run_mutated("label", entry => { entry.example.minimal.tone = "purple"; }))).toContain("example_schema");
 });
 test("examples must be nodes of their own kind", () => {
  expect(codes(run_mutated("label", entry => { entry.example.minimal.kind = "badge"; }))).toContain("example_kind");
 });
 test("examples may not contain placeholders", () => {
  expect(codes(run_mutated("label", entry => { entry.example.minimal.text = "{{text}}"; }))).toContain("example_placeholder");
 });
 test("examples need their required props", () => {
  expect(codes(run_mutated("label", entry => { delete entry.example.minimal.text; }))).toContain("example_schema");
 });
});

describe("file shape", () => {
 const issues = (): Issue[] => [];
 test("a single-entry file is named after its kind", () => {
  const list = issues();
  entries_from_document({kind: "label"}, "display/other.yaml", list);
  expect(list.map(item => item.code)).toContain("file_name");
 });
 test("a category file is named after its category and lists components", () => {
  const list = issues();
  const found = entries_from_document({category: "display", components: [{kind: "a"}, {kind: "b"}]}, "display/display.yaml", list);
  expect(list).toEqual([]);
  expect(found.map(item => item.entry.kind)).toEqual(["a", "b"]);
  const wrong = issues();
  entries_from_document({category: "display", components: []}, "display/misc.yaml", wrong);
  expect(wrong.map(item => item.code)).toContain("file_name");
 });
 test("other shapes are rejected", () => {
  const list = issues();
  entries_from_document([1], "x.yaml", list);
  entries_from_document({title: "x"}, "x.yaml", list);
  expect(list.map(item => item.code)).toEqual(["file_shape", "file_shape"]);
 });
});

describe("native bundle limits", () => {
 test("a chunk at or above 60000 bytes is refused", () => {
  const entries = seed_entries();
  const bundle = build_bundle(new Map(entries.map(item => [item.entry.kind, item.entry])));
  const huge = {...bundle, components: {...bundle.components, label: {...bundle.components.label!, expand: {kind: "container", part: "root", note: "y".repeat(61000)}}}};
  expect(emit_cpp_include(huge).issues.map(item => item.code)).toContain("native_chunk_size");
 });
 test("the raw string terminator is refused", () => {
  const entries = seed_entries();
  const bundle = build_bundle(new Map(entries.map(item => [item.entry.kind, item.entry])));
  const tricky = {...bundle, components: {...bundle.components, label: {...bundle.components.label!, expand: {kind: "container", part: "root", note: "x)sc_registry"}}}};
  expect(emit_cpp_include(tricky).issues.map(item => item.code)).toContain("native_delimiter");
 });
 test("every chunk of the seed registry is below the limit and ASCII", () => {
  const result = run(seed_entries());
  const file = result.files.find(item => item.path.endsWith("component_registry.inc"))!;
  const text = is_text_output(file) ? file.text : "";
  expect(/[^\x00-\x7f]/u.test(text)).toBe(false);
  for (const match of text.matchAll(/R"sc_registry\((.*?)\)sc_registry"/gu)) expect((match[1] ?? "").length).toBeLessThan(60000);
 });
});
