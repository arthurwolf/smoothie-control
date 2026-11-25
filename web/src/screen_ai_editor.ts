// External
import { create_screen_ai_generator, type BrowserScreenAiEditor } from '@smoothie-control/browser-platform';
import { DEFAULT_LIMITS } from '@smoothie-control/contracts';
// Ours
import registry_url from '../../contracts/components/out/component-registry.screg?url';

export type WebScreenAiSession = Parameters<BrowserScreenAiEditor['show']>[0] & {
    readonly primary: string;
    readonly fallback?: string;
    approve(fallback: boolean): void;
};

/** Read a configured service address without disabling the rest of the application on a typo. */
function service_url(value: string | undefined): URL | undefined {
    if (!value || !URL.canParse(value)) return undefined;
    const url = new URL(value);
    return url.protocol === 'https:' && !url.username && !url.password ? url : undefined;
}

/** Compose configured service routes with per-session disclosure approval. */
export function web_screen_ai_editor(show: (session: WebScreenAiSession) => void): BrowserScreenAiEditor | undefined {
    const primary = service_url(import.meta.env.VITE_SCREEN_AI_PRIMARY);
    if (!primary) return undefined;
    const alternate = service_url(import.meta.env.VITE_SCREEN_AI_FALLBACK);
    const fallback = alternate?.origin === primary.origin ? undefined : alternate;
    let allowed: { target: WebScreenAiSession['target']; fallback: boolean } | undefined;
    let registry_digest: Uint8Array | undefined;
    return {
        async registry_sha256() {
            if (registry_digest) return registry_digest;
            const response = await fetch(registry_url);
            if (!response.ok) throw new Error('Component registry unavailable');
            registry_digest = new Uint8Array(await crypto.subtle.digest('SHA-256', await response.arrayBuffer()));
            return registry_digest;
        },
        generate: create_screen_ai_generator({
            primary, fallback, fetch: (url, init) => fetch(url, init), request_id: () => crypto.randomUUID(),
            max_source_bytes: DEFAULT_LIMITS.max_document_bytes,
            may_send: (target, _source, _instruction, alternate) => allowed?.target === target && (!alternate || allowed.fallback),
        }),
        show(session) {
            allowed = undefined;
            show({
                ...session, primary: primary.origin, ...(fallback ? { fallback: fallback.origin } : {}),
                approve: allow_fallback => { allowed = { target: session.target, fallback: allow_fallback }; },
            });
        },
    };
}
