import { expect, test } from 'bun:test';
import { create_screen_edit_route } from './route';
import { create_staging_handler } from './server';

const origin = 'https://panel.example';
const envelope = {
    version: 1, authoring_version: '0.1', request_id: 'fixture-42', scope: 'current_version',
    parameters: { axis: 'Z' }, source: 'id: fixture', instruction: 'Add a Z readout.',
};
const post = (body: object = envelope, from = origin) => new Request('https://generation.example/edit', {
    method: 'POST', headers: { Origin: from, 'Content-Type': 'application/json' }, body: JSON.stringify(body),
});

test('staging accepts the panel envelope from an allowed peer and caps submissions', async () => {
    const peer = '192.0.2.10';
    let calls = 0;
    const handle = create_staging_handler(new Set([peer]), new Set([origin]), async () => {
        ++calls;
        return { kind: 'candidate', yaml: 'id: fixture\n' };
    });
    const direct = () => new Request('https://generation.example/edit', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json', 'X-Forwarded-For': peer },
        body: JSON.stringify(envelope),
    });
    expect((await handle(direct(), '192.0.2.11')).status).toBe(403);
    expect((await handle(new Request('https://generation.example/other'), peer)).status).toBe(404);
    for (let submission = 0; submission < 6; submission++) {
        const response = await handle(direct(), peer);
        expect(response.status).toBe(200);
        expect(await response.json()).toMatchObject({ request_id: envelope.request_id, yaml: 'id: fixture\n' });
    }
    expect((await handle(direct(), peer)).status).toBe(429);
    expect(calls).toBe(6);
});

test('passes a versioned prompt to the provider and echoes the request identity', async () => {
    const route = create_screen_edit_route({
        allowed_origins: new Set([origin]),
        admit: async () => 'allowed',
        generate: async (prompt, signal) => {
            expect(signal.aborted).toBe(false);
            expect(prompt).toContain('<viewport><width>390</width><height>844</height><shape>rect</shape></viewport>');
            expect(prompt).toContain('<source>id: fixture</source>');
            expect(prompt).toContain('<parameter><name>axis</name><value>Z</value></parameter>');
            return { kind: 'candidate', yaml: 'id: fixture\n' };
        },
    });
    const response = await route(post({ ...envelope, viewport: { width: 390, height: 844, shape: 'rect' } }));
    expect(response.status).toBe(200);
    expect(response.headers.get('Access-Control-Allow-Origin')).toBe(origin);
    expect(response.headers.get('Cache-Control')).toBe('no-store');
    expect(await response.json()).toEqual({ version: 1, request_id: 'fixture-42', yaml: 'id: fixture\n' });
});

test('rejects unapproved origins and unknown fields before provider dispatch', async () => {
    let submissions = 0;
    const route = create_screen_edit_route({
        allowed_origins: new Set([origin]),
        admit: async () => 'allowed',
        generate: async () => { submissions++; return { kind: 'capacity' }; },
    });
    expect((await route(post(envelope, 'https://other.example'))).status).toBe(403);
    expect((await route(post({ ...envelope, telemetry: { x: 1 } }))).status).toBe(400);
    expect((await route(post({ ...envelope, parameters: {} }))).status).toBe(400);
    expect((await route(post({ ...envelope, viewport: { width: 390, height: 0, shape: 'round' } }))).status).toBe(400);
    expect((await route(post({ ...envelope, viewport: { width: 390, height: 844, shape: 'rect', telemetry: 1 } }))).status).toBe(400);
    expect(submissions).toBe(0);
    const capacity = await route(post());
    expect(capacity.status).toBe(429);
    expect(await capacity.json()).toEqual({ version: 1, request_id: 'fixture-42', error: { code: 'capacity' } });
});

test('only capacity and unavailability are represented as retryable provider failures', async () => {
    const route_for = (kind: 'unavailable' | 'rejected' | 'invalid' | 'candidate') => create_screen_edit_route({
        allowed_origins: new Set([origin]),
        admit: async () => 'allowed',
        generate: async () => kind === 'candidate' ? { kind, yaml: '```yaml\nid: fixture\n```' } : { kind },
    });
    expect((await route_for('unavailable')(post())).status).toBe(503);
    for (const kind of ['rejected', 'invalid', 'candidate'] as const)
        expect((await route_for(kind)(post())).status).toBe(422);
});

test('exposes a bounded retry delay to approved browser origins', async () => {
    for (const { delay, expected } of [
        { delay: 2, expected: '2' }, { delay: 90, expected: '5' },
        { delay: -1, expected: null }, { delay: 1.5, expected: null }, { delay: Infinity, expected: null },
    ]) {
        const route = create_screen_edit_route({
            allowed_origins: new Set([origin]),
            admit: async () => 'allowed',
            generate: async () => ({ kind: 'capacity', retry_after_seconds: delay }),
        });
        const response = await route(post());
        expect(response.status).toBe(429);
        expect(response.headers.get('Retry-After')).toBe(expected);
        expect(response.headers.get('Access-Control-Expose-Headers')).toBe(expected ? 'Retry-After' : null);
    }
});

test('cancellation returns promptly and an overlapping request ID cannot dispatch again', async () => {
    let complete!: () => void;
    let started!: () => void;
    const provider_started = new Promise<void>(resolve => { started = resolve; });
    const route = create_screen_edit_route({
        allowed_origins: new Set([origin]),
        admit: async () => 'allowed',
        generate: (_prompt, signal) => new Promise(resolve => {
            complete = () => {
                expect(signal.aborted).toBe(true);
                resolve({ kind: 'candidate', yaml: 'id: fixture\n' });
            };
            started();
        }),
    });
    const cancel = new AbortController();
    const active = route(new Request(post(), { signal: cancel.signal }));
    await provider_started;
    try {
        expect((await route(post())).status).toBe(409);
        cancel.abort();
        expect(await (await active).json()).toEqual({
            version: 1, request_id: 'fixture-42', error: { code: 'cancelled' },
        });
        expect((await route(post())).status).toBe(409);
    } finally {
        cancel.abort();
        complete();
    }
});
