import { screenNotesBlock } from './model';
import {
    COMPONENT_REGISTRY, DEFAULT_LIMITS,
    type CoreEffect, type CoreEvent, type InputEvent, type RenderFrame, type Result, type ScError,
} from '@smoothie-control/contracts';
import { create_runtime, decode_theme } from '@smoothie-control/core';
import { AssetCache } from '../../packages/browser-platform/src/render/asset_cache';
import { SceneRenderer } from '../../packages/browser-platform/src/render/scene_renderer';
import { TextMeasurement } from '../../packages/browser-platform/src/render/text_measurement';
import { bind_pointer } from '../../packages/browser-platform/src/input/pointer_adapter';
import { bind_scroll } from '../../packages/browser-platform/src/input/scroll_adapter';
import { bind_focus } from '../../packages/browser-platform/src/input/focus_adapter';
import { bind_composition } from '../../packages/browser-platform/src/input/composition_adapter';
import type { ReviewConfig } from './review_configs';
import { createReviewSample } from './review_samples';
import { createReviewMachine } from './review_machine';
import type { DisplayPreset } from '../../web/src/display_presets';
import materialTheme from '../../themes/material-dark.yaml?raw';
import type { PreviewMode, Screen } from './model';

const encoder = new TextEncoder();
const limits = { ...DEFAULT_LIMITS, max_animation_fps: 20 };
const success = <T>(value: T): Result<T> => ({ ok: true, value });
const unavailable = (message: string): ScError => ({ code: 'review_preview', message, retryable: false });

function unwrap<T>(result: Result<T>): T {
    if (!result.ok) throw new Error(result.error.message);
    return result.value;
}

export async function mountRuntime(options: {
    surface: HTMLElement;
    screen: Screen;
    display: DisplayPreset;
    mode: PreviewMode;
    signal: AbortSignal;
    onFrame: (path: string | undefined, sampleId: string) => void;
    config?: ReviewConfig;
    inspection?: { cache: Map<string, Promise<Result<Uint8Array>>>; signal: AbortSignal; onFrame: (frame: RenderFrame) => void };
    report: (message: string) => void;
}): Promise<() => void> {
    const { surface, screen, display, mode, signal, onFrame, report } = options;
    const { inspection } = options;
    const clock = () => inspection ? 1000 : Math.max(1, Math.floor(performance.now()));
    async function fetchContent(path: string, limit: number, innerSignal?: AbortSignal): Promise<Result<Uint8Array>> {
        const response = await fetch('./api/content?' + new URLSearchParams({ screen: screen.path, path }),
            { signal: innerSignal ? AbortSignal.any([signal, innerSignal]) : signal });
        if (!response.ok) return { ok: false, error: unavailable('Content unavailable: ' + path) };
        const bytes = new Uint8Array(await response.arrayBuffer());
        return bytes.length <= limit ? success(bytes) : { ok: false, error: unavailable('Content exceeds its size limit: ' + path) };
    }
    function read(path: string, limit: number, innerSignal?: AbortSignal): Promise<Result<Uint8Array>> {
        if (!inspection) return fetchContent(path, limit, innerSignal);
        const key = limit + ':' + path;
        let pending = inspection.cache.get(key);
        if (!pending) {
            pending = fetch('./api/content?' + new URLSearchParams({ screen: screen.path, path }), { signal: inspection.signal })
                .then(async response => {
                    if (!response.ok) return { ok: false, error: unavailable('Content unavailable: ' + path) };
                    const bytes = new Uint8Array(await response.arrayBuffer());
                    return bytes.length <= limit ? success(bytes) : { ok: false, error: unavailable('Content exceeds its size limit: ' + path) };
                });
            inspection.cache.set(key, pending);
        }
        return pending;
    }
    const source = unwrap(await read(screen.route, limits.max_document_bytes));
    const reviewed = new TextDecoder().decode(new Uint8Array(source)).replace(screenNotesBlock, '');
    const hash = new Uint8Array(await crypto.subtle.digest('SHA-256', new TextEncoder().encode(reviewed)));
    if (Array.from(hash, byte => byte.toString(16).padStart(2, '0')).join('') !== screen.sha256)
        throw new Error('The screen changed. Reload the catalogue to review its current version.');
    const themeBytes = screen.packageRoot.startsWith('examples/interface-sets/')
        ? unwrap(await read('theme.yaml', limits.max_document_bytes)) : encoder.encode(materialTheme);
    const theme = unwrap(decode_theme(themeBytes, limits));
    signal.throwIfAborted();
    const sample = createReviewSample(display, mode, clock(), options.config, screen);
    const machine = mode === 'connected' ? createReviewMachine(sample.snapshot, sample.config) : undefined;

    let frame: RenderFrame | undefined;
    let generation = 0;
    let inspecting = false;
    let timer: ReturnType<typeof setTimeout> | undefined;
    let closed = false;
    const reportError = (error: ScError) => {
        if (!closed && error.code !== 'text_role_fallback') report(error.message);
    };
    const measureAgain = () => {
        const current = ++generation;
        queueMicrotask(() => {
            if (!closed && current === generation) send({ kind: 'measurements_changed', generation, now_ms: clock() });
        });
    };
    const assets = new AssetCache({ generation: () => 0, read: (_interface, path, limit, abort) => read(path, limit, abort) },
        blob => createImageBitmap(blob), URL, 16 * 1024 * 1024, measureAgain, reportError);
    const measurement = new TextMeasurement(document, theme, ref => assets.metrics_for(ref), measureAgain, 1024, reportError);
    const runtimeResult = create_runtime({
        viewport: { ...display, scale: 1, density: 1, safe_insets: { top: 0, right: 0, bottom: 0, left: 0 },
            orientation: display.width >= display.height ? 'landscape' : 'portrait' },
        theme, controls: 'none', registry: COMPONENT_REGISTRY, capabilities: sample.capabilities, limits, measurement_port: measurement,
    });
    if (!runtimeResult.ok) {
        measurement.dispose();
        assets.dispose();
        throw new Error(runtimeResult.error.message);
    }
    const runtime = runtimeResult.value;
    const renderer = new SceneRenderer(surface, assets, theme, reportError, 1024, 4096, 16 * 1024 * 1024, measurement);
    renderer.set_interface_id('screen-review');
    const requests = new Map<string, AbortController>();
    const entry = '__screen_review_entry__.yaml';
    const hasArguments = Object.keys(screen.arguments).length > 0;
    const entrySource = encoder.encode(JSON.stringify({
        schema_version: '0.1', id: 'screen-review-entry',
        root: { id: 'open', kind: 'button', text: 'Open',
            events: { activate: [{ kind: 'navigate', target: screen.route, mode: 'replace', arguments: screen.arguments }] } },
    }));
    let opened = !hasArguments;
    const input = (event: InputEvent): Result<void> => send({ kind: 'input', event, now_ms: event.timestamp });

    async function readEffect(effect: Extract<CoreEffect, { kind: 'read_content' }>, controller: AbortController): Promise<void> {
        try {
            const result = effect.path === entry ? success(entrySource) : effect.path === screen.route ? success(source)
                : await read(effect.path, effect.max_bytes, controller.signal);
            if (controller.signal.aborted || closed) return;
            send(result.ok ? { kind: 'content_loaded', key: effect.key, path: effect.path, bytes: result.value, now_ms: clock() }
                : { kind: 'content_failed', key: effect.key, error: result.error, now_ms: clock() });
        } catch (error) {
            if (!controller.signal.aborted && !closed) {
                send({ kind: 'content_failed', key: effect.key, error: unavailable(String(error)), now_ms: clock() });
            }
        }
    }

    function handle(effect: CoreEffect): void {
        if (effect.kind === 'render') {
            const path = runtime.get_snapshot().screen_path;
            if (path === entry) {
                if (!opened) {
                    opened = true;
                    queueMicrotask(() => {
                        if (closed) return;
                        input({ kind: 'focus', node_id: 'open', source: 'platform', repeat: false, timestamp: clock() });
                        input({ kind: 'activate', source: 'button', repeat: false, timestamp: clock() });
                    });
                }
                return;
            }
            if (inspection && path) {
                frame = effect.frame;
                if (!inspecting) {
                    inspecting = true;
                    const references = effect.frame.nodes.flatMap(node => node.asset ? [node.asset] : []);
                    void Promise.all(references.map(async ref => {
                        const acquired = await assets.acquire(ref);
                        if (acquired.ok) acquired.value.release();
                    })).then(() => {
                        if (!closed && frame) inspection.onFrame(frame);
                    }).catch(error => reportError(unavailable(String(error))));
                }
                return;
            }
            const result = renderer.render(effect.frame);
            if (result.ok) {
                frame = effect.frame;
                onFrame(path, sample.id);
            } else reportError(result.error);
            return;
        }
        if (effect.kind === 'diagnostic') reportError(effect.error);
        if (effect.kind === 'cancel') requests.get(JSON.stringify(effect.key))?.abort();
        if (effect.kind === 'read_content') {
            const key = JSON.stringify(effect.key);
            const controller = new AbortController();
            requests.set(key, controller);
            void readEffect(effect, controller).finally(() => requests.delete(key));
        }
        // A machine effect can only reach the in-memory simulation.
        if (effect.kind === 'machine_request') queueMicrotask(() => {
            if (closed) return;
            const now = clock();
            const events: readonly CoreEvent[] = machine ? machine.handle(effect, now) : [{
                kind: 'machine_completed', key: effect.key,
                result: { ok: false, error: unavailable('The review preview is disconnected.') },
                delivery_state: 'not_sent', now_ms: now,
            }];
            for (const event of events) {
                send(event);
                if (event.kind === 'machine_completed')
                    send(sample.machineFeedback(event, effect.intent.kind === 'job_pause'));
            }
        });
        if (effect.kind === 'setting_write') queueMicrotask(() => {
            if (!closed) for (const event of sample.writeSetting(effect.key, effect.value, clock())) send(event);
        });
        if (effect.kind === 'plugin_request') queueMicrotask(() => {
            if (!closed) send({ kind: 'plugin_finished', key: effect.key, result: { ok: false, error: unavailable('Plugin execution is disabled during review.') }, now_ms: clock() });
        });
    }

    function send(event: CoreEvent): Result<void> {
        if (closed) return { ok: false, error: unavailable('Preview closed') };
        const result = runtime.dispatch(event);
        if (!result.ok) {
            reportError(result.error);
            return result;
        }
        for (const effect of result.value) handle(effect);
        clearTimeout(timer);
        const deadline = runtime.get_snapshot().next_deadline_ms;
        if (!inspection && deadline !== undefined) timer = setTimeout(() => send({ kind: 'tick', now_ms: clock() }), Math.max(1, deadline - clock()));
        return success(undefined);
    }

    const adapters = { surface, frame: () => frame, now_ms: clock, emit: input };
    const unbindFocus = bind_focus(adapters);
    const unbindComposition = bind_composition({ ...adapters, report: reportError, max_text_bytes: limits.max_string_bytes });
    const commitInput = (event: KeyboardEvent): void => {
        if (event.target instanceof HTMLInputElement && event.key === 'Enter' && !event.isComposing && !event.ctrlKey && !event.metaKey) {
            event.preventDefault();
            input({ kind: 'activate', source: 'keyboard', repeat: event.repeat, timestamp: clock() });
        }
    };
    surface.addEventListener('keydown', commitInput);
    const unbindPointer = bind_pointer(adapters);
    const unbindScroll = bind_scroll(adapters);
    const dispose = () => {
        if (closed) return;
        closed = true;
        clearTimeout(timer);
        for (const controller of requests.values()) controller.abort();
        surface.removeEventListener('keydown', commitInput);
        unbindComposition();
        unbindFocus();
        unbindPointer();
        unbindScroll();
        renderer.dispose();
        measurement.dispose();
        assets.dispose();
        runtime.dispose();
    };
    signal.addEventListener('abort', dispose, { once: true });
    send({ kind: 'machine_snapshot', snapshot: sample.snapshot, now_ms: clock() });
    for (const root of ['settings', 'network', 'live'] as const) {
        const value = sample.roots[root];
        if (value !== undefined) send({ kind: 'host_root_changed', root, value, now_ms: clock() });
    }
    send({ kind: 'start', interface_id: 'screen-review', entry_screen: hasArguments ? entry : screen.route, now_ms: clock() });
    return dispose;
}
