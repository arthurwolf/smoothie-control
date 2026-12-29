// External
import type {
    Bytes, ButtonTransition, ComponentOrigin, ComponentRegistry, JsonValue, NodeDefinition, FavoriteConfiguration, GestureAction, GestureBindings, GestureConfiguration, Limits, RecognizedPress, Rect, RoundLayout, Viewport,
    Result, ScError, ScreenCustomization, ThemePartStyle, ScreenCustomizationResult, ScreenDefinition, ThemeTokens,
} from "@smoothie-control/contracts";
// Ours
import { invoke_engine } from "./engine_module.ts";
import { registry_argument } from "./registry_argument.ts";
import { screen_source } from "./screen_operations.ts";

/** Value of a handler that cannot fail for well-formed arguments; a failure is a wrapper bug. */
function required<T>(operation: string, result: Result<T>): T {
    if (!result.ok) throw new Error(`Engine ${operation} failed: ${result.error.message}`);
    return result.value;
}

/** Decode one theme YAML document. */
/** A translation catalogue as `RuntimeConfig.locale` takes it. */
export function decode_locale(bytes: Bytes, limits: Limits, path = ""): Result<{ direction: "ltr" | "rtl"; strings: Record<string, string> }> {
    return invoke_engine("decode_locale", { bytes, limits, path });
}

export function decode_theme(bytes: Bytes, limits: Limits, path = ""): Result<ThemeTokens> {
    return invoke_engine("decode_theme", { bytes, limits, path });
}

/** Resolve base, package theme, parents and user override into one token set, with non-fatal diagnostics. */
export function resolve_theme(args: {
    base: ThemeTokens;
    package_theme?: ThemeTokens;
    user_override?: Partial<ThemeTokens>;
    parents?: ReadonlyMap<string, ThemeTokens>;
    limits: Limits;
}): { tokens: ThemeTokens; diagnostics: readonly ScError[] } {
    const resolved = invoke_engine<Result<{ tokens: ThemeTokens; diagnostics: readonly ScError[] }>>("resolve_theme", {
        ...args,
        parents: args.parents ? Object.fromEntries(args.parents) : undefined,
    });
    return resolved.ok ? resolved.value : { tokens: args.base, diagnostics: [resolved.error] };
}

/** Apply one remembered customization to the current screen YAML, preserving the rest of the text. */
export function customize_screen_yaml(args: {
    base: Bytes;
    current: Bytes;
    customization: ScreenCustomization;
    limits: Limits;
    registry?: ComponentRegistry;
}): Result<ScreenCustomizationResult> {
    return invoke_engine("customize_screen_yaml", { ...args, registry: registry_argument(args.registry) });
}

/** Identity shared with the native resolver for one effective screen argument tuple. */
export interface ScreenParameterIdentity {
    readonly canonical_tuple: string;
    readonly tuple_sha256: string;
    readonly schema_sha256: string;
}

/** Decode the base source and derive the override identity with the same defaults as navigation. */
export function identify_screen_parameters(args: {
    source: Bytes;
    path: string;
    arguments: Readonly<Record<string, string>>;
    limits: Limits;
    registry?: ComponentRegistry;
}): Result<ScreenParameterIdentity> {
    return invoke_engine("identify_screen_parameters", { ...args, registry: registry_argument(args.registry) });
}

/** Compiles candidate bytes against captured dependencies without writing to host storage. */
export function compile_screen_edit_preview(args: {
    path: string;
    original: Bytes;
    candidate: Bytes;
    dependencies: Readonly<Record<string, Bytes>>;
    viewport: Viewport;
    limits: Limits;
    registry: ComponentRegistry;
    registry_sha256: Bytes;
}): Result<Bytes> {
    return invoke_engine("compile_screen_edit_preview", { ...args, registry: registry_argument(args.registry) });
}

/** SD path of the shared interface selector screen. */
export const INTERFACE_SELECTOR_PATH: string = required("interface_selector_path", invoke_engine<Result<string>>("interface_selector_path", {}));

/**
 * True when `screen` offers a button to `target`. The engine re-decodes the screen from the source this wrapper
 * recorded when it decoded it; a definition this wrapper did not decode is not a valid settings screen.
 */
export function valid_interface_settings(screen: ScreenDefinition, target: string = INTERFACE_SELECTOR_PATH): boolean {
    const source = screen_source(screen);
    if (!source) return false;
    return required("valid_interface_settings", invoke_engine<Result<boolean>>("valid_interface_settings", { ...source, target }));
}

/** Defaults deliberately keep both chronological Back and hierarchical Parent. */
export function default_gesture_bindings(has_back: boolean): GestureBindings {
    return required("default_gesture_bindings", invoke_engine<Result<GestureBindings>>("default_gesture_bindings", { has_back }));
}

/** Merge each role separately so one override does not erase the other default gestures. */
export function effective_gesture_bindings(configuration: GestureConfiguration, has_back: boolean): GestureBindings {
    const merged = invoke_engine<Result<GestureBindings>>("effective_gesture_bindings", { configuration, has_back });
    return merged.ok ? merged.value : default_gesture_bindings(has_back);
}

export function validate_gesture_configuration(value: unknown): value is GestureConfiguration {
    return required("validate_gesture_configuration", invoke_engine<Result<boolean>>("validate_gesture_configuration", { value }));
}

export function validate_gesture_action(value: unknown): value is GestureAction {
    return required("validate_gesture_action", invoke_engine<Result<boolean>>("validate_gesture_action", { value }));
}

export function validate_favorite_configuration(value: unknown): value is FavoriteConfiguration {
    return required("validate_favorite_configuration", invoke_engine<Result<boolean>>("validate_favorite_configuration", { value }));
}

/** Stable action identifiers and display titles; it describes commands and never executes them. */
export const GESTURE_ACTION_CATALOGUE: readonly { readonly id: GestureAction["kind"]; readonly label: string }[] = required(
    "gesture_action_catalogue",
    invoke_engine<Result<readonly { key: GestureAction["kind"]; text: string }[]>>("gesture_action_catalogue", {}),
).map(row => ({ id: row.key, label: row.text }));

export function gesture_action_label(action: GestureAction): string {
    return required("gesture_action_label", invoke_engine<Result<string>>("gesture_action_label", { action }));
}

interface PressTiming {
    readonly long_ms: number;
    readonly gap_ms: number;
}

/** Frees the engine recognizer of a wrapper dropped without dispose(). */
const recognizer_release = new FinalizationRegistry<number>(handle => {
    invoke_engine("press_dispose", { handle });
});

/** Single, long, double and triple press recognition: the firmware's recognizer, addressed by a handle. */
export class PressRecognizer {
    readonly #handle: number;
    constructor(timing: PressTiming = { long_ms: 650, gap_ms: 300 }) {
        const created = invoke_engine<Result<number>>("press_create", { timing: { long_ms: timing.long_ms, gap_ms: timing.gap_ms } });
        if (!created.ok) throw new RangeError("Invalid press recognition timing");
        this.#handle = created.value;
        recognizer_release.register(this, this.#handle, this);
    }
    /** Cancel on navigation, blur, disconnect, scheme change and disposal. */
    cancel(): void {
        invoke_engine("press_cancel", { handle: this.#handle });
    }
    tick(timestamp: number): RecognizedPress[] {
        return required("press_tick", invoke_engine<Result<RecognizedPress[]>>("press_tick", { handle: this.#handle, timestamp }));
    }
    feed(edge: ButtonTransition): RecognizedPress[] {
        return required("press_feed", invoke_engine<Result<RecognizedPress[]>>("press_feed", { handle: this.#handle, edge }));
    }
    deadline(): number | undefined {
        return required("press_deadline", invoke_engine<Result<number | null>>("press_deadline", { handle: this.#handle })) ?? undefined;
    }
    /** Releases the engine recognizer now instead of at garbage collection. */
    dispose(): void {
        recognizer_release.unregister(this);
        invoke_engine("press_dispose", { handle: this.#handle });
    }
}

export interface RoundGeometry {
    readonly cx: number;
    readonly cy: number;
    readonly radius: number;
    readonly floats: readonly Rect[];
}

/** Round viewports without an explicit `round_layout` use exact chords. */
export const DEFAULT_ROUND_LAYOUT: RoundLayout = { kind: "chord" };
export const effective_round_layout = (viewport: Pick<Viewport, "round_layout">): RoundLayout => viewport.round_layout ?? DEFAULT_ROUND_LAYOUT;

/** The circle of a round viewport and, for the fractal layout, the corner floats rows flow around (engine geometry). */
export function round_geometry(viewport: Pick<Viewport, "width" | "height" | "safe_insets">, layout: RoundLayout): RoundGeometry {
    const geometry = invoke_engine<Result<RoundGeometry>>("round_geometry", {
        viewport: { width: viewport.width, height: viewport.height, safe_insets: viewport.safe_insets, shape: "round", round_layout: layout },
    });
    return required("round_geometry", geometry);
}

/** Host state a variant's `when` condition may read; absent roots are unknown, so such variants are skipped. */
export interface VariantSnapshot {
    readonly screen?: Readonly<Record<string, JsonValue>>;
    readonly session?: Readonly<Record<string, JsonValue>>;
    readonly machine?: JsonValue;
    readonly capabilities?: Readonly<Record<string, boolean>>;
    readonly parameters?: Readonly<Record<string, string>>;
}

/**
 * The root the engine lays out for `screen` on `viewport`: the base root or the winning variant's root (greater
 * priority, then first declaration). `screen` must come from decode_screen or decode_screen_value of this package.
 */
export function select_root(screen: ScreenDefinition, viewport: Viewport, snapshot?: VariantSnapshot, limits?: Limits): NodeDefinition {
    const source = screen_source(screen);
    if (!source) throw new Error("select_root needs a definition decoded by @smoothie-control/core");
    // Variant conditions evaluate under `limits` when given; the screen is re-decoded with its original limits.
    const selected = required("select_screen_variant", invoke_engine<Result<number | NodeDefinition>>("select_screen_variant", { ...source, viewport, snapshot, ...(limits ? { evaluation_limits: limits } : {}) }));
    if (typeof selected !== "number") return selected;
    return selected === 0 ? screen.root : screen.variants![selected - 1]!.root;
}

/** A theme colour token (with the engine's derived fallbacks) to its colour text, or undefined when unresolved. */
export function theme_color(theme: ThemeTokens, name: string): string | undefined {
    return required("theme_color", invoke_engine<Result<string | null>>("theme_color", { theme, name })) ?? undefined;
}

/** Token or literal to the colour renderers receive; unknown spellings pass through unchanged. */
export function resolve_color(theme: ThemeTokens, text: string): string {
    return theme_color(theme, text) ?? text;
}

/** Colour fields of a component part as the engine styles it: registry default < theme part < theme variant. */
export function part_style(origin: ComponentOrigin, theme: ThemeTokens): Pick<ThemePartStyle, "background" | "foreground" | "border_color" | "text_role" | "opacity"> {
    return required("part_style", invoke_engine<Result<Pick<ThemePartStyle, "background" | "foreground" | "border_color" | "text_role" | "opacity">>>("part_style", { theme, origin }));
}

/** Send a value snapshot to the panel editor. Calls never retain a live editor handle. */
export function entry_operation<T>(args: Readonly<Record<string, string | boolean | number>>): T {
    return required<T>('entry', invoke_engine<Result<T>>('entry', args));
}
