import { resolve } from 'node:path';
import { readFileSync } from 'node:fs';
import { contentFile, digest, readCatalogue } from './catalogue';
import { Reviews } from './reviews';
import { reviewDisplay, validDimensions } from '../src/review_displays';
import type { ReviewEvent, ReviewInput } from '../src/model';

const root = resolve(import.meta.dir, '../..');
const base = '/review/';
const reviews = new Reviews(process.env.REVIEW_DB ?? resolve(root, 'ui/.local/reviews.sqlite'));
const json = (body: unknown, status = 200) =>
    Response.json(body, { status, headers: { 'Cache-Control': 'no-store' } });
const metadata = ({ image, drawing, ...record }: ReviewEvent) => ({
    ...record, ...(image ? { image: base + 'api/evidence/' + record.id } : {}),
    ...(drawing ? { drawing: base + 'api/evidence/' + record.id + '?drawing=1' } : {}),
});
let catalogue = new Map(readCatalogue(root).map(screen => [screen.path, screen]));

function currentCommit(): string {
    const git = Bun.spawnSync(['git', 'rev-parse', 'HEAD'], { cwd: root });
    if (git.exitCode !== 0) throw new Error('Could not read the Smoothie Control commit.');
    return git.stdout.toString().trim();
}

function isImage(value: unknown): value is string {
    return typeof value === 'string' && value.length < 12_000_000 &&
        /^data:image\/(?:png|svg\+xml);base64,[A-Za-z0-9+/=]+$/.test(value);
}

Bun.serve({
    hostname: '127.0.0.1',
    port: Number(process.env.REVIEW_PORT ?? 18561),
    maxRequestBodySize: 24_000_000,
    async fetch(request) {
        const url = new URL(request.url);
        const route = url.pathname.slice(base.length);
        if (!url.pathname.startsWith(base)) return new Response('Not found', { status: 404 });
        try {
            if (route === 'api/city' || route.startsWith('api/city/')) return await (await import('./city')).cityRoute(route, request);
            if (route === 'api/transcribe' && request.method === 'POST') {
                const origin = request.headers.get('Origin');
                if (origin && new URL(origin).host !== url.host) return json({ error: 'Invalid origin' }, 403);
                const audio = await request.arrayBuffer();
                if (audio.byteLength > 2_000_000) return json({ error: 'Recording is too large.' }, 413);
                const endpoint = process.env.REVIEW_TRANSCRIPTION_URL;
                if (!endpoint) return json({ error: 'Local transcription is unavailable.' }, 503);
                const response = await fetch(endpoint, {
                    method: 'POST', body: audio, headers: { 'Content-Type': 'audio/webm' }, signal: AbortSignal.timeout(30000),
                });
                return new Response(response.body, { status: response.status, headers: { 'Content-Type': 'application/json' } });
            }
            if (route === 'api/catalogue' && request.method === 'GET') {
                catalogue = new Map(readCatalogue(root).map(screen => [screen.path, screen]));
                return json({ screens: [...catalogue.values()], events: reviews.list().map(metadata) });
            }
            if (route === 'api/content' && request.method === 'GET') {
                const screen = catalogue.get(url.searchParams.get('screen') ?? '');
                const path = screen && contentFile(root, screen.packageRoot, url.searchParams.get('path') ?? '');
                if (!path || !await Bun.file(path).exists()) return json({ error: 'Content file unavailable' }, 404);
                return new Response(Bun.file(path), { headers: { 'Cache-Control': 'no-store', 'X-Content-Type-Options': 'nosniff' } });
            }
            if (route === 'api/events' && request.method === 'POST') {
                const origin = request.headers.get('Origin');
                if (origin && new URL(origin).host !== url.host) return json({ error: 'Invalid origin' }, 403);
                const input = await request.json() as ReviewInput;
                const cachedScreen = catalogue.get(input.path);
                const screen = cachedScreen?.sourcePath
                    ? readCatalogue(root).find(item => item.path === input.path)
                    : cachedScreen;
                const layout = reviewDisplay(input.preset);
                if (!screen || !layout || !screen.presets.includes(layout.id)) return json({ error: 'Unknown screen or layout.' }, 400);
                if (input.dimensions !== undefined && (!input.dimensions || layout.id !== input.preset || !validDimensions(layout, input.dimensions)))
                    return json({ error: 'Invalid viewport dimensions for this layout.' }, 400);
                const sha256 = digest(readFileSync(resolve(root, screen.sourcePath ?? screen.path)));
                if (sha256 !== input.sha256) return json({ error: 'The screen changed. Reload the catalogue before saving feedback.' }, 409);
                if (input.verdict !== undefined && input.verdict !== 'good' && input.verdict !== 'bad' && input.verdict !== 'later')
                    return json({ error: 'Invalid verdict.' }, 400);
                if (input.scope !== undefined && input.scope !== 'screen' && input.scope !== 'cross-screen')
                    return json({ error: 'Invalid note scope.' }, 400);
                if (input.previewMode !== undefined && input.previewMode !== 'connected' && input.previewMode !== 'disconnected')
                    return json({ error: 'Invalid preview mode.' }, 400);
                if (input.sampleId !== undefined && (typeof input.sampleId !== 'string' || input.sampleId.length > 128))
                    return json({ error: 'Invalid sample identifier.' }, 400);
                if (input.visibleRoute !== undefined && (typeof input.visibleRoute !== 'string' || input.visibleRoute.length > 512))
                    return json({ error: 'Invalid preview route.' }, 400);
                if (input.note !== undefined && (typeof input.note !== 'string' || input.note.length > 20000))
                    return json({ error: 'Note must be 20,000 characters or fewer.' }, 400);
                if ((input.image !== undefined && !isImage(input.image)) || (input.drawing !== undefined && !isImage(input.drawing)))
                    return json({ error: 'Invalid or oversized image.' }, 400);
                if (!input.verdict && !input.note?.trim() && !input.drawing)
                    return json({ error: 'Enter a note, add a drawing or choose a verdict.' }, 400);
                const event: ReviewEvent = {
                    id: crypto.randomUUID(), at: new Date().toISOString(), path: screen.path,
                    sourcePath: screen.sourcePath,
                    preset: input.preset, sha256, commit: currentCommit(),
                    verdict: input.verdict, note: input.note?.trim(), scope: input.scope, visibleRoute: input.visibleRoute,
                    previewMode: input.previewMode, sampleId: input.sampleId, dimensions: input.dimensions,
                    image: input.image, drawing: input.drawing,
                };
                reviews.save(event);
                return json(metadata(event), 201);
            }
            if (route === 'api/export' && request.method === 'GET') {
                const encoder = new TextEncoder();
                const rows = reviews.exportRows();
                let first = true;
                const body = new ReadableStream<Uint8Array>({
                    start(controller) { controller.enqueue(encoder.encode('{"version":1,"events":[')); },
                    pull(controller) {
                        const row = rows.next();
                        if (row.done) {
                            controller.enqueue(encoder.encode(']}'));
                            controller.close();
                            return;
                        }
                        controller.enqueue(encoder.encode((first ? '' : ',') + row.value));
                        first = false;
                    },
                    cancel() { rows.return?.(); },
                });
                return new Response(body, {
                    headers: { 'Content-Type': 'application/json', 'Content-Disposition': 'attachment; filename="smoothie-screen-reviews.json"', 'Cache-Control': 'no-store' },
                });
            }
            if (route.startsWith('api/evidence/') && request.method === 'GET') {
                const id = route.slice('api/evidence/'.length);
                const attachment = reviews.evidence(id, url.searchParams.has('drawing'));
                if (!attachment) return json({ error: 'Evidence unavailable.' }, 404);
                const comma = attachment.indexOf(',');
                return new Response(Uint8Array.fromBase64(attachment.slice(comma + 1)), { headers: {
                    'Content-Type': attachment.slice(5, comma - 7), 'Content-Security-Policy': "default-src 'none'; img-src data:; style-src 'unsafe-inline'; sandbox",
                    'X-Content-Type-Options': 'nosniff',
                } });
            }
            if (request.method !== 'GET' || (route && !/^assets\/[\w.-]+$/.test(route)))
                return json({ error: 'Not found' }, 404);
            const file = Bun.file(resolve(root, 'ui/dist', route || 'index.html'));
            return await file.exists() ? new Response(file) : json({ error: 'Review UI build unavailable' }, 404);
        } catch (error) {
            return json({ error: error instanceof Error ? error.message : 'Review request failed.' }, 500);
        }
    },
});
