// External
import { type Bytes, type ComponentRegistry, type JsonValue, type Limits, type Result, type ScreenDefinition } from "@smoothie-control/contracts";
// Ours
import { invoke_engine } from "./engine_module.ts";
import { registry_argument } from "./registry_argument.ts";

/** Screen decoding options; `registry` supplies the library component kinds the screen may use. */
export interface DecodeOptions {
    readonly registry?: ComponentRegistry;
}

/**
 * What every decoded definition was decoded from. A decoded definition is normalized (expanded components, normalized
 * actions) and cannot be decoded again, so later engine calls about it (plugin scenes, interface-settings checks) send
 * its source and the engine decodes it once more with the same rules.
 */
export type ScreenSource = ({ readonly value: JsonValue } | { readonly bytes: Bytes; readonly path: string }) & {
    /** Limits and registry argument of the original decode, so a re-decode applies the same rules. */
    readonly limits: Limits;
    readonly registry?: JsonValue;
};
const screen_sources = new WeakMap<ScreenDefinition, ScreenSource>();

/** The source a definition was decoded from, when this wrapper decoded it. */
export function screen_source(definition: ScreenDefinition): ScreenSource | undefined {
    return screen_sources.get(definition);
}

function remember(decoded: Result<ScreenDefinition>, source: ScreenSource): Result<ScreenDefinition> {
    if (decoded.ok) screen_sources.set(decoded.value, source);
    return decoded;
}

/** Decode one screen YAML document into its validated, normalized definition with source locations. */
export function decode_screen(bytes: Bytes, limits: Limits, path = "", options: DecodeOptions = {}): Result<ScreenDefinition> {
    const registry = registry_argument(options.registry);
    return remember(invoke_engine("decode_screen", { bytes, limits, path, registry }), { bytes, path, limits, ...(registry === undefined ? {} : { registry }) });
}

/** Validate an already-parsed screen value (plugin scenes, programmatic screens) through the same pipeline. */
export function decode_screen_value(value: JsonValue, limits: Limits, _path = "", options: DecodeOptions = {}): Result<ScreenDefinition> {
    const registry = registry_argument(options.registry);
    return remember(invoke_engine("decode_screen_value", { value, limits, registry }), { value, limits, ...(registry === undefined ? {} : { registry }) });
}
