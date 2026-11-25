import type { ProviderResult } from './route';

const chat_endpoint = 'https://ai-gateway.kilo.ai/api/v1/chat/completions';
const model = 'kilo-auto/free';
const max_response_bytes = 2 * 1024 * 1024;

interface KiloAutoOptions {
    /** Deployment adapter for the approved Money paid proxy pool. */
    readonly acquire_paid_proxy: (signal: AbortSignal) => Promise<string | undefined>;
    readonly fetch?: (url: string, init: RequestInit & { proxy: string }) => Promise<Response>;
}

async function read_reply(response: Response): Promise<unknown> {
    const reader = response.body?.getReader();
    if (!reader) return;
    const decoder = new TextDecoder('utf-8', { fatal: true });
    let text = '';
    let bytes = 0;
    try {
        for (;;) {
            const chunk = await reader.read();
            if (chunk.done) return JSON.parse(text + decoder.decode());
            bytes += chunk.value.byteLength;
            if (bytes > max_response_bytes) return;
            text += decoder.decode(chunk.value, { stream: true });
        }
    } finally {
        void reader.cancel().catch(() => {});
        reader.releaseLock();
    }
}

function object(value: unknown): Record<string, unknown> | undefined {
    return value && typeof value === 'object' && !Array.isArray(value)
        ? value as Record<string, unknown> : undefined;
}

function classify_status(status: unknown): ProviderResult {
    if (status === 429 || status === '429') return { kind: 'capacity' };
    if ([408, 500, 502, 503, 504].some(code => status === code || status === String(code)))
        return { kind: 'unavailable' };
    return { kind: 'rejected' };
}

/** Bun server adapter. A missing or invalid paid proxy prevents any outbound request. */
export function create_kilo_auto_provider(options: KiloAutoOptions) {
    const send = options.fetch ?? (typeof Bun === 'undefined' ? undefined : fetch);
    return async (prompt: string, signal: AbortSignal): Promise<ProviderResult> => {
        if (!send || signal.aborted) return { kind: 'unavailable' };
        let response: Response;
        try {
            const proxy_address = await options.acquire_paid_proxy(signal);
            if (!proxy_address || signal.aborted) return { kind: 'unavailable' };
            const proxy = new URL(proxy_address);
            if ((proxy.protocol !== 'http:' && proxy.protocol !== 'https:') ||
                proxy.pathname !== '/' || proxy.search || proxy.hash) return { kind: 'unavailable' };
            response = await send(chat_endpoint, {
                method: 'POST', proxy: proxy.href, signal, redirect: 'error', credentials: 'omit',
                headers: { 'Content-Type': 'application/json', Accept: 'application/json' },
                body: JSON.stringify({ model, stream: false, messages: [{ role: 'user', content: prompt }] }),
            });
        } catch {
            return { kind: 'unavailable' };
        }
        if (!response.ok) {
            void response.body?.cancel().catch(() => {});
            return classify_status(response.status);
        }
        try {
            const payload = object(await read_reply(response));
            if (signal.aborted) return { kind: 'unavailable' };
            if (!payload) return { kind: 'invalid' };
            if ('error' in payload) return classify_status(object(payload.error)?.code);
            const choices = payload.choices;
            const choice = Array.isArray(choices) && choices.length === 1 ? object(choices[0]) : undefined;
            const message = object(choice?.message);
            if (!choice || choice.finish_reason !== 'stop' || typeof message?.content !== 'string' ||
                !message.content.trim() || 'tool_calls' in message) return { kind: 'invalid' };
            return { kind: 'candidate', yaml: message.content };
        } catch {
            return { kind: signal.aborted ? 'unavailable' : 'invalid' };
        }
    };
}
