// External
import type { Bytes, ContentPath, InterfaceMetadata, JsonValue, Limits, PackageMetadata, Result } from "@smoothie-control/contracts";
// Ours
import { invoke_engine } from "./engine_module.ts";

/** Content-path grammar of the engine (contract-v0.1): UTF-8, separators, control characters, dot segments. */
export function normalize_content_path(path: string): Result<ContentPath> {
    return invoke_engine("normalize_content_path", { path });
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
