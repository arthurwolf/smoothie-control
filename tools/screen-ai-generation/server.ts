import { isIP } from 'node:net';
import { create_kilo_auto_provider } from './kilo_auto_provider';
import { create_screen_edit_route, type ProviderResult } from './route';

export function create_staging_handler(
    clients: ReadonlySet<string>,
    allowed_origins: ReadonlySet<string>,
    generate: (prompt: string, signal: AbortSignal) => Promise<ProviderResult>,
) {
    let window_end = 0;
    let submissions = 0;
    const edit = create_screen_edit_route({
        allowed_origins,
        admit: async () => {
            const now = Date.now();
            if (now >= window_end) {
                window_end = now + 60_000;
                submissions = 0;
            }
            return submissions++ < 6 ? 'allowed' : 'capacity';
        },
        generate,
    });
    return async (request: Request, client_ip: string | undefined) => {
        if (!client_ip || !clients.has(client_ip)) return new Response(null, { status: 403 });
        if (new URL(request.url).pathname !== '/edit') return new Response(null, { status: 404 });
        return edit(request);
    };
}

function required(name: string): string {
    const value = Bun.env[name]?.trim();
    if (!value) throw new Error(`Missing ${name}`);
    return value;
}

if (import.meta.main) {
    const hostname = required('SCREEN_EDIT_BIND');
    const port = Number(required('SCREEN_EDIT_PORT'));
    const clients = new Set(required('SCREEN_EDIT_CLIENT_IPS').split(',').map(ip => ip.trim()));
    if (!isIP(hostname) || [...clients].some(ip => !isIP(ip)) ||
        !Number.isInteger(port) || port < 1 || port > 65535) {
        throw new Error('Invalid screen-edit listener or client address');
    }
    const allowed_origins = new Set(Bun.env.SCREEN_EDIT_BROWSER_ORIGINS?.split(',').map(origin => origin.trim()) ?? []);
    const proxy = required('SCREEN_EDIT_APPROVED_PAID_PROXY');
    const generate = create_kilo_auto_provider({ acquire_paid_proxy: async () => proxy });
    const handle = create_staging_handler(clients, allowed_origins, generate);
    Bun.serve({
        hostname,
        port,
        maxRequestBodySize: 2 * 1024 * 1024,
        tls: {
            cert: Bun.file(required('SCREEN_EDIT_TLS_CERT')),
            key: Bun.file(required('SCREEN_EDIT_TLS_KEY')),
        },
        async fetch(request, server) {
            server.timeout(request, 45);
            return handle(request, server.requestIP(request)?.address);
        },
    });
    console.log('Screen-edit staging listener started');
}
