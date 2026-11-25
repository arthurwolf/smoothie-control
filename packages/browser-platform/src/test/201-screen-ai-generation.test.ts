import { expect, test } from 'bun:test';
import { create_screen_ai_generator } from '../content/screen_ai_generation';
import type { ScreenAiEditAttempt, ScreenAiEditTarget } from '@smoothie-control/core';

const target: ScreenAiEditTarget = {
    kind: 'open_screen_ai_editor', session_id: 1, screen_instance_id: 2, interface_id: 'local-interface',
    path: 'private/local-path.yaml', content_sha256: 'local-digest', parameters: { axis: 'Z' },
};
const attempt: ScreenAiEditAttempt = {
    sequence: 1, scope: 'current_version', instruction: 'Add an axis readout.',
    input: new TextEncoder().encode('id: axis'),
};

const endpoint_options = {
    primary: new URL('https://primary.invalid/edit'),
    fallback: new URL('https://alternate.invalid/edit'),
    max_source_bytes: 1024, request_id: () => 'fixture-request',
};

test('capacity sends the same bounded request to the configured alternate service', async () => {
    const sent: { host: string; body: string }[] = [];
    const generate = create_screen_ai_generator({
        ...endpoint_options, may_send: () => true,
        fetch: async (url, init) => {
            sent.push({ host: url.host, body: String(init.body) });
            return sent.length === 1 ? new Response(null, { status: 429 })
                : Response.json({ version: 1, request_id: 'fixture-request', yaml: 'id: updated' });
        },
    });
    const result = await generate(target, attempt, new AbortController().signal);
    expect(result.ok && new TextDecoder().decode(result.value)).toBe('id: updated');
    expect(sent.map(entry => entry.host)).toEqual(['primary.invalid', 'alternate.invalid']);
    expect(sent[1]?.body).toBe(sent[0]?.body);
    expect(sent[0]?.body).not.toContain('private/local-path.yaml');
    expect(sent[0]?.body).not.toContain('local-interface');
    expect(JSON.parse(sent[0]?.body ?? '{}').parameters).toEqual({ axis: 'Z' });
});

test('authentication rejection and denied fallback only contact the primary service', async () => {
    for (const status of [401, 503]) {
        const sent: string[] = [];
        const generate = create_screen_ai_generator({
            ...endpoint_options, may_send: (_target, _source, _instruction, fallback) => status === 401 || !fallback,
            fetch: async url => { sent.push(url.host); return new Response(null, { status }); },
        });
        const result = await generate(target, attempt, new AbortController().signal);
        expect(result.ok).toBe(false);
        expect(sent).toEqual(['primary.invalid']);
    }
});

test('an outage or correlated capacity error permits exactly one fallback attempt', async () => {
    const cases = [
        () => new Response(null, {status: 503}),
        () => Response.json({version: 1, request_id: 'fixture-request', error: {code: 'capacity'}}),
        () => { throw new TypeError('Network connection unavailable'); },
    ];
    for (const primary_reply of cases) {
        const sent: string[] = [];
        const generate = create_screen_ai_generator({
            ...endpoint_options, may_send: () => true,
            fetch: async url => {
                sent.push(url.host);
                return sent.length === 1 ? primary_reply() : new Response(null, {status: 503});
            },
        });
        const result = await generate(target, attempt, new AbortController().signal);
        expect(!result.ok && result.error.code).toBe('generation_unavailable');
        expect(sent).toEqual(['primary.invalid', 'alternate.invalid']);
    }
});

test('an error belonging to another request cannot trigger fallback', async () => {
    const sent: string[] = [];
    const generate = create_screen_ai_generator({
        ...endpoint_options, may_send: () => true,
        fetch: async url => {
            sent.push(url.host);
            return Response.json({version: 1, request_id: 'previous-request', error: {code: 'capacity'}});
        },
    });
    const result = await generate(target, attempt, new AbortController().signal);
    expect(!result.ok && result.error.code).toBe('generation_invalid');
    expect(sent).toEqual(['primary.invalid']);
});

test('ambiguous successful response cannot trigger fallback', async () => {
    const sent: string[] = [];
    const generate = create_screen_ai_generator({
        ...endpoint_options, may_send: () => true,
        fetch: async url => {
            sent.push(url.host);
            return Response.json({ version: 1, request_id: 'fixture-request', yaml: 'id: updated', error: { code: 'capacity' } });
        },
    });
    const result = await generate(target, attempt, new AbortController().signal);
    expect(result.ok).toBe(false);
    if (!result.ok) expect(result.error.code).toBe('generation_invalid');
    expect(sent).toEqual(['primary.invalid']);
});

test('redirects neither forward the source nor authorize fallback', async () => {
    const sent: string[] = [];
    const generate = create_screen_ai_generator({
        ...endpoint_options, may_send: () => true,
        fetch: async (url, init) => {
            sent.push(url.host);
            expect(init.redirect).toBe('manual');
            return Response.redirect('https://unexpected.invalid/edit', 307);
        },
    });
    const result = await generate(target, attempt, new AbortController().signal);
    expect(!result.ok && result.error.code).toBe('generation_rejected');
    expect(sent).toEqual(['primary.invalid']);
});

test('cancellation while waiting for fallback prevents the alternate request', async () => {
    const controller = new AbortController();
    const sent: string[] = [];
    const generate = create_screen_ai_generator({
        ...endpoint_options, may_send: () => true,
        fetch: async url => {
            sent.push(url.host);
            setTimeout(() => controller.abort(), 0);
            return new Response(null, { status: 503, headers: { 'Retry-After': '4' } });
        },
    });
    const result = await generate(target, attempt, controller.signal);
    expect(result.ok).toBe(false);
    if (!result.ok) expect(result.error.code).toBe('cancelled');
    expect(sent).toEqual(['primary.invalid']);
});
