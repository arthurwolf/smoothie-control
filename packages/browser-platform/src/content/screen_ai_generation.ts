import type { Bytes, Result, Viewport } from '@smoothie-control/contracts';
import type { ScreenAiEditAttempt, ScreenAiEditTarget } from '@smoothie-control/core';
import { failure, success } from '../result';

interface RouteOptions {
    readonly primary: URL;
    readonly fallback?: URL;
    readonly fetch: (url: URL, init: RequestInit) => Promise<Response>;
    readonly request_id: () => string;
    readonly may_send: (target: ScreenAiEditTarget, source: Bytes, instruction: string, fallback: boolean) => boolean;
    readonly max_source_bytes: number;
}

type RouteResult = { readonly result: Result<Bytes>; readonly eligible: boolean; readonly delay_ms?: number };

const encoder = new TextEncoder();
const attempt_timeout_ms = 30_000;
const overall_timeout_ms = 60_000;

/** Reads a bounded response and cancels the stream as soon as it exceeds the limit. */
async function read_response(response: Response, max_bytes: number): Promise<string> {
    const reader = response.body?.getReader();
    if (!reader) return '';
    const decoder = new TextDecoder('utf-8', { fatal: true });
    let length = 0;
    let text = '';
    try {
        for (;;) {
            const chunk = await reader.read();
            if (chunk.done) return text + decoder.decode();
            length += chunk.value.byteLength;
            if (length > max_bytes) {
                await reader.cancel();
                throw new Error('Response too large');
            }
            text += decoder.decode(chunk.value, { stream: true });
        }
    } finally {
        reader.releaseLock();
    }
}

/** Pauses for a bounded server retry delay and settles promptly on cancellation. */
function wait_delay(delay_ms: number, signal: AbortSignal): Promise<void> {
    return new Promise(resolve => {
        const done = () => { clearTimeout(timer); signal.removeEventListener('abort', done); resolve(); };
        const timer = setTimeout(done, delay_ms);
        signal.addEventListener('abort', done, { once: true });
        if (signal.aborted) done();
    });
}

/** Creates the client for Smoothieware-managed generation routes. Provider credentials stay on the services. */
export function create_screen_ai_generator(options: RouteOptions) {
    const primary = new URL(options.primary);
    const alternate = options.fallback ? new URL(options.fallback) : undefined;
    if ([primary, alternate].some(url => url && (url.protocol !== 'https:' || url.username || url.password)))
        throw new Error('Screen generation routes require HTTPS without URL credentials');
    if (alternate?.origin === primary.origin) throw new Error('The fallback must use an independent origin');

    /** Makes one attempt and classifies only failures eligible for alternate delivery. */
    async function send(url: URL, body: string, id: string, parent: AbortSignal, timeout_ms: number): Promise<RouteResult> {
        const deadline = AbortSignal.timeout(timeout_ms);
        const signal = AbortSignal.any([parent, deadline]);
        const unavailable = (code: string, message: string, delay_ms?: number): RouteResult =>
            ({ result: failure(code, message), eligible: true, delay_ms });
        const rejected = (code: string, message: string): RouteResult =>
            ({ result: failure(code, message, false), eligible: false });
        let response: Response;
        try {
            response = await options.fetch(url, {
                method: 'POST', body, signal, redirect: 'manual', credentials: 'omit',
                headers: { 'Content-Type': 'application/json', Accept: 'application/json' },
            });
        } catch {
            if (parent.aborted) return rejected('cancelled', 'Generation was cancelled.');
            return unavailable(deadline.aborted ? 'generation_timeout' : 'generation_unavailable', 'The generation service did not respond.');
        }
        if (response.type === 'opaqueredirect' || (response.status >= 300 && response.status < 400)) {
            void response.body?.cancel().catch(() => {});
            return rejected('generation_rejected', 'The generation service unexpectedly redirected the request.');
        }
        if ([429, 502, 503, 504].includes(response.status)) {
            void response.body?.cancel().catch(() => {});
            const retry = response.headers.get('Retry-After');
            const seconds = retry !== null && /^\d+$/.test(retry) ? Number(retry) : 0;
            return unavailable('generation_unavailable', 'The generation service is at capacity or unavailable.', Math.min(seconds * 1000, 5000));
        }
        if (!response.ok) {
            void response.body?.cancel().catch(() => {});
            return rejected('generation_rejected', 'The generation service declined the request.');
        }
        let data: unknown;
        try {
            data = JSON.parse(await read_response(response, options.max_source_bytes * 6 + 2048));
        } catch {
            if (parent.aborted) return rejected('cancelled', 'Generation was cancelled.');
            if (deadline.aborted) return unavailable('generation_timeout', 'The generation service timed out.');
            return rejected('generation_invalid', 'The generation response was invalid or too large.');
        }
        if (typeof data !== 'object' || data === null || !('version' in data) || data.version !== 1 ||
            !('request_id' in data) || data.request_id !== id)
            return rejected('generation_invalid', 'The generation response did not match this request.');
        if ('error' in data) {
            if ('yaml' in data) return rejected('generation_invalid', 'The generation response contained both source and an error.');
            const error = data.error;
            const code = typeof error === 'object' && error !== null && 'code' in error ? error.code : undefined;
            return code === 'capacity' || code === 'unavailable'
                ? unavailable('generation_unavailable', 'The generation service is at capacity or unavailable.')
                : rejected('generation_rejected', 'The generation service declined the request.');
        }
        if (!('yaml' in data) || typeof data.yaml !== 'string' || !data.yaml.trim())
            return rejected('generation_invalid', 'The service returned no screen source.');
        const bytes = encoder.encode(data.yaml);
        return bytes.byteLength <= options.max_source_bytes
            ? { result: success(bytes), eligible: false }
            : rejected('generation_invalid', 'The generated screen is too large.');
    }

    /** Sends only the current source, scope, arguments and instruction for this edit. */
    return async (target: ScreenAiEditTarget, attempt: ScreenAiEditAttempt, signal: AbortSignal, viewport?: Viewport): Promise<Result<Bytes>> => {
        if (signal.aborted) return failure('cancelled', 'Generation was cancelled.');
        if (!options.may_send(target, attempt.input, attempt.instruction, false))
            return failure('generation_consent', 'This screen and instruction are unavailable for remote generation.', false);
        if (attempt.input.byteLength > options.max_source_bytes || encoder.encode(attempt.instruction).byteLength > 32768)
            return failure('generation_limit', 'The screen or instruction exceeds the generation limit.', false);
        let source: string;
        try { source = new TextDecoder('utf-8', { fatal: true }).decode(attempt.input); }
        catch { return failure('generation_invalid', 'The source is not valid UTF-8.', false); }
        const id = options.request_id();
        const body = JSON.stringify({
            version: 1, request_id: id, authoring_version: '0.1', scope: attempt.scope,
            parameters: target.parameters, source, instruction: attempt.instruction,
            ...(viewport ? { viewport: { width: viewport.width, height: viewport.height, shape: viewport.shape } } : {}),
        });
        const overall = AbortSignal.any([signal, AbortSignal.timeout(overall_timeout_ms)]);
        const first = await send(primary, body, id, overall, attempt_timeout_ms);
        if (overall.aborted) return failure(signal.aborted ? 'cancelled' : 'generation_timeout', 'Generation ended before a response was available.');
        if (!first.eligible || !alternate || !options.may_send(target, attempt.input, attempt.instruction, true)) return first.result;
        if (first.delay_ms) await wait_delay(first.delay_ms, overall);
        if (overall.aborted) return failure(signal.aborted ? 'cancelled' : 'generation_timeout', 'Generation ended before fallback.');
        if (!options.may_send(target, attempt.input, attempt.instruction, true)) return first.result;
        const fallback = await send(alternate, body, id, overall, attempt_timeout_ms);
        return overall.aborted
            ? failure(signal.aborted ? 'cancelled' : 'generation_timeout', 'Generation ended before a response was available.')
            : fallback.result;
    };
}
