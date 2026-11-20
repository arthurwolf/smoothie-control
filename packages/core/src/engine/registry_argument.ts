// External
import { type ComponentRegistry, type JsonValue, type Result } from "@smoothie-control/contracts";
// Ours
import { invoke_engine } from "./engine_module.ts";

/** Engine-side id of each custom registry, registered once so decodes and runtimes share one C++ copy. */
const registry_ids = new WeakMap<ComponentRegistry, number>();
/** Frees the engine copy once the registry object is garbage-collected; runtimes still using it keep their reference. */
const registry_release = new FinalizationRegistry<number>(id => {
    invoke_engine("release_registry", { id });
});

/**
 * Non-empty registries travel as the id of their registered engine copy. The Wasm build does not embed the
 * component library (it would duplicate about 870 KB already shipped by @smoothie-control/contracts), so the
 * built-in COMPONENT_REGISTRY is registered on first use like any other registry.
 */
export function registry_argument(registry: ComponentRegistry | undefined): JsonValue | undefined {
    if (registry === undefined || Object.keys(registry.components).length === 0) return undefined;
    const known = registry_ids.get(registry);
    if (known !== undefined) return known;
    const registered = invoke_engine<Result<number>>("register_registry", { components: registry.components });
    // An unregistrable registry still travels whole, so the engine reports the problem where it is used.
    if (!registered.ok) return registry.components as unknown as JsonValue;
    registry_ids.set(registry, registered.value);
    registry_release.register(registry, registered.value);
    return registered.value;
}
