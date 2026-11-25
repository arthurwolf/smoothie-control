interface SourceLine {
    kind: 'context' | 'removed' | 'added';
    text: string;
}

/** Compare YAML by line, bounding the work for unusually large replacements. */
export function screen_ai_source_diff(original: string, candidate: string): SourceLine[] {
    const before = original.split('\n');
    const after = candidate.split('\n');
    const result: SourceLine[] = [];
    let start = 0;
    while (start < before.length && start < after.length && before[start] === after[start]) {
        result.push({kind: 'context', text: before[start++]!});
    }
    let end_before = before.length;
    let end_after = after.length;
    while (end_before > start && end_after > start && before[end_before - 1] === after[end_after - 1]) {
        end_before--;
        end_after--;
    }
    const rows = end_before - start + 1;
    const columns = end_after - start + 1;
    let row = 0;
    let column = 0;
    if (rows * columns <= 1_000_000) {
        const matches = new Uint32Array(rows * columns);
        for (let row = rows - 2; row >= 0; row--) {
            for (let column = columns - 2; column >= 0; column--) {
                const cell = row * columns + column;
                matches[cell] = before[start + row] === after[start + column]
                    ? 1 + matches[cell + columns + 1]!
                    : Math.max(matches[cell + columns]!, matches[cell + 1]!);
            }
        }
        while (row < rows - 1 && column < columns - 1) {
            const cell = row * columns + column;
            if (before[start + row] === after[start + column]) {
                result.push({kind: 'context', text: before[start + row++]!});
                column++;
            } else if (matches[cell + columns]! >= matches[cell + 1]!) {
                result.push({kind: 'removed', text: before[start + row++]!});
            } else {
                result.push({kind: 'added', text: after[start + column++]!});
            }
        }
    }
    for (const text of before.slice(start + row, end_before)) result.push({kind: 'removed', text});
    for (const text of after.slice(start + column, end_after)) result.push({kind: 'added', text});
    for (const text of before.slice(end_before)) result.push({kind: 'context', text});
    return result;
}
