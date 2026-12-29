import { MongoClient } from 'mongodb';
import type { CityCase, CityEvent, CityNote } from '../src/services/city';

interface StoredCase extends CityCase { _id: string; release: string; assets: Record<string, Uint8Array> }
interface StoredEvent extends CityEvent { _id: string }
const client = new MongoClient(process.env.REVIEW_MONGO_URI ?? 'mongodb://127.0.0.1:27017', {
    serverSelectionTimeoutMS: 4000, promoteBuffers: true,
});
const db = client.db(process.env.REVIEW_MONGO_DB ?? 'smoothie_control_review');
const cases = db.collection<StoredCase>('city_cases');
const events = db.collection<StoredEvent>('city_events');
const versions = db.collection<{ _id: string; release: string }>('city_versions');

/** Only accept feedback tied to one published size and revision. */
function valid(value: unknown): value is CityNote {
    if (!value || typeof value !== 'object') return false;
    const { id, key, release, verdict, note } = value as CityNote;
    return typeof id === 'string' && /^[a-f0-9-]{36}$/.test(id) &&
        typeof key === 'string' && /^\d{3}-\d+x\d+$/.test(key) &&
        typeof release === 'string' && /^[a-f0-9]{64}$/.test(release) &&
        typeof note === 'string' && note.length <= 20000 && Boolean(note.trim() || verdict) &&
        (verdict === undefined || verdict === 'bad' || verdict === 'good' || verdict === 'later');
}

/** Keep City snapshots and verdicts separate from live YAML review counts. */
export async function cityRoute(route: string, request: Request): Promise<Response> {
    const json = (body: unknown, status = 200) => Response.json(body, { status, headers: { 'Cache-Control': 'no-store' } });
    const asset = /^api\/city\/([a-f0-9]{64}\/\d{3}-\d+x\d+)\/(current|proposal|step[123])$/.exec(route);
    if (asset && request.method === 'GET') {
        const name = asset[2]!;
        const row = await cases.findOne({ _id: asset[1]! }, { projection: { ['assets.' + name]: 1 } });
        const bytes = row?.assets[name];
        return bytes ? new Response(new Uint8Array(bytes), { headers: {
            'Content-Type': 'image/png', 'Cache-Control': 'private,max-age=31536000,immutable',
        } }) : json({ error: 'Preview missing.' }, 404);
    }
    const current = await versions.findOne({ _id: 'current' });
    if (!current) return json({ error: 'No City report has been imported.' }, 404);
    const { release } = current;
    if (request.method === 'GET' && (route === 'api/city' || route === 'api/city/export')) {
        const data = {
            release,
            cases: await cases.find({ release }, { projection: { assets: 0, release: 0, _id: 0 } }).sort({ key: 1 }).toArray(),
            events: await events.find({ release }, { projection: { _id: 0 } }).sort({ at: 1 }).toArray(),
        };
        const result = json(data);
        if (route.endsWith('/export')) result.headers.set('Content-Disposition', 'attachment; filename="city-feedback.json"');
        return result;
    }
    if (request.method !== 'POST' || route !== 'api/city') return json({ error: 'Unknown City route.' }, 404);
    const origin = request.headers.get('origin');
    if (origin && new URL(origin).host !== new URL(request.url).host) return json({ error: 'Invalid origin.' }, 403);
    const input: unknown = await request.json().catch(() => null);
    if (!valid(input)) return json({ error: 'Invalid City feedback.' }, 400);
    const { id, key, note, verdict } = input;
    if (input.release !== release || !await cases.findOne({ _id: release + '/' + key }, { projection: { _id: 1 } }))
        return json({ error: 'This comparison changed. Copy your note and reload.' }, 409);
    const event: CityEvent = { id, key, note: note.trim(), release, at: new Date().toISOString(), ...(verdict ? { verdict } : {}) };
    const saved = await events.findOneAndUpdate({ _id: id }, { $setOnInsert: event },
        { upsert: true, returnDocument: 'after', projection: { _id: 0 } });
    if (!saved || saved.release !== release || saved.key !== key || saved.note !== event.note || saved.verdict !== verdict)
        return json({ error: 'Submission already used.' }, 409);
    return json(saved, 201);
}
