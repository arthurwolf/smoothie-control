import { Database } from 'bun:sqlite';
import { mkdirSync } from 'node:fs';
import { dirname } from 'node:path';
import type { ReviewEvent } from '../src/model';

export class Reviews {
    private readonly database: Database;

    constructor(path: string) {
        mkdirSync(dirname(path), { recursive: true });
        this.database = new Database(path, { create: true, strict: true });
        this.database.run('PRAGMA journal_mode = WAL');
        this.database.run('CREATE TABLE IF NOT EXISTS reviews (id TEXT PRIMARY KEY, payload TEXT NOT NULL, image TEXT, drawing TEXT)');
    }

    list(): ReviewEvent[] {
        return this.database.query<{ payload: string; has_image: number; has_drawing: number }, []>(
            'SELECT payload, image IS NOT NULL AS has_image, drawing IS NOT NULL AS has_drawing FROM reviews ORDER BY rowid',
        ).all().map(row => ({
            ...JSON.parse(row.payload) as ReviewEvent,
            image: row.has_image ? 'present' : undefined,
            drawing: row.has_drawing ? 'present' : undefined,
        }));
    }

    evidence(id: string, drawing: boolean): string | undefined {
        const row = this.database.query<{ image: string | null; drawing: string | null }, [string]>(
            'SELECT image, drawing FROM reviews WHERE id = ?',
        ).get(id);
        return (drawing ? row?.drawing : row?.image) ?? undefined;
    }

    *exportRows(): IterableIterator<string> {
        const rows = this.database.query<{ payload: string; image: string | null; drawing: string | null }, []>(
            'SELECT payload, image, drawing FROM reviews ORDER BY rowid',
        ).iterate();
        for (const { payload, image, drawing } of rows) {
            yield JSON.stringify({ ...JSON.parse(payload), image: image ?? undefined, drawing: drawing ?? undefined });
        }
    }

    save({ image, drawing, ...event }: ReviewEvent): void {
        this.database.run('INSERT INTO reviews (id, payload, image, drawing) VALUES (?, ?, ?, ?)',
            [event.id, JSON.stringify(event), image ?? null, drawing ?? null]);
    }
}
