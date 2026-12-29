// Ours
import type { MeasurementPort, TextMeasureRequest } from "@smoothie-control/contracts";
import create_engine_module, { type EngineModule } from "../../generated/engine.mjs";
import { decode_wire, encode_wire } from "./wire_codec.ts";

/**
 * The one C++ engine (native/core) compiled to WebAssembly by native/wasm/build.sh. It is instantiated once,
 * at module load (top-level await), so every exported core function stays synchronous for its callers.
 */
const engine: EngineModule = await create_engine_module();

/** Measurement ports of live runtimes by engine handle; `pending` serves calls made while a runtime is being created. */
const measurement_ports = new Map<number, MeasurementPort>();
let pending_port: MeasurementPort | undefined;
const WRAP_MODES: readonly (TextMeasureRequest["wrap"])[] = [undefined, "none", "word", "char"];
const port_of = (handle: number): MeasurementPort | undefined => measurement_ports.get(handle) ?? pending_port;

/** Connect the shared engine to its per-controller synchronous policy ports. */
export function install_machine_callback(callback: NonNullable<EngineModule["sc_machine"]>): void {
    engine.sc_machine = callback;
}
engine.sc_host = {
    measure_text(handle, text, text_role, max_width, theme_id, generation, wrap, max_lines, out, font_size) {
        const port = port_of(handle);
        if (!port) return 0;
        const wrap_mode = WRAP_MODES[wrap];
        const request: TextMeasureRequest = { text, text_role, max_width, theme_id, generation, ...(font_size > 0 ? { font_size } : {}), ...(wrap_mode ? { wrap: wrap_mode } : {}), ...(max_lines >= 0 ? { max_lines } : {}) };
        const measured = port.measure_text(request);
        if (!measured.ok) return 0;
        const heap = engine.HEAPF64;
        heap[out] = measured.value.width;
        heap[out + 1] = measured.value.height;
        heap[out + 2] = measured.value.baseline;
        heap[out + 3] = measured.value.lines ?? Number.NaN;
        heap[out + 4] = measured.value.line_height ?? Number.NaN;
        return 1;
    },
    measure_asset(handle, interface_id, path, out) {
        const port = port_of(handle);
        if (!port) return 0;
        const measured = port.measure_asset({ interface_id, path });
        if (!measured.ok) return 0;
        engine.HEAPF64[out] = measured.value.width;
        engine.HEAPF64[out + 1] = measured.value.height;
        return 1;
    },
};

/** Route a runtime's measurement callbacks to `port` while `create` runs and afterwards under the returned handle. */
export function with_measurement_port<T>(port: MeasurementPort, create: () => { readonly handle?: number; readonly value: T }): T {
    pending_port = port;
    try {
        const created = create();
        if (created.handle !== undefined) measurement_ports.set(created.handle, port);
        return created.value;
    } finally {
        pending_port = undefined;
    }
}

/** Forget a disposed runtime's measurement port. */
export function release_measurement_port(handle: number): void {
    measurement_ports.delete(handle);
}
const text_encoder = new TextEncoder();
const text_decoder = new TextDecoder();

/**
 * Invoke one named engine operation. Requests and replies are UTF-8 JSON whose shapes are the contract types of
 * @smoothie-control/contracts; byte arrays travel as base64 (see wire_codec.ts). Not reentrant: host callbacks the
 * engine makes during a call must not invoke the engine again.
 */
export function invoke_engine<T>(operation: string, args: unknown): T {
    const request = text_encoder.encode(encode_wire({ fn: operation, args }));
    const pointer = engine._sc_alloc(request.length);
    if (!pointer) throw new Error("Cannot allocate the engine request buffer.");
    try {
        engine.HEAPU8.set(request, pointer);
        const reply_pointer = engine._sc_invoke(pointer, request.length);
        const reply_length = engine._sc_reply_length();
        return decode_wire(text_decoder.decode(engine.HEAPU8.subarray(reply_pointer, reply_pointer + reply_length))) as T;
    } finally {
        engine._sc_free(pointer);
    }
}

/** Current size of the engine's linear memory, for leak diagnostics and tests. */
export function engine_memory_bytes(): number {
    return engine.HEAPU8.length;
}
