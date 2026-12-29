import {
    COMPONENT_REGISTRY, COMPONENT_REGISTRY_SHA256, DEFAULT_LIMITS,
    type ControlScheme, type CoreEffect, type InputEvent, type MachineSnapshot, type RenderFrame, type ScError, type ThemeTokens, type Viewport,
} from "@smoothie-control/contracts";
import { create_runtime, decode_theme, resolve_theme } from "@smoothie-control/core";
import {
    build_screen_ai_preview, create_preview_surface, failure, success,
} from "@smoothie-control/browser-platform/preview";

type TextMeasurement = ReturnType<typeof create_preview_surface>["measurement"];

export interface CaptureRequest {
    readonly other_types_replay?: "open" | "close" | "open-scroll";
    readonly path: string;
    readonly source: string;
    readonly theme: string;
    /** The interface set's own theme; when present `theme` is layered over it as the user's choice, as the app does. */
    readonly package_theme?: string;
    readonly parameters: Readonly<Record<string, string>>;
    readonly viewport: Viewport;
    readonly controls: ControlScheme;
    readonly machine: MachineSnapshot;
    /** Focus-only replay from an authored node, for reading the same scene the panel reveals. */
    readonly focus_replay?: {
        readonly from: string;
        readonly step: "focus_previous" | "focus_next";
        readonly source: "encoder" | "button" | "keyboard";
    };
    readonly scroll_replay?: {
        readonly node_id: string;
        readonly delta: number;
        readonly stop_at_text: readonly string[];
    };
    /** Holds a pointer down on the centre of a node (no release), to show its pressed look. */
    readonly press_replay?: { readonly node_id: string };
}

const surface = document.querySelector<HTMLElement>("#review-scene");
if (!surface) throw Error("Missing screen review capture surface");
const registry_sha256 = Uint8Array.from(COMPONENT_REGISTRY_SHA256.match(/../g) ?? [], byte => parseInt(byte, 16));
const bytes = new TextEncoder();
let cleanup = () => {};

async function read_content(path: string, limit: number, signal?: AbortSignal) {
    const response = await fetch("/content?" + new URLSearchParams({ path }), { signal, cache: "no-store" });
    if (!response.ok) return failure("content_read", `Review content unavailable: ${path}`, false);
    const content = new Uint8Array(await response.arrayBuffer());
    return content.byteLength <= limit ? success(content) :
        failure("byte_limit", `Review content exceeds host limits: ${path}`, false);
}

function unwrap<T>(result: { ok: true; value: T } | { ok: false; error: ScError }): T {
    if (result.ok) return result.value;
    throw Error(`${result.error.code}: ${result.error.message}${result.error.path ? " (" + result.error.path + ")" : ""}`);
}

function replay_input(request: CaptureRequest, measurement: TextMeasurement, theme: ThemeTokens): RenderFrame {
    const replay = request.focus_replay;
    const scroll = request.scroll_replay;
    if ((replay || request.press_replay) && Object.keys(request.parameters).length) throw Error("Focus and press replay need a direct authored screen");
    const runtime = unwrap(create_runtime({
        viewport: request.viewport, theme, controls: request.controls,
        limits: DEFAULT_LIMITS, capabilities: {}, registry: COMPONENT_REGISTRY,
        measurement_port: measurement,
    }));
    try {
        const safe = (effects: readonly CoreEffect[]) => {
            if (effects.some(effect => effect.kind === "machine_request" || effect.kind === "plugin_request" || effect.kind === "setting_write" ||
                effect.kind === "diagnostic")) throw Error("Input replay attempted an external action or reported a diagnostic");
            return effects;
        };
        const input = (event: InputEvent) => safe(unwrap(runtime.dispatch({ kind: "input", event, now_ms: event.timestamp })));
        safe(unwrap(runtime.dispatch({ kind: "machine_snapshot", snapshot: request.machine, now_ms: 0 })));
        const start = scroll ? "capture-scroll-replay.yaml" : request.path;
        const started = safe(unwrap(runtime.dispatch({ kind: "start", interface_id: "capture", entry_screen: start, now_ms: 1 })));
        const load = (effects: readonly CoreEffect[], path: string, source: string, now_ms: number) => {
            const content = effects.find(effect => effect.kind === "read_content");
            if (!content || content.path !== path) throw Error("Missing input replay source request for " + path);
            return safe(unwrap(runtime.dispatch({ kind: "content_loaded", key: content.key, path,
                bytes: bytes.encode(source), now_ms })));
        };
        if (scroll) {
            const caller = {
                schema_version: "0.1", id: "capture-scroll-replay",
                root: { id: "root", kind: "container", children: [{ id: "open", kind: "button", text: "Open",
                    events: { activate: [{ kind: "navigate", target: request.path, mode: "push", arguments: request.parameters }] } }] },
            };
            load(started, start, JSON.stringify(caller), 2);
            input({ kind: "focus", node_id: "open", source: "platform", repeat: false, timestamp: 3 });
            const loaded = load(input({ kind: "activate", source: "button", repeat: false, timestamp: 4 }),
                request.path, request.source, 5);
            let frame = loaded.find(effect => effect.kind === "render")?.frame;
            if (!frame) throw Error("No initial scroll replay frame");
            for (let timestamp = 6; timestamp < 262; timestamp++) {
                const visible = scroll.stop_at_text.every(text => frame?.nodes.some(node => node.text === text &&
                    node.clip.width >= node.bounds.width - 1 && node.clip.height >= node.bounds.height - 1));
                if (visible) return frame;
                const next = input({ kind: "scroll", node_id: scroll.node_id, dx: 0, dy: scroll.delta,
                    source: "pointer", repeat: false, timestamp }).find(effect => effect.kind === "render");
                if (!next) break;
                frame = next.frame;
            }
            throw Error("Scroll replay did not reveal " + scroll.stop_at_text.join(", "));
        }
        if(request.other_types_replay) {
            const initial=load(started,request.path,request.source,2).find(e=>e.kind==="render")?.frame;
            if(!initial?.nodes.some(n=>n.id==="other_types.toggle"&&n.interaction.enabled))throw Error("Other types toggle absent");
            const local=(effects:readonly CoreEffect[])=>{if(effects.some(e=>e.kind==="read_content"))throw Error("Unexpected navigation");return effects.find(e=>e.kind==="render")?.frame};
            const focused=local(input({kind:"focus",node_id:"other_types.toggle",source:"button",repeat:false,timestamp:3}));
            if(focused?.focus_id!=="other_types.toggle")throw Error("Other types focus failed");
            const opened=local(input({kind:"activate",source:"button",repeat:false,timestamp:4}));
            if(!opened?.nodes.some(n=>n.text?.startsWith("Not detected ·")))throw Error("List not expanded");
            if(request.other_types_replay==="open")return opened;
            if(request.other_types_replay==="open-scroll") {
                let q=opened;for(let t=5;t<20;t++){
                    const list=q.nodes.find(n=>n.text?.startsWith("Not detected ·"));
                    if(list&&list.clip.height>=list.bounds.height-1&&list.clip.width>=list.bounds.width-1)return q;
                    const f=local(input({kind:"scroll",node_id:"n5",dx:0,dy:20,source:"pointer",repeat:false,timestamp:t}));if(!f)break;q=f;
                }throw Error("Expanded list could not be revealed by scroll");
            }

            const closed=local(input({kind:"activate",source:"button",repeat:false,timestamp:5}));
            if(!closed||closed.nodes.some(n=>n.text?.startsWith("Not detected ·")))throw Error("List not collapsed");return closed;
        }
        if (request.press_replay) {
            const loaded = load(started, request.path, request.source, 2);
            const frame = loaded.find(effect => effect.kind === "render")?.frame;
            const node = frame?.nodes.find(candidate => candidate.id === request.press_replay!.node_id);
            if (!node) throw Error("Press replay node is unavailable: " + request.press_replay.node_id);
            const pressed = input({ kind: "pointer_down", source: "touch", repeat: false, timestamp: 3, id: 1,
                x: node.bounds.x + node.bounds.width / 2, y: node.bounds.y + node.bounds.height / 2 } as InputEvent)
                .find(effect => effect.kind === "render");
            if (!pressed || !pressed.frame.nodes.find(candidate => candidate.id === node.id)?.interaction.pressed)
                throw Error("Press replay did not press " + node.id);
            return pressed.frame;
        }
        if (!replay) throw Error("Missing focus replay request");
        load(started, request.path, request.source, 2);
        const input_options = { source: replay.source, repeat: false } as const;
        const before = input({ ...input_options, kind: "focus", node_id: replay.from, timestamp: 3 }).find(effect => effect.kind === "render");
        if (!before || before.frame.focus_id !== replay.from) throw Error("Focus replay starting node is unavailable");
        const after = input({ ...input_options, kind: replay.step, timestamp: 4 }).find(effect => effect.kind === "render");
        if (!after || after.frame.focus_id === replay.from) throw Error("Focus replay did not move focus");
        return after.frame;
    } finally {
        runtime.dispose();
    }
}

async function capture(request: CaptureRequest): Promise<RenderFrame> {
    cleanup();
    const diagnostics: ScError[] = [];
    const report = (error: ScError) => diagnostics.push(error);
    const chosen = unwrap(decode_theme(bytes.encode(request.theme), DEFAULT_LIMITS));
    const theme = request.package_theme === undefined ? chosen : (() => {
        const resolved = resolve_theme({ base: chosen, package_theme: unwrap(decode_theme(bytes.encode(request.package_theme), DEFAULT_LIMITS)),
            user_override: chosen, limits: DEFAULT_LIMITS });
        if (resolved.diagnostics.length) throw Error(resolved.diagnostics.map(error => error.message).join("; "));
        return resolved.tokens;
    })();
    document.documentElement.dataset.theme = theme.id;
    const preview_surface = create_preview_surface({
        surface: surface!, theme, interface_id: "capture", changed: () => {}, report,
        files: {
            generation: () => 0,
            read: (_id, path, limit, signal) => read_content(path, limit, signal),
        },
    });
    const { assets, measurement, renderer } = preview_surface;
    cleanup = preview_surface.dispose;
    const retained: (() => void)[] = [];
    try {
        await document.fonts.ready;
        const source = bytes.encode(request.source);
        const preview = () => build_screen_ai_preview({
            path: request.path, original: source, candidate: source,
            arguments: request.parameters, preserve_visual_interaction: true,
            environment: {
                config: { viewport: request.viewport, theme, controls: request.controls, limits: DEFAULT_LIMITS, measurement_port: measurement },
                registry: COMPONENT_REGISTRY, registry_sha256, machine: request.machine,
                read_local: path => read_content(path, DEFAULT_LIMITS.max_document_bytes),
            },
        });
        const measure_frame = async () => request.other_types_replay || request.focus_replay || request.scroll_replay || request.press_replay
            ? replay_input(request, measurement, theme)
            : unwrap(await preview()).frame;
        const first = await measure_frame();
        const references = new Map(first.nodes.flatMap(node => [
            ...(node.asset ? [[node.asset.interface_id + "\0" + node.asset.path, node.asset] as const] : []),
            ...(node.draw ?? []).flatMap(primitive => primitive.kind === "image" ?
                [[ "capture\0" + primitive.asset, { interface_id: "capture", path: primitive.asset }] as const] : []),
        ]));
        for (const reference of references.values()) retained.push(unwrap(await assets.acquire(reference)).release);
        const frame = references.size ? await measure_frame() : first;
        unwrap(renderer.render(frame));
        await new Promise<void>(resolve => requestAnimationFrame(() => requestAnimationFrame(() => resolve())));
        const fatal = diagnostics.find(error => error.code !== "text_role_fallback");
        if (fatal) throw Error(`${fatal.code}: ${fatal.message}`);
        return frame;
    } finally {
        for (const release of retained) release();
    }
}

Object.assign(window, { captureSmoothieControlReviewFrame: capture });
