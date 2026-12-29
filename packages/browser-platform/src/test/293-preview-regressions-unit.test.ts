import { expect, it } from 'bun:test';
import { ConstructionScope, ThemeRead } from '../composition/application_lifetime';
import { RASTER_TYPES, media_type_for, supports_raster } from '../content/media_types';
import { THEMES } from '../theme_catalogue';

it('should retire resources exactly once when one cleanup throws', () => {
    const stack = new ConstructionScope();
    const order: number[] = [];
    stack.push(() => { order.push(1); });
    stack.push(() => { order.push(2); throw new Error('test'); });
    stack.rollback();
    stack.rollback();
    expect(order).toEqual([2, 1]);
});
it('should retire pending theme loads on supersession and shutdown', () => {
    const reads = new ThemeRead();
    const first = reads.begin(), second = reads.begin();
    expect(first.aborted).toBe(true);
    expect(second.aborted).toBe(false);
    reads.cancel();
    expect(second.aborted).toBe(true);
});
it('should provide a unique installed asset for every selectable theme', async () => {
    expect(new Set(THEMES.map(theme => theme.id)).size).toBe(THEMES.length);
    for (const { id } of THEMES) expect(await Bun.file('themes/' + id + '.yaml').exists()).toBe(true);
});
it('should restrict packaged rasters to bounded formats', async () => {
    const source = await Bun.file('web/src/interface_sets.ts').text();
    const patterns = [...source.matchAll(/\*\.\{([^}]+)\}/g)].map(match => match[1]!.split(','));
    expect(patterns.length).toBeGreaterThan(0);
    for (const pattern of patterns) {
        for (const extension of Object.keys(RASTER_TYPES)) {
            expect(pattern).toContain(extension);
            expect(supports_raster(media_type_for('image.' + extension))).toBe(true);
        }
        for (const extension of ['webp', 'avif']) {
            expect(pattern).not.toContain(extension);
            expect(supports_raster(media_type_for('image.' + extension))).toBe(false);
        }
    }
});

it('should bound valid GIF and JPEG headers before decoding, rejecting other extensions without reads', async () => {
    const { AssetCache } = await import('../render/asset_cache');
    const gif = new Uint8Array([71,73,70,56,57,97,2,0,1,0]);
    const jpg = new Uint8Array([255,216,255,192,0,7,8,0,1,0,2]);
    const reads: string[] = [];
    const cache = new AssetCache({
        generation: () => 1,
        read: async (_id, path) => {
            reads.push(path);
            return { ok: true, value: path.endsWith('.gif') ? gif : jpg };
        },
    }, async () => ({width: 2, height: 1, close() {}}) as ImageBitmap,
    { createObjectURL: () => 'blob:test', revokeObjectURL() {} }, 8, () => undefined);
    try {
        for (const ext of ['gif', 'jpg', 'jpeg', 'avif', 'webp']) {
            const value = await cache.acquire({interface_id: 'test', path: 'image.' + ext});
            expect(value.ok).toBe(['gif', 'jpg', 'jpeg'].includes(ext));
            if (value.ok) value.value.release();
        }
        expect(reads).toEqual(['image.gif','image.jpg','image.jpeg']);
    } finally { cache.dispose(); }
});
