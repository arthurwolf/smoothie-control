import type { DisplayPreset } from '@smoothie-control/browser-platform/displays';

interface PreviewLayout {
    readonly columns: number;
    readonly rows: number;
    readonly count: number;
}

const single: PreviewLayout = { columns: 1, rows: 1, count: 1 };

/** Maximize visible variants while keeping each close to the size of a single preview. */
export function fitPreviewLayout(width: number, height: number, display: DisplayPreset, variants: number): PreviewLayout {
    if (width <= 0 || height <= 0 || variants < 2) return single;
    const scale = (columns: number, rows: number) => {
        const cellWidth = (width - (columns - 1) * 10) / columns;
        const cellHeight = (height - (rows - 1) * 10) / rows;
        return Math.min((cellWidth - 24) / display.width, (cellHeight - 80) / display.height);
    };
    const fullSize = scale(1, 1);
    // Compare fitted scales, since panel sizes range from compact round displays to desktop and 4K.
    const minimum = Math.max(fullSize * 0.72, Math.min(fullSize, 250 / Math.min(display.width, display.height)));
    let best = single;
    let bestScale = 0;
    for (const [columns, rows] of [[2, 1], [1, 2], [3, 1], [1, 3], [2, 2]] as const) {
        const count = columns * rows;
        if (count > variants || count < best.count || width / columns < 240 || height / rows < 180) continue;
        const fitted = scale(columns, rows);
        if (fitted >= minimum && (count > best.count || fitted > bestScale)) {
            best = { columns, rows, count };
            bestScale = fitted;
        }
    }
    return best;
}
