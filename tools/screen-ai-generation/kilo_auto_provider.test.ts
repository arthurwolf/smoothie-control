import { expect, test } from 'bun:test';
import { create_kilo_auto_provider } from './kilo_auto_provider';

const proxy = 'http://fixture-proxy.invalid:8080/';
const prompt = '<screen-edit>fixture</screen-edit>';
const signal = new AbortController().signal;

test('posts only the pinned free model through the supplied paid proxy', async () => {
    const generate = create_kilo_auto_provider({
        acquire_paid_proxy: async () => proxy,
        fetch: async (url, request) => {
            expect(url).toBe('https://ai-gateway.kilo.ai/api/v1/chat/completions');
            expect(request.proxy).toBe(proxy);
            expect(request.signal).toBe(signal);
            expect(request.redirect).toBe('error');
            expect(JSON.parse(String(request.body))).toEqual({
                model: 'kilo-auto/free', stream: false, messages: [{ role: 'user', content: prompt }],
            });
            return Response.json({ choices: [{ finish_reason: 'stop', message: { content: 'id: fixture' } }] });
        },
    });
    expect(await generate(prompt, signal)).toEqual({ kind: 'candidate', yaml: 'id: fixture' });
});

test('refuses outbound requests without a usable proxy', async () => {
    let sent = 0;
    for (const address of [undefined, 'invalid', 'socks5://fixture-proxy.invalid:8080']) {
        const generate = create_kilo_auto_provider({
            acquire_paid_proxy: async () => address,
            fetch: async () => { sent++; return new Response(null, { status: 503 }); },
        });
        expect(await generate(prompt, signal)).toEqual({ kind: 'unavailable' });
    }
    expect(sent).toBe(0);
});

test('classifies over-capacity bodies and rejects truncated completions', async () => {
    const selections = [
        [Response.json({ error: { code: 429 } }), 'capacity'],
        [new Response(null, { status: 503 }), 'unavailable'],
        [Response.json({ choices: [{ finish_reason: 'length', message: { content: 'id: fixture' } }] }), 'invalid'],
    ] as const;
    for (const [response, kind] of selections) {
        const generate = create_kilo_auto_provider({
            acquire_paid_proxy: async () => proxy, fetch: async () => response,
        });
        expect(await generate(prompt, signal)).toEqual({ kind });
    }
});
