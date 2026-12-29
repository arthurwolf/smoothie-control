// External
import type { Bytes, ContentPath, InterfaceMetadata, JsonValue, Limits, PackageMetadata, Result } from "@smoothie-control/contracts";
// Ours
import { invoke_engine } from "./engine_module.ts";

// Only successful engine decisions on short paths. These strings are
// independent of interface contents, themes, viewport and user settings.
const validated_paths = new Map<string, ContentPath>();
const MAX_CACHED_PATHS = 512;

/** Content-path grammar of the engine (contract-v0.1): UTF-8, separators, control characters, dot segments. */
export function normalize_content_path(path: string): Result<ContentPath> {
    const cached = validated_paths.get(path);
    if (cached !== undefined) return { ok: true, value: cached };
    const result = invoke_engine<Result<ContentPath>>("normalize_content_path", { path });
    if (result.ok && path.length <= 256) {
        if (validated_paths.size >= MAX_CACHED_PATHS) validated_paths.delete(validated_paths.keys().next().value!);
        validated_paths.set(path, result.value);
    }
    return result;
}

/** Parse restricted YAML (the authoring subset) into inert JSON without decoding a screen. */
export function read_restricted_yaml(bytes: Bytes, limits: Limits, path = ""): Result<JsonValue> {
    return invoke_engine("read_restricted_yaml", { bytes, limits, path });
}

/** package.yaml as plain metadata (no inventory); a legacy `files` list is ignored with one warning. */
export function decode_package_metadata(bytes: Bytes, limits: Limits): Result<PackageMetadata> {
    return invoke_engine("decode_package_metadata", { bytes, limits });
}

/** Decode bounded, inert SD installation metadata; package.yaml (decode_package_metadata) owns the home path. */
export function decode_interface_metadata(bytes: Bytes, folder: string, limits: Limits): Result<InterfaceMetadata> {
    return invoke_engine("decode_interface_metadata", { bytes, folder, limits });
}
