import type { JsonValue } from "./common.ts";
import type { ThemePartStyle } from "./content.ts";
/**
 * Runtime projection of the component registry (contracts/components/README.md). Prose fields (`doc`, descriptions,
 * examples, panels, safety text, keywords) are optional here: the generated runtime bundle drops them, a full
 * registry entry may keep them, and the core ignores them either way.
 */
export type PropType = "number"|"integer"|"boolean"|"string"|"text"|"enum"|"color"|"length"|"state_key"|"asset"|"icon"|"expression"|"action"|"actions"|"object"|"any"|`list<${string}>`;
export type ValueTableEntry = Readonly<Record<string, string|number|boolean>>;
export interface PropDefinition {
 readonly type: PropType | string;
 readonly doc?: string;
 readonly default?: JsonValue;
 readonly required?: boolean;
 readonly bindable?: boolean;
 /** enum members: names, or a table name -> fields (fields become {{<prop>_<field>}} template locals). */
 readonly values?: readonly string[] | Readonly<Record<string, ValueTableEntry>>;
 readonly min?: number; readonly max?: number; readonly step?: number; readonly unit?: string;
 readonly max_length?: number; readonly max_items?: number;
 readonly fields?: Readonly<Record<string, PropDefinition>>;
}
export interface PartDefinition { readonly doc?: string; readonly defaults?: Omit<ThemePartStyle,"variants">; readonly variants?: Readonly<Record<string, Omit<ThemePartStyle,"variants">>> }
export interface SlotDefinition { readonly doc?: string; readonly max_items?: number }
export interface StateDefinition { readonly scope: "screen"|"session"; readonly key?: string; readonly default?: JsonValue; readonly doc?: string;
 /** Wave 6: inside a `for` loop the key gets one entry per loop position (`<key>.<i>`). */
 readonly per_item?: boolean }
export interface ValueSection { readonly default: string; readonly values: Readonly<Record<string, ValueTableEntry>> }
/** A template node: a primitive (or library) node with `{{placeholders}}` plus the expander-only fields. */
export type TemplateNode = { readonly kind: string; readonly part?: string; readonly if?: string; readonly for?: { readonly each?: string; readonly count?: JsonValue; readonly max?: number; readonly as: string }; readonly slot?: string; readonly [field: string]: JsonValue | undefined };
export interface ComponentDefinition {
 readonly kind: string;
 readonly title?: string;
 readonly category?: string;
 readonly props?: Readonly<Record<string, PropDefinition>>;
 readonly types?: Readonly<Record<string, Readonly<Record<string, PropDefinition>>>>;
 readonly slots?: Readonly<Record<string, SlotDefinition>>;
 /** Common node fields accepted; omitted = id layout style a11y visible_when enabled_when bindings events extensions. */
 readonly common?: readonly string[];
 readonly variants?: ValueSection;
 readonly sizes?: ValueSection;
 readonly parts?: Readonly<Record<string, PartDefinition>>;
 readonly events?: Readonly<Record<string, { readonly doc?: string }>>;
 readonly state?: Readonly<Record<string, StateDefinition>>;
 readonly a11y?: { readonly role?: string; readonly label_required?: boolean; readonly label_from?: string; readonly keyboard?: string };
 readonly actuates?: boolean;
 readonly expand: TemplateNode;
}
/** Injected registry: kind -> definition. The empty registry is valid and means "no library kinds". */
export interface ComponentRegistry { readonly schema_version?: "0.1"; readonly components: Readonly<Record<string, ComponentDefinition>>; readonly kinds?: readonly string[]; readonly sha256?: string }
export const EMPTY_REGISTRY: ComponentRegistry = Object.freeze({schema_version: "0.1" as const, components: Object.freeze({})});
