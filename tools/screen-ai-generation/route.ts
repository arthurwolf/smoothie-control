import { build_screen_edit_prompt, type ScreenAiPromptRequest } from './prompt';

export type ProviderResult =
    | { readonly kind: 'candidate'; readonly yaml: string }
    | { readonly kind: 'capacity' | 'unavailable'; readonly retry_after_seconds?: number }
    | { readonly kind: 'rejected' | 'invalid' };

interface ScreenEditRouteOptions {
    readonly allowed_origins: ReadonlySet<string>;
    /** Enforces the deployment's access and request quota policy before reading source. */
    readonly admit: (request: Request) => Promise<'allowed' | 'denied' | 'capacity'>;
    /** One server-side provider. Client hosts select the alternate route. */
    readonly generate: (prompt: string, signal: AbortSignal) => Promise<ProviderResult>;
}

interface ScreenEditRequest extends ScreenAiPromptRequest {
    readonly request_id: string;
}

const source_limit = 256 * 1024;
const instruction_limit = 32 * 1024;
const request_limit = 6 * (source_limit + instruction_limit + 2048);
const encoder = new TextEncoder();
const parameter_name = /^[A-Za-z_][A-Za-z_0-9]{0,63}$/;
const request_fields = new Set(['version', 'authoring_version', 'request_id', 'scope', 'parameters', 'viewport', 'source', 'instruction']);

function record(value: unknown): value is Record<string, unknown> {
    return !!value && typeof value === 'object' && !Array.isArray(value);
}

function bounded_text(value: unknown, bytes: number): value is string {
    return typeof value === 'string' && !!value.trim() && encoder.encode(value).length <= bytes;
}

function parse_request(value: unknown): ScreenEditRequest | undefined {
    if (!record(value) || Object.keys(value).some(key => !request_fields.has(key)) ||
        value.version !== 1 || value.authoring_version !== '0.1' ||
        !bounded_text(value.request_id, 128) || !/^[A-Za-z0-9._-]+$/.test(value.request_id) ||
        (value.scope !== 'current_version' && value.scope !== 'all_versions') ||
        !bounded_text(value.source, source_limit) || !bounded_text(value.instruction, instruction_limit) ||
        !record(value.parameters)) return;
    const parameters: Record<string, string> = Object.create(null);
    const entries = Object.entries(value.parameters);
    if (entries.length > 16 || (value.scope === 'current_version' && entries.length === 0)) return;
    for (const [name, argument] of entries) {
        if (!parameter_name.test(name) || typeof argument !== 'string' ||
            !argument.length || encoder.encode(argument).length > 64) return;
        parameters[name] = argument;
    }
    let viewport: ScreenAiPromptRequest['viewport'];
    if (value.viewport !== undefined) {
        const geometry = value.viewport;
        if (!record(geometry) || Object.keys(geometry).length !== 3 ||
            typeof geometry.width !== 'number' || typeof geometry.height !== 'number' ||
            !Number.isSafeInteger(geometry.width) || !Number.isSafeInteger(geometry.height) ||
            geometry.width < 1 || geometry.height < 1 ||
            (geometry.shape !== 'rect' && geometry.shape !== 'round')) return;
        viewport = { width: geometry.width, height: geometry.height, shape: geometry.shape };
    }
    return {
        ...(viewport ? { viewport } : {}),
        request_id: value.request_id, authoring_version: value.authoring_version, scope: value.scope,
        parameters, source: value.source, instruction: value.instruction,
    };
}

async function read_request(request: Request): Promise<ScreenEditRequest | undefined> {
    const reader = request.body?.getReader();
    if (!reader) return;
    const decoder = new TextDecoder('utf-8', { fatal: true });
    let text = '';
    let length = 0;
    try {
        for (;;) {
            const chunk = await reader.read();
            if (chunk.done) return parse_request(JSON.parse(text + decoder.decode()));
            length += chunk.value.length;
            if (length > request_limit) return;
            text += decoder.decode(chunk.value, { stream: true });
        }
    } catch {
        return;
    } finally {
        void reader.cancel().catch(() => undefined);
        reader.releaseLock();
    }
}

/** Wait for a provider reply or an aborted request, releasing the listener in both cases. */
function wait_for_provider(work: Promise<ProviderResult>, signal: AbortSignal): Promise<ProviderResult> {
    return new Promise(resolve => {
        const abort = () => resolve({ kind: 'unavailable' });
        if (signal.aborted) abort();
        else signal.addEventListener('abort', abort, { once: true });
        void work.then(result => {
            signal.removeEventListener('abort', abort);
            resolve(result);
        });
    });
}

/** Installs on one authorized HTTPS route. Keeps provider credentials and prompt assembly server-side. */
export function create_screen_edit_route(options: ScreenEditRouteOptions) {
    const active = new Set<string>();
    return async (request: Request): Promise<Response> => {
        const origin = request.headers.get('Origin');
        const headers = new Headers({ 'Cache-Control': 'no-store', Vary: 'Origin' });
        const error = (status: number, code: string, id?: string) =>
            Response.json({ version: 1, ...(id ? { request_id: id } : {}), error: { code } }, { status, headers });
        if (origin && !options.allowed_origins.has(origin)) return error(403, 'forbidden');
        if (origin) headers.set('Access-Control-Allow-Origin', origin);
        if (request.method === 'OPTIONS' && origin) {
            headers.set('Access-Control-Allow-Methods', 'POST');
            headers.set('Access-Control-Allow-Headers', 'Content-Type');
            return new Response(null, { status: 204, headers });
        }
        if (request.method !== 'POST') {
            headers.set('Allow', 'POST');
            return error(405, 'method');
        }
        if (request.headers.get('Content-Type')?.split(';')[0].trim().toLowerCase() !== 'application/json')
            return error(415, 'content_type');
        const admission = await options.admit(request).catch(() => 'denied');
        if (admission === 'capacity') return error(429, 'capacity');
        if (admission !== 'allowed') return error(403, 'forbidden');

        const edit = await read_request(request);
        if (!edit) return error(400, 'invalid_request');
        if (request.signal.aborted) return error(400, 'cancelled', edit.request_id);
        if (active.has(edit.request_id)) return error(409, 'duplicate_request', edit.request_id);
        let prompt: string;
        try { prompt = build_screen_edit_prompt(edit); }
        catch { return error(400, 'invalid_context', edit.request_id); }
        const signal = AbortSignal.any([request.signal, AbortSignal.timeout(29_000)]);
        active.add(edit.request_id);
        const work = Promise.resolve().then(() => signal.aborted
            ? { kind: 'unavailable' as const }
            : options.generate(prompt, signal))
            .catch(() => ({ kind: 'unavailable' as const }))
            .finally(() => active.delete(edit.request_id));
        const result = await wait_for_provider(work, signal);
        if (request.signal.aborted) return error(400, 'cancelled', edit.request_id);
        if (signal.aborted) return error(503, 'unavailable', edit.request_id);
        if (result.kind === 'capacity' || result.kind === 'unavailable') {
            const delay = result.retry_after_seconds;
            if (delay !== undefined && Number.isSafeInteger(delay) && delay > 0) {
                headers.set('Retry-After', String(Math.min(delay, 5)));
                if (origin) headers.set('Access-Control-Expose-Headers', 'Retry-After');
            }
            return error(result.kind === 'capacity' ? 429 : 503, result.kind, edit.request_id);
        }
        if (result.kind === 'rejected') return error(422, 'rejected', edit.request_id);
        if (result.kind !== 'candidate' || !bounded_text(result.yaml, source_limit) || result.yaml.trimStart().startsWith('```'))
            return error(422, 'invalid_candidate', edit.request_id);
        return Response.json({ version: 1, request_id: edit.request_id, yaml: result.yaml }, { headers });
    };
}
