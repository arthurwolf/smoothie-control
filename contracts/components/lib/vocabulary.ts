/**
 * Closed vocabularies the registry checks authored values against. Extend these (additively) when the
 * theme schema or the primitive set grows; the registry never invents tokens of its own.
 */

/** Theme color tokens: shipped today plus the additive ones planned by spec section 6. */
export const COLOR_TOKENS: readonly string[] = Object.freeze([
 "background", "surface", "foreground", "accent", "error", "disabled", "border", "success", "warning", "focus", "raised", "muted", "on_accent", "diagram", "danger_surface",
 "surface_variant", "outline", "info", "heat_cold", "heat_hot", "grid", "axis_x", "axis_y", "axis_z", "axis_e", "overlay", "scrim", "transparent",
]);
/** Theme text roles shipped by all four themes. */
export const TEXT_ROLES: readonly string[] = Object.freeze([
 "body", "title", "label", "mono", "metric", "section", "caption", "compact_title", "button", "tiny_title", "tiny_button", "micro",
]);
export const RADII_TOKENS: readonly string[] = Object.freeze(["none", "control", "panel"]);
export const BORDER_TOKENS: readonly string[] = Object.freeze(["thin", "strong"]);

/** Events a primitive can dispatch. `press drag release adjust` are the planned canvas events (spec section 4). */
export const PRIMITIVE_EVENTS: Readonly<Record<string, readonly string[]>> = Object.freeze({
 container: [], text: [], image: [], icon: [], value: [], progress: [], svg: [],
 button: ["activate"], toggle: ["activate", "change"], number_input: ["change", "submit", "cancel"], text_input: ["change", "submit", "cancel"],
 list: ["activate", "change"], canvas: ["activate", "press", "drag", "release", "adjust"],
});

/**
 * Node fields that the planned core extensions add to primitives before screen.schema.json lists them
 * (spec sections 3 and 4). Removing an entry here is correct once the schema carries the field.
 */
export const PLANNED_PRIMITIVE_FIELDS: Readonly<Record<string, readonly string[]>> = Object.freeze({
 canvas: ["view_box", "fit"],
 svg: ["markup", "fit", "label"],
});
/** Draw items of the extended canvas vocabulary (spec section 3). */
export const DRAW_KINDS: readonly string[] = Object.freeze([
 "rect", "rounded_rect", "line", "polyline", "circle", "arc", "text", "image",
 "ellipse", "polygon", "path", "group", "repeat", "triangle", "gradient_rect", "ring",
]);

/** Largest number of nodes one component may expand to (spec section 5, `max_expanded_nodes`). */
export const MAX_EXPANDED_NODES = 512;
/** Deepest library-in-library nesting (spec section 5). */
export const MAX_EXPANSION_DEPTH = 4;
/** Largest registry chunk accepted by the C++ bundle (characters). */
export const MAX_NATIVE_CHUNK_CHARS = 60000;
