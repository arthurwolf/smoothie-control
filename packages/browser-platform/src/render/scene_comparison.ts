// External
import type { RenderNode } from '@smoothie-control/contracts';

/** Compare the engine's immutable JSON values without serializing an entire
 * canvas or list for each frame. Reject deep values early and repaint them. */
function same_value(left: unknown, right: unknown, depth: number, ignore_focus = false): boolean {
    if (left === right) return true;
    if (!depth || left === null || right === null || typeof left !== 'object' || typeof right !== 'object') return false;
    if (Array.isArray(left)) {
        if (!Array.isArray(right) || left.length !== right.length) return false;
        for (let index = 0; index < left.length; ++index) {
            if (!same_value(left[index], right[index], depth - 1)) return false;
        }
        return true;
    }
    if (Array.isArray(right)) return false;
    const a = left as Readonly<Record<string, unknown>>;
    const b = right as Readonly<Record<string, unknown>>;
    for (const key in a) {
        if (ignore_focus && key === 'focused') continue;
        if (!same_value(a[key], b[key], depth - 1)) return false;
    }
    for (const key in b) {
        if (!Object.hasOwn(a, key)) return false;
    }
    return true;
}

/** Focus is painted separately by the accessibility bridge. Only suppress
 * that field on the interaction record, never in the control's own data. */
export function same_node_paint(previous: RenderNode, next: RenderNode): boolean {
    if (previous === next) return true;
    for (const name in previous) {
        const key = name as keyof RenderNode;
        if (!same_value(previous[key], next[key], 16, key === 'interaction')) return false;
    }
    for (const name in next) {
        if (!Object.hasOwn(previous, name)) return false;
    }
    return true;
}
