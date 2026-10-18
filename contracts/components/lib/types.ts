/** Shared types of the component registry tooling. See contracts/components/README.md for the format. */

export type JsonScalar = string | number | boolean;
export type JsonValue = null | JsonScalar | readonly JsonValue[] | {readonly [key: string]: JsonValue};
export type JsonObject = {readonly [key: string]: JsonValue};

export const CATEGORIES = ["layout", "display", "input", "navigation", "feedback", "data", "machine"] as const;
export type Category = (typeof CATEGORIES)[number];

/** Human titles of the categories, in gallery order. */
export const CATEGORY_TITLES: Readonly<Record<Category, string>> = Object.freeze({
 layout: "Layout and structure", display: "Display", input: "Input", navigation: "Navigation", feedback: "Feedback", data: "Data", machine: "Machine",
});

export interface ValueTableEntry {readonly doc: string; readonly [field: string]: JsonScalar}
export type ValueTable = Readonly<Record<string, ValueTableEntry>>;

export interface RegistryProp {
 readonly type: string;
 readonly doc: string;
 readonly default?: JsonValue;
 readonly required?: boolean;
 readonly bindable?: boolean;
 readonly values?: readonly string[] | ValueTable;
 readonly min?: number;
 readonly max?: number;
 readonly step?: number;
 readonly unit?: string;
 readonly max_length?: number;
 readonly max_items?: number;
 readonly fields?: Readonly<Record<string, RegistryProp>>;
}

export interface PartStyle {
 readonly background?: string; readonly foreground?: string; readonly border_color?: string;
 readonly border_width?: number | string; readonly radius?: number | string; readonly text_role?: string; readonly opacity?: number | string;
}
export interface RegistryPart {readonly doc: string; readonly defaults?: PartStyle; readonly variants?: Readonly<Record<string, PartStyle>>}
export interface RegistrySlot {readonly doc: string; readonly max_items?: number}
export interface RegistryEvent {readonly doc: string}
export interface RegistryState {readonly scope: "screen" | "session"; readonly key?: string; readonly default?: JsonValue; readonly per_item?: boolean; readonly doc: string}
export interface RegistryA11y {readonly role?: string; readonly label_required?: boolean; readonly label_from?: string; readonly keyboard?: string}
export interface RegistryPanels {readonly round?: string; readonly small?: string}
export interface RegistryExample {readonly caption: string; readonly minimal: JsonObject; readonly complete: JsonObject}
export interface RegistrySection {readonly default: string; readonly values: ValueTable}

/** One registry entry as authored (after YAML parsing). */
export interface RegistryEntry {
 readonly kind: string;
 readonly title: string;
 readonly category: Category;
 readonly summary: string;
 readonly description: string;
 readonly keywords?: readonly string[];
 readonly props?: Readonly<Record<string, RegistryProp>>;
 readonly types?: Readonly<Record<string, Readonly<Record<string, RegistryProp>>>>;
 readonly slots?: Readonly<Record<string, RegistrySlot>>;
 readonly common?: readonly string[];
 readonly variants?: RegistrySection;
 readonly sizes?: RegistrySection;
 readonly parts?: Readonly<Record<string, RegistryPart>>;
 readonly events?: Readonly<Record<string, RegistryEvent>>;
 readonly state?: Readonly<Record<string, RegistryState>>;
 readonly a11y?: RegistryA11y;
 readonly panels?: RegistryPanels;
 readonly actuates?: boolean;
 readonly safety?: string;
 readonly expand: JsonObject;
 readonly example: RegistryExample;
}

/** A registry entry together with the file it came from (diagnostics only; never emitted). */
export interface SourcedEntry {readonly entry: RegistryEntry; readonly source: string}

/** One problem found while loading or checking the registry. */
export interface Issue {readonly code: string; readonly kind: string; readonly path: string; readonly message: string; readonly source?: string}

/** Result of the canonical build: the full bundle and its hash. */
export interface RegistryBundle {
 readonly schema_version: "0.1";
 readonly components: Readonly<Record<string, RegistryEntry>>;
 readonly kinds: readonly string[];
 readonly sha256: string;
}

/** The 12 hand-written primitives plus the planned `svg`; library kinds may never reuse these names. */
export const PRIMITIVE_KINDS: readonly string[] = Object.freeze([
 "container", "text", "image", "icon", "button", "value", "progress", "toggle", "number_input", "text_input", "list", "canvas", "svg",
]);

/** Common node fields every library component accepts unless it narrows them. */
export const BASE_COMMON_FIELDS: readonly string[] = Object.freeze(["id", "layout", "style", "a11y", "visible_when", "enabled_when", "bindings", "events", "on_change", "extensions"]);
/** Optional common node fields a component can opt into. */
export const OPTIONAL_COMMON_FIELDS: readonly string[] = Object.freeze(["variant", "size", "density", "color"]);
/** Fields of a primitive node that accept a binding (the names allowed in a `bindings` map). */
export const MAPPABLE_FIELDS: readonly string[] = Object.freeze(["text", "value", "visible", "enabled", "selected_key"]);
/** Theme-controllable style properties of a part. */
export const PART_PROPERTIES: readonly string[] = Object.freeze(["background", "foreground", "border_color", "border_width", "radius", "text_role", "opacity"]);
