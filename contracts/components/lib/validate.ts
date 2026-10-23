/**
 * Semantic validation of registry entries: everything the JSON Schema cannot say (cross references between
 * props, parts, events, slots, state and the expansion template). Returns structured issues, never throws.
 */
// Ours
import {validate_schema} from "./json_schema.ts";
import {check_expression_shape, EXPRESSION_FUNCTIONS, expression_calls, expression_names, parse_condition, scan_placeholders, type PlaceholderRef} from "./template_language.ts";
import {BORDER_TOKENS, COLOR_TOKENS, DRAW_KINDS, MAX_EXPANDED_NODES, MAX_EXPANSION_DEPTH, PLANNED_PRIMITIVE_FIELDS, PRIMITIVE_EVENTS, RADII_TOKENS, TEXT_ROLES} from "./vocabulary.ts";
import {BASE_COMMON_FIELDS, MAPPABLE_FIELDS, PART_PROPERTIES, PRIMITIVE_KINDS, type Issue, type PartStyle, type RegistryEntry, type RegistryProp, type SourcedEntry, type ValueTable} from "./types.ts";

type Rec = {readonly [key: string]: unknown};
const is_rec = (value: unknown): value is Rec => typeof value === "object" && value !== null && !Array.isArray(value);

/** Everything the validator needs from outside the registry files. */
export interface ValidationContext {
 /** Parsed registry.schema.json. */
 readonly entry_schema: Rec;
 /** Field names each primitive accepts, read from screen.schema.json (common fields included). */
 readonly primitive_fields: Readonly<Record<string, ReadonlySet<string>>>;
}

/** Builtin record type usable as `list<item>`. */
export const BUILTIN_ITEM_FIELDS: Readonly<Record<string, RegistryProp>> = Object.freeze({
 key: {type: "string", doc: "Stable identity of the item."},
 text: {type: "text", doc: "Visible label."},
 icon: {type: "icon", doc: "Optional leading icon."},
 value: {type: "any", doc: "Payload carried by the item."},
 enabled: {type: "boolean", doc: "False = shown but not selectable."},
});
/** Layout keys a primitive may drive from `bindings:` (components-v0.1 section 10.5). */
const LAYOUT_BINDABLE: readonly string[] = ["grow", "shrink", "basis", "width", "height", "min_width", "max_width", "min_height", "max_height", "gap"];
const SCALAR_LIST_TYPES = ["number", "integer", "boolean", "string", "text", "color", "length", "state_key", "asset", "icon", "expression"];
const BINDABLE_TYPES = ["number", "integer", "boolean", "string", "text", "color", "enum"];
const RESERVED_PROP_NAMES = ["id", "kind", "layout", "style", "a11y", "visible_when", "enabled_when", "bindings", "events", "on_change", "extensions", "variant", "size", "density", "color", "slots", "children", "part", "if", "for"];
const TEMPLATE_KEYS = ["kind", "part", "if", "for"];
const HEX_COLOR = /^#[0-9a-fA-F]{6}(?:[0-9a-fA-F]{2})?$/u;

/** Table fields (everything but `doc`) shared by all values of a value table. */
export function table_fields(table: ValueTable): string[] {
 const names = new Set<string>();
 for (const entry of Object.values(table)) for (const key of Object.keys(entry)) if (key !== "doc") names.add(key);
 return [...names].sort();
}

/** Names of the enum members of a prop (list form or table form). */
export function enum_members(prop: RegistryProp): string[] {
 if (Array.isArray(prop.values)) return [...(prop.values as readonly string[])];
 return prop.values ? Object.keys(prop.values) : [];
}

function is_value_table(values: RegistryProp["values"]): values is ValueTable { return values !== undefined && !Array.isArray(values); }

type Location = "plain" | "mappable" | "expression";
interface LoopVar {readonly name: string; readonly record: Readonly<Record<string, RegistryProp>> | null; readonly scalar_type: string | null}
interface Resolution {readonly ok: boolean; readonly message?: string; readonly bindable: boolean}

/** Per-entry checker. */
class EntryChecker {
 readonly issues: Issue[] = [];
 private readonly props: Readonly<Record<string, RegistryProp>>;
 private readonly parts_declared: Set<string>;
 private readonly derived_fields = new Set<string>();
 private readonly used_parts = new Set<string>();
 private readonly parts_seen = new Map<string, string>();
 private readonly emitted = new Set<string>();
 private readonly used_slots = new Set<string>();

 constructor(private readonly entry: RegistryEntry, private readonly source: string, private readonly all: ReadonlyMap<string, RegistryEntry>, private readonly context: ValidationContext) {
  this.props = entry.props ?? {};
  this.parts_declared = new Set(Object.keys(entry.parts ?? {}));
 }

 private add(code: string, path: string, message: string): void { this.issues.push({code, kind: this.entry.kind, path, message, source: this.source}); }

 /** Runs every check of the entry. */
 run(): void {
  this.check_props();
  this.check_common_sections();
  this.check_parts();
  this.check_state();
  this.check_misc();
  this.check_template();
  const worst = count_nodes(this.entry.expand, this.entry, this.all, [this.entry.kind]);
  if (worst.nodes > MAX_EXPANDED_NODES) this.add("template_budget", "/expand", `expands to up to ${worst.nodes} nodes; the limit is ${MAX_EXPANDED_NODES}`);
  if (worst.depth > MAX_EXPANSION_DEPTH) this.add("template_depth", "/expand", `library components nest ${worst.depth} levels deep; the limit is ${MAX_EXPANSION_DEPTH}`);
  if (worst.cycle) this.add("template_cycle", "/expand", `expansion reaches ${this.entry.kind} again through ${worst.cycle}`);
 }

 // ---- props -------------------------------------------------------------------------------------------------------
 private check_props(): void {
  const slot_names = Object.keys(this.entry.slots ?? {});
  for (const [name, prop] of Object.entries(this.props)) {
   const path = `/props/${name}`;
   if (RESERVED_PROP_NAMES.includes(name)) this.add("prop_reserved", path, `"${name}" is reserved for the common node fields`);
   if (slot_names.includes(name)) this.add("prop_slot_clash", path, `"${name}" is also a slot name`);
   this.check_prop(prop, path, true);
  }
  const enum_props = Object.entries(this.props).filter(([, prop]) => prop.type === "enum" && is_value_table(prop.values));
  for (const [name, prop] of enum_props) this.collect_table_fields(name, prop.values as ValueTable, `/props/${name}/values`);
  if (this.entry.variants) this.collect_table_fields("variant", this.entry.variants.values, "/variants/values");
  if (this.entry.sizes) this.collect_table_fields("size", this.entry.sizes.values, "/sizes/values");
  for (const field of this.derived_fields) if (Object.hasOwn(this.props, field)) this.add("prop_derived_clash", `/props/${field}`, `"${field}" clashes with a template local derived from an enum value table`);
 }

 private collect_table_fields(prop_name: string, table: ValueTable, path: string): void {
  const fields = table_fields(table);
  for (const field of fields) {
   this.derived_fields.add(`${prop_name}_${field}`);
   for (const [member, row] of Object.entries(table)) if (!Object.hasOwn(row, field)) this.add("table_fields_inconsistent", `${path}/${member}`, `value "${member}" lacks field "${field}" that other values define`);
  }
 }

 private check_prop(prop: RegistryProp, path: string, top_level: boolean): void {
  const type = prop.type;
  const list_match = /^list<([a-z][a-z0-9_]*)>$/u.exec(type);
  if (prop.required === true && prop.default !== undefined) this.add("prop_required_default", path, "a prop is either required or has a default, not both");
  if (type === "enum") {
   if (prop.values === undefined) this.add("prop_enum_values", path, "enum props need `values`");
   else if (prop.default !== undefined && !enum_members(prop).includes(String(prop.default))) this.add("prop_default_type", `${path}/default`, `default ${JSON.stringify(prop.default)} is not one of the enum values`);
   else if (prop.default === undefined && prop.required !== true) this.add("prop_enum_default", path, "an enum prop needs a default or `required: true` so templates always receive a value");
  } else if (prop.values !== undefined) this.add("prop_enum_values", path, "`values` is only valid on enum props");
  if (list_match) {
   const item = list_match[1] ?? "";
   if (prop.max_items === undefined) this.add("prop_list_bounds", path, "list props must declare `max_items` (lists are always bounded)");
   if (!SCALAR_LIST_TYPES.includes(item) && item !== "item" && !Object.hasOwn(this.entry.types ?? {}, item)) this.add("prop_list_type", path, `unknown list item type "${item}" (scalar types, the builtin item, or a name declared under types)`);
  } else if (prop.max_items !== undefined) this.add("prop_list_bounds", path, "`max_items` is only valid on list props");
  if (type === "object") { if (prop.fields === undefined) this.add("prop_object_fields", path, "object props need `fields`"); }
  else if (prop.fields !== undefined) this.add("prop_object_fields", path, "`fields` is only valid on object props");
  if (prop.bindable === true) {
   if (!top_level) this.add("prop_bindable_type", path, "only top-level props can be bindable");
   else if (!BINDABLE_TYPES.includes(type) && type !== "list<item>") this.add("prop_bindable_type", path, `props of type ${type} cannot be bindable (only ${BINDABLE_TYPES.join(", ")})`);
  }
  if (prop.min !== undefined && prop.max !== undefined && prop.min > prop.max) this.add("prop_range", path, "`min` is greater than `max`");
  if ((prop.min !== undefined || prop.max !== undefined) && !["number", "integer", "length"].includes(type)) this.add("prop_range", path, "`min`/`max` are only valid on number, integer and length props");
  if (prop.max_length !== undefined && !["string", "text", "expression"].includes(type)) this.add("prop_range", path, "`max_length` is only valid on string, text and expression props");
  if (prop.default !== undefined && type !== "enum") {
   const problem = this.value_problem(prop, prop.default);
   if (problem) this.add("prop_default_type", `${path}/default`, problem);
  }
  for (const [name, sub] of Object.entries(prop.fields ?? {})) this.check_prop(sub, `${path}/fields/${name}`, false);
 }

 /** Returns a message when `value` does not fit the prop's type, otherwise undefined. */
 private value_problem(prop: RegistryProp, value: unknown): string | undefined {
  const type = prop.type;
  const numeric = (): string | undefined => {
   if (typeof value !== "number" || !Number.isFinite(value)) return "expected a finite number";
   if (type === "integer" && !Number.isInteger(value)) return "expected an integer";
   if (prop.min !== undefined && value < prop.min) return `below the minimum ${prop.min}`;
   if (prop.max !== undefined && value > prop.max) return `above the maximum ${prop.max}`;
   return undefined;
  };
  switch (type) {
   case "number": case "integer": return numeric();
   case "boolean": return typeof value === "boolean" ? undefined : "expected true or false";
   case "string": case "text": case "color": case "icon": case "asset": case "state_key": case "expression":
    if (typeof value !== "string") return "expected a string";
    if (prop.max_length !== undefined && Array.from(value).length > prop.max_length) return `longer than max_length ${prop.max_length}`;
    return undefined;
   case "length": return typeof value === "number" || value === "auto" || (is_rec(value) && typeof value.percent === "number") ? undefined : "expected a number, auto or {percent: n}";
   case "any": return ["string", "number", "boolean"].includes(typeof value) ? undefined : "expected a scalar";
   case "action": return is_rec(value) ? undefined : "expected an action mapping";
   case "actions": return Array.isArray(value) && value.every(is_rec) ? undefined : "expected a list of action mappings";
   case "object": return is_rec(value) ? undefined : "expected a mapping";
   default:
    if (type.startsWith("list<")) {
     if (!Array.isArray(value)) return "expected a list";
     if (prop.max_items !== undefined && value.length > prop.max_items) return `more than max_items ${prop.max_items}`;
     return undefined;
    }
    return undefined;
  }
 }

 // ---- variants, sizes, common ---------------------------------------------------------------------------------------
 private check_common_sections(): void {
  const entry = this.entry;
  for (const name of entry.common ?? []) {
   if (name === "variant" && !entry.variants) this.add("common_without_section", "/common", "`variant` is listed in common but the entry declares no `variants`");
   if (name === "size" && !entry.sizes) this.add("common_without_section", "/common", "`size` is listed in common but the entry declares no `sizes`");
  }
  if (entry.variants && !Object.hasOwn(entry.variants.values, entry.variants.default)) this.add("variants_default", "/variants/default", `default variant "${entry.variants.default}" is not one of the variant values`);
  if (entry.sizes) {
   if (!Object.hasOwn(entry.sizes.values, entry.sizes.default)) this.add("sizes_default", "/sizes/default", `default size "${entry.sizes.default}" is not one of the size values`);
   for (const [name, row] of Object.entries(entry.sizes.values)) if (typeof row.px !== "number") this.add("sizes_px", `/sizes/values/${name}`, "every size needs a numeric `px`");
  }
 }

 // ---- parts ---------------------------------------------------------------------------------------------------------
 private check_parts(): void {
  const parts = this.entry.parts ?? {};
  if (!Object.hasOwn(parts, "root")) this.add("part_root", "/parts", "every component declares a `root` part (the styling slot of its root node)");
  const variants = Object.keys(this.entry.variants?.values ?? {});
  for (const [name, part] of Object.entries(parts)) {
   this.check_part_style(part.defaults, `/parts/${name}/defaults`);
   for (const [variant, style] of Object.entries(part.variants ?? {})) {
    if (!variants.includes(variant)) this.add("part_variant", `/parts/${name}/variants/${variant}`, `"${variant}" is not a declared variant`);
    this.check_part_style(style, `/parts/${name}/variants/${variant}`);
   }
  }
 }

 private check_part_style(style: PartStyle | undefined, path: string): void {
  if (!style) return;
  for (const [property, value] of Object.entries(style)) {
   if (!PART_PROPERTIES.includes(property)) { this.add("part_property", `${path}/${property}`, `unknown part property "${property}"`); continue; }
   if (typeof value === "string") {
    const scan = scan_placeholders(value);
    for (const error of scan.errors) this.add("template_placeholder", `${path}/${property}`, error);
    for (const ref of scan.refs) this.check_ref(ref, `${path}/${property}`, "plain", []);
    if (scan.refs.length > 0) continue;
    const ok = property === "text_role" ? TEXT_ROLES.includes(value)
     : property === "radius" ? RADII_TOKENS.includes(value)
     : property === "border_width" ? BORDER_TOKENS.includes(value)
     : property === "opacity" ? false
     : COLOR_TOKENS.includes(value) || HEX_COLOR.test(value);
    if (!ok) this.add("part_token", `${path}/${property}`, `"${value}" is not a known ${property === "text_role" ? "text role" : property === "radius" ? "radius token" : property === "border_width" ? "border token" : "color token or #rrggbb"}`);
   }
  }
 }

 // ---- state ---------------------------------------------------------------------------------------------------------
 private check_state(): void {
  for (const [name, state] of Object.entries(this.entry.state ?? {})) {
   const path = `/state/${name}`;
   if (state.key !== undefined) {
    const scan = scan_placeholders(state.key);
    for (const error of scan.errors) this.add("template_placeholder", `${path}/key`, error);
    for (const ref of scan.refs) {
     if (ref.filter === "auto") {
      const prop = this.props[ref.path[0] ?? ""];
      if (ref.path.length !== 1 || prop?.type !== "state_key") this.add("state_auto", `${path}/key`, `${ref.raw}: the auto filter needs a state_key prop`);
     } else this.check_ref(ref, `${path}/key`, "plain", []);
    }
   }
   this.check_value_refs(state.default, `${path}/default`, "plain", []);
  }
 }

 // ---- misc ----------------------------------------------------------------------------------------------------------
 private check_misc(): void {
  const entry = this.entry;
  if (entry.actuates === true && entry.safety === undefined) this.add("actuates_safety", "/safety", "a component that `actuates` must document its `safety` behavior");
  const label_from = entry.a11y?.label_from;
  if (label_from !== undefined) {
   const prop = this.props[label_from];
   if (!prop) this.add("a11y_label_from", "/a11y/label_from", `"${label_from}" is not a prop`);
   else if (prop.bindable === true || !["string", "text"].includes(prop.type)) this.add("a11y_label_from", "/a11y/label_from", "label_from must name a literal (non-bindable) string or text prop");
  }
  const text = JSON.stringify([entry.example.caption, entry.example.minimal, entry.example.complete]);
  if (text.includes("{{")) this.add("example_placeholder", "/example", "examples are authored screen YAML and must not contain {{placeholders}}");
 }

 // ---- template ------------------------------------------------------------------------------------------------------
 private check_template(): void {
  const root = this.entry.expand;
  if (root.part !== undefined && root.part !== "root") this.add("template_root_part", "/expand/part", "the root template node is always the `root` part");
  if (root.slot !== undefined) this.add("template_root_slot", "/expand", "the root template node must be a real node, not a slot reference");
  this.walk_node(root, "/expand", true, []);
  for (const part of this.parts_declared) if (!this.used_parts.has(part)) this.add("part_unused", `/parts/${part}`, `part "${part}" is declared but no template node or draw color uses it`);
  for (const event of Object.keys(this.entry.events ?? {})) if (!this.emitted.has(event)) this.add("event_unused", `/events/${event}`, `event "${event}" is declared but never emitted by an {emit: ${event}} action`);
  for (const slot of Object.keys(this.entry.slots ?? {})) if (!this.used_slots.has(slot)) this.add("slot_unused", `/slots/${slot}`, `slot "${slot}" is declared but never placed with {slot: ${slot}}`);
 }

 private child_entry(kind: string): RegistryEntry | undefined { return this.all.get(kind); }

 private allowed_fields(kind: string): ReadonlySet<string> | undefined {
  const primitive = this.context.primitive_fields[kind];
  if (primitive) {
   const fields = new Set(primitive);
   for (const planned of PLANNED_PRIMITIVE_FIELDS[kind] ?? []) fields.add(planned);
   if (kind === "canvas" || kind === "svg") fields.add("events");
   fields.delete("id"); fields.delete("style");
   for (const key of TEMPLATE_KEYS) fields.add(key);
   return fields;
  }
  if (PRIMITIVE_KINDS.includes(kind) && kind === "svg") {
   const fields = new Set([...BASE_COMMON_FIELDS, ...(PLANNED_PRIMITIVE_FIELDS.svg ?? []), ...TEMPLATE_KEYS]);
   fields.delete("id"); fields.delete("style");
   return fields;
  }
  const child = this.child_entry(kind);
  if (!child) return undefined;
  const fields = new Set<string>(BASE_COMMON_FIELDS);
  fields.delete("id"); fields.delete("style");
  if (child.variants) fields.add("variant");
  if (child.sizes) fields.add("size");
  for (const extra of child.common ?? []) if (extra === "density" || extra === "color") fields.add(extra);
  for (const name of Object.keys(child.props ?? {})) fields.add(name);
  for (const name of Object.keys(child.slots ?? {})) fields.add(name);
  for (const key of TEMPLATE_KEYS) fields.add(key);
  return fields;
 }

 private walk_node(node: unknown, path: string, is_root: boolean, loops: readonly LoopVar[]): void {
  if (!is_rec(node)) { this.add("template_node", path, "a template node must be a mapping"); return; }
  if (node.slot !== undefined) {
   for (const key of Object.keys(node)) if (key !== "slot" && key !== "if" && key !== "defaults") this.add("template_slot", `${path}/${key}`, "a {slot: name} reference only accepts `if` and `defaults`");
   const defaults = node.defaults;
   if (defaults !== undefined) {
    if (typeof defaults !== "object" || defaults === null || Array.isArray(defaults)) this.add("template_slot_defaults", `${path}/defaults`, "`defaults` must map a node kind or \"*\" to the fields it fills in");
    else for (const [kind_key, fields] of Object.entries(defaults)) if (typeof fields !== "object" || fields === null || Array.isArray(fields) || Object.hasOwn(fields, "id") || Object.hasOwn(fields, "kind")) this.add("template_slot_defaults", `${path}/defaults/${kind_key}`, "each entry must be a mapping of node fields (never `id` or `kind`)");
   }
   const name = String(node.slot);
   if (!Object.hasOwn(this.entry.slots ?? {}, name)) this.add("slot_unknown", `${path}/slot`, `slot "${name}" is not declared under slots`);
   else if (this.used_slots.has(name)) this.add("slot_duplicate", `${path}/slot`, `slot "${name}" is placed more than once`);
   this.used_slots.add(name);
   if (typeof node.if === "string") this.check_condition(node.if, `${path}/if`, loops);
   return;
  }
  const kind = node.kind;
  if (typeof kind !== "string") { this.add("template_kind", `${path}/kind`, "a template node needs a string `kind`"); return; }
  const allowed = this.allowed_fields(kind);
  if (!allowed) { this.add("template_kind", `${path}/kind`, `"${kind}" is neither a primitive nor a registered library kind`); return; }
  if (node.style !== undefined) this.add("template_style", `${path}/style`, "template nodes carry no `style`; declare it under parts.<part>.defaults so themes can override it");
  if (node.id !== undefined) this.add("template_id", `${path}/id`, "template nodes carry no `id`; ids are generated as <author id>.<part>");
  for (const key of Object.keys(node)) if (key !== "style" && key !== "id" && !allowed.has(key)) this.add("template_field", `${path}/${key}`, `"${key}" is not a field of ${kind}`);

  const part = typeof node.part === "string" ? node.part : is_root ? "root" : undefined;
  if (part === undefined) this.add("template_part", `${path}/part`, "every template node except the root needs a `part`");
  else {
   if (!this.parts_declared.has(part)) this.add("part_unknown", `${path}/part`, `part "${part}" is not declared under parts`);
   const earlier = this.parts_seen.get(part);
   if (earlier !== undefined) this.add("part_duplicate", `${path}/part`, `part "${part}" is already used by ${earlier}; generated ids would collide`);
   else this.parts_seen.set(part, path);
   this.used_parts.add(part);
  }

  let scope_loops = loops;
  if (node.for !== undefined) {
   const spec = is_rec(node.for) ? node.for : {};
   const each = typeof spec.each === "string" ? spec.each : "";
   const alias = typeof spec.as === "string" ? spec.as : "";
   const list = this.props[each];
   const list_type = /^list<([a-z][a-z0-9_]*)>$/u.exec(list?.type ?? "")?.[1];
   if (spec.count !== undefined) {
    // Count loop: `for: {count: <integer | "{{prop}}" | "{{= expr}}">, as: i, max?: n}`; the loop variable is the index.
    const max = spec.max;
    if (spec.each !== undefined) this.add("template_for", `${path}/for`, "for takes either each or count, not both");
    if (typeof spec.count !== "number" && typeof spec.count !== "string") this.add("template_for", `${path}/for/count`, "count must be an integer or a placeholder string");
    else if (typeof spec.count === "number" && (!Number.isInteger(spec.count) || spec.count < 0 || spec.count > 256)) this.add("template_for", `${path}/for/count`, "a literal count is an integer from 0 to 256");
    else if (typeof spec.count === "string") {
     this.check_value_refs(spec.count, `${path}/for/count`, "plain", loops);
     const bounded_prop = /^\{\{([a-z][a-z0-9_]*)\}\}$/u.exec(spec.count)?.[1];
     const prop = bounded_prop === undefined ? undefined : this.props[bounded_prop];
     if (max === undefined && !(prop && typeof prop.max === "number")) this.add("template_for", `${path}/for/max`, "a computed count needs for.max (an integer bound) unless it is a single integer prop that declares max");
    }
    if (max !== undefined && (typeof max !== "number" || !Number.isInteger(max) || max < 0 || max > 256)) this.add("template_for", `${path}/for/max`, "for.max is an integer from 0 to 256");
    if (alias === "" || Object.hasOwn(this.props, alias) || ["id", "index", "variant", "size", "state", "slots"].includes(alias) || loops.some(loop => loop.name === alias)) this.add("template_for", `${path}/for/as`, `loop variable "${alias}" clashes with a prop or another local`);
    else scope_loops = [...loops, {name: alias, record: null, scalar_type: "integer"}];
   } else if (!list || !list_type) this.add("template_for", `${path}/for/each`, `"${each}" is not a list prop`);
   else if (Object.hasOwn(this.props, alias) || ["id", "index", "variant", "size", "state", "slots"].includes(alias) || loops.some(loop => loop.name === alias)) this.add("template_for", `${path}/for/as`, `loop variable "${alias}" clashes with a prop or another local`);
   else {
    const record = list_type === "item" ? BUILTIN_ITEM_FIELDS : this.entry.types?.[list_type] ?? null;
    scope_loops = [...loops, {name: alias, record, scalar_type: record ? null : list_type}];
   }
  }
  if (typeof node.if === "string") this.check_condition(node.if, `${path}/if`, scope_loops);
  else if (node.if !== undefined) this.add("template_if", `${path}/if`, "`if` must be a condition string");

  const child_entry = this.child_entry(kind);
  if (child_entry) for (const [name, prop] of Object.entries(child_entry.props ?? {})) if (prop.required === true && node[name] === undefined) this.add("template_missing_prop", path, `${kind} requires "${name}"`);

  for (const [key, value] of Object.entries(node)) {
   if (TEMPLATE_KEYS.includes(key) || key === "style" || key === "id") continue;
   const field_path = `${path}/${key}`;
   const is_slot_array = key === "children" || Object.hasOwn(child_entry?.slots ?? {}, key);
   if (is_slot_array && Array.isArray(value)) { value.forEach((child, index) => this.walk_node(child, `${field_path}/${index}`, false, scope_loops)); continue; }
   if (key === "draw" && kind === "canvas") { this.walk_draw(value, field_path, scope_loops); continue; }
   if (key === "events") { this.walk_events(value, kind, child_entry, field_path, scope_loops); continue; }
   if (key === "on_change") { this.walk_triggers(value, field_path, scope_loops); continue; }
   if (key === "bindings") { this.walk_bindings(value, kind, child_entry, field_path, scope_loops); continue; }
   if (key === "visible_when" || key === "enabled_when") { this.check_value_refs(value, field_path, "expression", scope_loops); continue; }
   const mappable = child_entry ? child_entry.props?.[key]?.bindable === true : MAPPABLE_FIELDS.includes(key);
   this.check_value_refs(value, field_path, mappable ? "mappable" : "plain", scope_loops);
  }
 }

 private walk_triggers(value: unknown, path: string, loops: readonly LoopVar[]): void {
  if (!Array.isArray(value) || value.length > 32) { this.add("template_triggers", path, "on_change must contain at most 32 triggers"); return; }
  value.forEach((trigger, index) => {
   const pointer = `${path}/${index}`;
   if (!is_rec(trigger) || typeof trigger.id !== "string" || typeof trigger.watch !== "string" || !Array.isArray(trigger.then) || trigger.then.length > 16) { this.add("template_triggers", pointer, "trigger requires id, watch and at most 16 state actions"); return; }
   this.check_value_refs(trigger.id, `${pointer}/id`, "plain", loops);
   this.check_value_refs(trigger.watch, `${pointer}/watch`, "expression", loops);
   trigger.then.forEach((action, n) => {
    if (!is_rec(action) || action.kind !== "set_state") { this.add("template_triggers", `${pointer}/then/${n}`, "triggers only allow set_state"); return; }
    this.check_value_refs(action, `${pointer}/then/${n}`, "plain", loops, true);
   });
  });
 }

 private walk_events(value: unknown, kind: string, child: RegistryEntry | undefined, path: string, loops: readonly LoopVar[]): void {
  if (!is_rec(value)) { this.add("template_events", path, "`events` must be a mapping"); return; }
  const allowed = child ? Object.keys(child.events ?? {}) : PRIMITIVE_EVENTS[kind] ?? [];
  for (const [event, actions] of Object.entries(value)) {
   if (!allowed.includes(event)) this.add("template_event_name", `${path}/${event}`, `${kind} has no event "${event}" (available: ${allowed.join(", ") || "none"})`);
   if (!Array.isArray(actions)) { this.add("template_events", `${path}/${event}`, "an event must be a list of actions"); continue; }
   actions.forEach((action, index) => {
    const action_path = `${path}/${event}/${index}`;
    if (is_rec(action) && Object.hasOwn(action, "emit")) {
     if (Object.keys(action).some(key => key !== "emit" && key !== "if")) this.add("template_emit", action_path, "{emit: name} takes only an optional if condition besides the name");
     if (typeof action.if === "string") this.check_value_refs(action.if, `${action_path}/if`, "expression", loops);
     const name = String(action.emit);
     if (!Object.hasOwn(this.entry.events ?? {}, name)) this.add("event_unknown", action_path, `event "${name}" is not declared under events`);
     this.emitted.add(name);
     return;
    }
    this.check_value_refs(action, action_path, "plain", loops, true);
   });
  }
 }

 private walk_bindings(value: unknown, kind: string, child: RegistryEntry | undefined, path: string, loops: readonly LoopVar[]): void {
  if (!is_rec(value)) { this.add("template_bindings", path, "`bindings` must be a mapping"); return; }
  for (const [name, expression] of Object.entries(value)) {
   const ok = child ? (child.props?.[name]?.bindable === true || name === "visible" || name === "enabled") : MAPPABLE_FIELDS.includes(name) || kind === "list" && name === "items" || LAYOUT_BINDABLE.includes(name);
   if (!ok) this.add("template_binding_name", `${path}/${name}`, `${kind} cannot bind "${name}"`);
   this.check_value_refs(expression, `${path}/${name}`, "expression", loops);
  }
 }

 private walk_draw(value: unknown, path: string, loops: readonly LoopVar[]): void {
  if (!Array.isArray(value)) { this.add("template_draw", path, "`draw` must be a list"); return; }
  value.forEach((item, index) => this.walk_draw_item(item, `${path}/${index}`, loops));
 }

 private walk_draw_item(item: unknown, path: string, loops: readonly LoopVar[]): void {
  if (!is_rec(item)) { this.add("template_draw", path, "a draw item must be a mapping"); return; }
  if (typeof item.kind !== "string" || !DRAW_KINDS.includes(item.kind)) this.add("template_draw", `${path}/kind`, `unknown draw kind ${JSON.stringify(item.kind)}`);
  for (const [key, value] of Object.entries(item)) {
   const field_path = `${path}/${key}`;
   if (key === "when") { if (typeof value === "string") this.check_condition(value, field_path, loops); else this.add("template_if", field_path, "`when` must be a condition string"); continue; }
   if ((key === "items") && Array.isArray(value)) { value.forEach((child, index) => this.walk_draw_item(child, `${field_path}/${index}`, loops)); continue; }
   if (key === "if" || key === "var" || key === "count") { this.check_value_refs(value, field_path, "expression", loops); continue; }
   this.check_value_refs(value, field_path, "plain", loops);
  }
 }

 private check_condition(text: string, path: string, loops: readonly LoopVar[]): void {
  const parsed = parse_condition(text);
  for (const error of parsed.errors) this.add("template_if", path, error);
  for (const use of parsed.uses) {
   const result = this.check_ref(use.ref, path, "plain", loops, true);
   if (result?.bindable && use.mode === "value") this.add("template_if_bindable", path, `${use.ref.raw} is a bindable prop; conditions may only test it against unset (== unset / != unset)`);
  }
 }

 /** Scans every string inside `value` for placeholders and checks them in the given location. */
 private check_value_refs(value: unknown, path: string, location: Location, loops: readonly LoopVar[], action_context = false): void {
  if (typeof value === "string") {
   const is_expression = value.startsWith("=");
   const mode: Location = is_expression ? "expression" : location;
   if (value.includes("{{") || value.includes("}}")) {
    const scan = scan_placeholders(value);
    for (const error of scan.errors) this.add("template_placeholder", path, error);
    for (const ref of scan.refs) this.check_ref(ref, path, mode === "mappable" && !scan.whole ? "plain" : mode, loops);
    if (is_expression) for (const error of check_expression_shape(value)) this.add("template_expression", path, error);
   } else if (is_expression) for (const error of check_expression_shape(value)) this.add("template_expression", path, error);
   if (typeof value === "string" && value.startsWith("part:")) this.check_part_color(value, path);
   return;
  }
  if (Array.isArray(value)) { value.forEach((item, index) => this.check_value_refs(item, `${path}/${index}`, location, loops, action_context)); return; }
  if (is_rec(value)) {
   for (const [key, item] of Object.entries(value)) this.check_value_refs(item, `${path}/${key}`, action_context && key === "expr" ? "expression" : location, loops, action_context);
  }
 }

 private check_part_color(text: string, path: string): void {
  const match = /^part:([a-z][a-z0-9_]*)(?:\.([a-z_]+))?$/u.exec(text);
  if (!match) { this.add("part_color", path, `malformed part color "${text}" (expected part:<name> or part:<name>.<property>)`); return; }
  const name = match[1] ?? "";
  if (!this.parts_declared.has(name)) this.add("part_unknown", path, `part "${name}" is not declared under parts`);
  else this.used_parts.add(name);
  if (match[2] !== undefined && !PART_PROPERTIES.includes(match[2])) this.add("part_color", path, `"${match[2]}" is not a part property`);
 }

 /** Resolves a placeholder against props, locals, loops, slots and state; reports an issue when it cannot. */
 private check_ref(ref: PlaceholderRef, path: string, location: Location, loops: readonly LoopVar[], silent_bindable = false): Resolution | undefined {
  if (ref.expr !== undefined) return this.check_arithmetic(ref, path, loops);
  const resolution = this.resolve(ref, loops);
  if (!resolution.ok) { this.add("template_placeholder", path, `${ref.raw}: ${resolution.message ?? "unknown placeholder"}`); return undefined; }
  if (ref.filter === "auto") this.add("template_placeholder", path, `${ref.raw}: the auto filter is only valid in state keys`);
  if (resolution.bindable && location === "plain" && !silent_bindable) this.add("template_bindable", path, `${ref.raw} is a bindable prop; use it as the whole value of a bindable field (text, value, selected_key) or inside an "=" expression or bindings entry`);
  return resolution;
 }

 /** `{{= expr}}`: every name must resolve to a non-bindable value, every call must be a known function. */
 private check_arithmetic(ref: PlaceholderRef, path: string, loops: readonly LoopVar[]): Resolution | undefined {
  const expr = ref.expr ?? "";
  for (const call of expression_calls(expr)) if (!EXPRESSION_FUNCTIONS.includes(call)) this.add("template_placeholder", path, `${ref.raw}: unknown function "${call}" (allowed: ${EXPRESSION_FUNCTIONS.join(", ")})`);
  for (const name of expression_names(expr)) {
   const resolution = this.resolve({raw: ref.raw, path: name.split("."), start: ref.start, end: ref.end}, loops);
   if (!resolution.ok) this.add("template_placeholder", path, `${ref.raw}: ${resolution.message ?? "unknown name"}`);
   else if (resolution.bindable) this.add("template_bindable", path, `${ref.raw}: "${name}" is a bindable prop; decode-time arithmetic cannot read live values (use an "=" expression)`);
   else if (name === "state" || name.startsWith("state.")) this.add("template_placeholder", path, `${ref.raw}: state lookups cannot be used in decode-time arithmetic`);
  }
  return {ok: true, bindable: false};
 }

 private resolve(ref: PlaceholderRef, loops: readonly LoopVar[]): Resolution {
  const path = ref.path;
  const head = path[0] ?? "";
  const ok = (bindable = false): Resolution => ({ok: true, bindable});
  const bad = (message: string): Resolution => ({ok: false, message, bindable: false});
  const loop = loops.find(candidate => candidate.name === head);
  if (loop) {
   if (path.length === 1) return loop.scalar_type ? ok() : bad(`loop variable "${head}" is a record; use ${head}.<field>`);
   if (path.length === 2 && (path[1] === "index" || path[1] === "first" || path[1] === "last" || path[1] === "count") && !(loop.record && Object.hasOwn(loop.record, path[1] ?? ""))) return ok();
   if (path.length === 2 && loop.record && Object.hasOwn(loop.record, path[1] ?? "")) return ok();
   return bad(`"${path.slice(1).join(".")}" is not a field of the loop variable "${head}"`);
  }
  if (head === "id" && path.length === 1) return ok();
  if (head === "state") {
   const name = path[1] ?? "";
   if (!Object.hasOwn(this.entry.state ?? {}, name)) return bad(`state "${name}" is not declared`);
   if (path.length === 2) return ok();
   if (path.length === 3 && (path[2] === "key" || path[2] === "scope")) return ok();
   return bad("use {{state.<name>}}, {{state.<name>.key}} or {{state.<name>.scope}}");
  }
  if (head === "slots") {
   if (path.length === 3 && path[2] === "count" && Object.hasOwn(this.entry.slots ?? {}, path[1] ?? "")) return ok();
   return bad("use {{slots.<name>.count}} with a declared slot");
  }
  if (path.length === 1) {
   if (head === "variant") return this.entry.variants ? ok() : bad("this component declares no variants");
   if (head === "size") return this.entry.sizes ? ok() : bad("this component declares no sizes");
   if (head === "density" || head === "color") return (this.entry.common ?? []).includes(head) ? ok() : bad(`"${head}" is not enabled in common`);
   const prop = this.props[head];
   if (prop) return ok(prop.bindable === true);
   if (this.derived_fields.has(head)) return ok();
   return bad(`unknown name "${head}" (props: ${Object.keys(this.props).join(", ") || "none"})`);
  }
  const prop = this.props[head];
  if (prop?.type === "object" && path.length === 2 && Object.hasOwn(prop.fields ?? {}, path[1] ?? "")) return ok();
  return bad(`"${path.join(".")}" is not a known path`);
 }
}

/** Worst-case node count and nesting depth of a template (slot content excluded). */
export function count_nodes(node: unknown, entry: RegistryEntry, all: ReadonlyMap<string, RegistryEntry>, stack: readonly string[]): {nodes: number; depth: number; cycle?: string} {
 if (!is_rec(node) || node.slot !== undefined || typeof node.kind !== "string") return {nodes: 0, depth: 1};
 let nodes = 1;
 let depth = 1;
 let cycle: string | undefined;
 const kind = node.kind;
 const child = all.get(kind);
 if (child) {
  if (stack.includes(kind)) return {nodes: 1, depth: 1, cycle: [...stack, kind].join(" -> ")};
  const inner = count_nodes(child.expand, child, all, [...stack, kind]);
  nodes = inner.nodes;
  depth = inner.depth + 1;
  cycle = inner.cycle;
 }
 const members = Array.isArray(node.children) ? node.children : [];
 const extra_slots = child ? Object.keys(child.slots ?? {}).map(name => node[name]).filter(Array.isArray) : [];
 for (const list of [members, ...extra_slots]) for (const member of list) {
  const inner = count_nodes(member, entry, all, stack);
  nodes += inner.nodes;
  depth = Math.max(depth, inner.depth);
  cycle ??= inner.cycle;
 }
 if (is_rec(node.for)) {
  const list = entry.props?.[String(node.for.each)];
  const count = node.for.count;
  const count_prop = typeof count === "string" ? entry.props?.[/^\{\{([a-z][a-z0-9_]*)\}\}$/u.exec(count)?.[1] ?? ""]?.max : undefined;
  const factor = typeof count === "number" ? count : count !== undefined ? (typeof node.for.max === "number" ? node.for.max : count_prop ?? 256) : list?.max_items ?? 1;
  // The repeated node itself and everything below it is multiplied by the list bound.
  nodes *= factor;
 }
 return cycle ? {nodes, depth, cycle} : {nodes, depth};
}

/** Result of validating a set of entries together. */
export interface ValidationResult {readonly issues: readonly Issue[]; readonly valid_entries: ReadonlyMap<string, RegistryEntry>}

/** Validates all entries: schema, uniqueness, then the per-entry semantic checks. */
export function validate_entries(sourced: readonly SourcedEntry[], context: ValidationContext): ValidationResult {
 const issues: Issue[] = [];
 const valid = new Map<string, RegistryEntry>();
 const sources = new Map<string, string>();
 for (const {entry, source} of sourced) {
  const kind = typeof (entry as {kind?: unknown}).kind === "string" ? entry.kind : "?";
  const schema_issues = validate_schema(context.entry_schema, entry);
  for (const issue of schema_issues) issues.push({code: "schema", kind, path: issue.path || "/", message: issue.message, source});
  if (kind === "?") continue;
  const earlier = sources.get(kind);
  if (earlier !== undefined) { issues.push({code: "duplicate_kind", kind, path: "/kind", message: `kind "${kind}" is already defined in ${earlier}`, source}); continue; }
  sources.set(kind, source);
  if (PRIMITIVE_KINDS.includes(kind)) { issues.push({code: "primitive_kind", kind, path: "/kind", message: `"${kind}" is a primitive and cannot be a library kind`, source}); continue; }
  if (schema_issues.length === 0) valid.set(kind, entry);
 }
 for (const {entry, source} of sourced) {
  if (valid.get(entry.kind) !== entry) continue;
  const checker = new EntryChecker(entry, source, valid, context);
  checker.run();
  issues.push(...checker.issues);
 }
 return {issues, valid_entries: valid};
}
