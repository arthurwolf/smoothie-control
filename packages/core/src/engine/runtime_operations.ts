// External
import { failure, type Bytes, type CoreEffect, type CoreEvent, type JsonValue, type MachineSnapshot, type RenderFrame, type Result, type Runtime, type RuntimeConfig, type RuntimeSnapshot, type ThemeTokens } from "@smoothie-control/contracts";
// Ours
import { invoke_engine, release_measurement_port, with_measurement_port } from "./engine_module.ts";
import { registry_argument } from "./registry_argument.ts";
import { screen_source } from "./screen_operations.ts";

/** Disposes the C++ runtime of a wrapper that was dropped without dispose(), so its engine memory is reclaimed. */
const runtime_release = new FinalizationRegistry<number>(handle => {
    try { invoke_engine("runtime_dispose", { handle }); }
    finally { release_measurement_port(handle); }
});

/** A C++ runtime living in the engine module, addressed by its handle. */
class EngineRuntime implements Runtime {
    #disposed = false;
    #final_snapshot: RuntimeSnapshot | undefined;
    #snapshot: RuntimeSnapshot | undefined;
    /** The engine leaves `theme_tokens` out of render frames to keep the wire small; the wrapper reattaches the tokens it last gave the runtime. */
    #theme: ThemeTokens;
    constructor(private readonly handle: number, theme: ThemeTokens) {
        this.#theme = theme;
        runtime_release.register(this, handle, this);
    }

    dispatch(event: CoreEvent): Result<readonly CoreEffect[]> {
        if (this.#disposed) return failure("disposed", "Runtime disposed");
        const wire_event = event.kind === "plugin_scene" ? { ...event, screen_source: screen_source(event.screen) } : event;
        this.#snapshot = undefined;
        const result = invoke_engine<Result<readonly CoreEffect[]>>("runtime_dispatch", { handle: this.handle, event: wire_event });
        if (!result.ok) return result;
        if (event.kind === "theme_changed") this.#theme = event.tokens;
        // This decoded reply is private until it is returned. Keep the engine's
        // array and attach the omitted theme directly on the freshly parsed frame.
        for (const effect of result.value) {
            if (effect.kind === "render" && effect.frame.theme_tokens === undefined) {
                Object.assign(effect.frame, { theme_tokens: this.#theme });
            }
        }
        return result;
    }

    /** The engine advances only on dispatch. Keep a private flat snapshot
     * until then, and never cache a live error with nested diagnostic data. */
    get_snapshot(): RuntimeSnapshot {
        if (this.#final_snapshot) {
            return this.#final_snapshot.last_error ? structuredClone(this.#final_snapshot) : { ...this.#final_snapshot };
        }
        if (this.#snapshot) return { ...this.#snapshot };
        const snapshot = invoke_engine<Result<RuntimeSnapshot>>("runtime_snapshot", { handle: this.handle });
        if (!snapshot.ok) throw new Error(`Engine runtime snapshot failed: ${snapshot.error.message}`);
        if (snapshot.value.last_error) return snapshot.value;
        this.#snapshot = snapshot.value;
        return { ...snapshot.value };
    }

    dispose(): void {
        if (this.#disposed) return;
        this.#disposed = true;
        this.#snapshot = undefined;
        try {
            const final_snapshot = invoke_engine<Result<RuntimeSnapshot>>("runtime_dispose", { handle: this.handle });
            runtime_release.unregister(this);
            if (final_snapshot.ok) this.#final_snapshot = final_snapshot.value;
        } finally {
            // A failed wire allocation must not retain the host canvas or document.
            release_measurement_port(this.handle);
        }
    }
}

/** Create a screen runtime backed by the C++ engine; text and asset measurement call back into `config.measurement_port`. */
export function create_runtime(config: RuntimeConfig): Result<Runtime> {
    const { measurement_port, registry, ...wire_config } = config;
    return with_measurement_port(measurement_port, () => {
        const created = invoke_engine<Result<number>>("create_runtime", { config: wire_config, registry: registry_argument(registry) });
        if (!created.ok) return { value: created };
        return { handle: created.value, value: { ok: true, value: new EngineRuntime(created.value, config.theme) } as Result<Runtime> };
    });
}

/** Renders a compiled screen with host measurements and no input dispatcher or effects. */
export function render_screen_edit_preview(args: {
    pack: Bytes;
    arguments?: Readonly<Record<string, string>>;
    machine?: MachineSnapshot;
    preserve_visual_interaction?: boolean;
    config: Pick<RuntimeConfig, "viewport" | "limits" | "theme" | "measurement_port" | "controls">;
}): Result<RenderFrame> {
    const { measurement_port, ...config } = args.config;
    return with_measurement_port<Result<RenderFrame>>(measurement_port, () => {
        const result = invoke_engine<Result<RenderFrame>>("render_screen_edit_preview", {
            pack: args.pack, arguments: args.arguments, machine: args.machine,
            preserve_visual_interaction: args.preserve_visual_interaction, ...config,
        });
        return { value: result.ok ? { ok: true, value: { ...result.value, theme_tokens: config.theme } } : result };
    });
}
