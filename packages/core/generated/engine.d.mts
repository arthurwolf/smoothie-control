/** Declaration of the Emscripten module built by native/wasm/build.sh (engine.mjs, Wasm embedded). */
export interface EngineModule {
    readonly HEAPU8: Uint8Array;
    readonly HEAPF64: Float64Array;
    /** Host callbacks the engine calls synchronously (EM_JS imports in native/wasm/src/runtime_handlers.cpp). */
    sc_host?: EngineHost;
    sc_machine?: (handle: number, request: import("../src/engine/machine_operations.ts").MachineCallback) => unknown;
    _sc_alloc(size: number): number;
    _sc_free(pointer: number): void;
    _sc_invoke(pointer: number, length: number): number;
    _sc_reply_length(): number;
}
/** Host imports. `out` is an index into HEAPF64 where results are written; return 1 on success, 0 on failure. */
export interface EngineHost {
    measure_text(handle: number, text: string, text_role: string, max_width: number, theme_id: string, generation: number, wrap: number, max_lines: number, out: number, font_size: number): number;
    measure_asset(handle: number, interface_id: string, path: string, out: number): number;
}
/** Instantiate the module; host imports (text measurement) are passed as module properties. */
export default function create_engine_module(overrides?: Record<string, unknown>): Promise<EngineModule>;
