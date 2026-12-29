/** A patch in the original panel's coordinate system, independent of CSS scaling. */
export interface ChangeBox { x: number; y: number; width: number; height: number }

/** Compare the shapes of light lettering after compensating for small font-width differences. */
function similarLettering(box: ChangeBox, images: Uint8ClampedArray[], stride: number): boolean {
    const { width, height } = box;
    if (height > 36 || width < 6) return false;
    const masks = images.map(pixels => {
        let left = width, right = -1, count = 0;
        const ink = new Uint8Array(width * height);
        for (let y = 0; y < height; y++) {
            for (let x = 0; x < width; x++) {
                const i = ((box.y + y) * stride + box.x + x) * 4;
                if (pixels[i]! + pixels[i+1]! + pixels[i+2]! < 380) continue;
                ink[y * width + x] = 1;
                left = Math.min(left, x);
                right = Math.max(right, x);
                count++;
            }
        }
        return { ink, left, span: right - left + 1, count };
    });
    const a = masks[0]!, b = masks[1]!;
    if (Math.min(a.count, b.count) < 5 || Math.min(a.span, b.span) < Math.max(a.span, b.span) * .81 ||
        Math.abs(a.left - b.left) > Math.max(2, width * .1) || Math.max(a.count, b.count) > width * height * .7) return false;
    // Allow a one-pixel difference in glyph edges in either direction.
    return masks.every((source, side) => {
        const target = masks[1 - side]!;
        let misses = 0;
        for (let i = 0; i < source.ink.length; i++) {
            if (!source.ink[i]) continue;
            const y = Math.floor(i / width);
            const x = target.left + Math.floor((i % width - source.left + .5) * target.span / source.span);
            let near = false;
            for (let row = y - 1; row <= y + 1 && !near; row++) {
                const p = row * width + x;
                near = !!(target.ink[p] || (x && target.ink[p-1]) || (x+1 < width && target.ink[p+1]));
            }
            if (!near && ++misses > source.count * .095) return false;
        }
        return true;
    });
}

/** Group nearby changed glyphs while preserving gutters between controls. */
export function changedRegions(before: Uint8ClampedArray, after: Uint8ClampedArray, width: number, height: number): ChangeBox[] {
    if (before.length !== width * height * 4 || after.length !== before.length) throw Error('Mismatched panel images.');
    const patches: ChangeBox[] = [];
    // First group adjacent pixels into horizontal runs, then join nearby runs across rows.
    for (let y = 0; y < height; y++) {
        let start = -1, end = -1;
        for (let x = 0; x <= width; x++) {
            const p = 4 * (y * width + x);
            if (x < width && (Math.abs(before[p]! - after[p]!) >= 12 ||
                Math.abs(before[p+1]! - after[p+1]!) >= 12 ||
                Math.abs(before[p+2]! - after[p+2]!) >= 12 ||
                Math.abs(before[p+3]! - after[p+3]!) >= 12)) {
                if (start < 0) start = x;
                end = x;
            }
            if (start < 0 || (x < width && x - end <= Math.round(width / 30))) continue;
            const run = { x: start, y, width: end - start + 1, height: 1 };
            for (let j = patches.length - 1; j >= 0; j--) {
                const b = patches[j]!;
                if (b.y + b.height + 3 < y || b.x + b.width + 7 < run.x || run.x + run.width + 7 < b.x) continue;
                const right = Math.max(run.x + run.width, b.x + b.width);
                run.x = Math.min(run.x, b.x);
                run.y = Math.min(run.y, b.y);
                run.width = right - run.x;
                run.height = y - run.y + 1;
                patches.splice(j, 1);
            }
            patches.push(run);
            start = -1;
        }
    }
    const changes = patches.filter(box => !similarLettering(box, [before, after], width));
    return (changes.length ? changes : patches).map(b => {
        const x = Math.max(1, b.x - 4), y = Math.max(1, b.y - 3);
        return { x, y, width: Math.min(width - 1, b.x + b.width + 4) - x,
            height: Math.min(height - 1, b.y + b.height + 3) - y };
    });
}

/** Read the two already loaded same-origin PNGs once, at their native resolution. */
export function comparePanels(current: HTMLImageElement, proposal: HTMLImageElement): ChangeBox[] {
    const canvas = document.createElement('canvas');
    const width = canvas.width = current.naturalWidth;
    const height = canvas.height = current.naturalHeight;
    if (proposal.naturalWidth !== width || proposal.naturalHeight !== height) throw Error('Different panel sizes.');
    const ctx = canvas.getContext('2d', { willReadFrequently: true });
    if (!ctx) throw Error('Cannot read preview pixels.');
    function pixels(image: HTMLImageElement): Uint8ClampedArray {
        ctx!.clearRect(0, 0, width, height);
        ctx!.drawImage(image, 0, 0);
        return ctx!.getImageData(0, 0, width, height).data;
    }
    return changedRegions(pixels(current), pixels(proposal), width, height);
}
