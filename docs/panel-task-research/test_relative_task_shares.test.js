import { describe, expect, test } from 'bun:test';

// Exercise the viewer's pure calculation without opening the local document.
const source = await Bun.file(new URL('./viewer.js', import.meta.url)).text();
function load_viewer_function(name) {
  const start = source.indexOf(`function ${name}(`);
  if (start < 0) throw new Error(`The viewer does not implement ${name}`);
  let end = source.indexOf('{', start), depth = 1;
  while (depth && ++end < source.length) {
    if (source[end] === '{') depth++;
    if (source[end] === '}') depth--;
  }
  return new Function(`return (${source.slice(start, end + 1)});`)();
}
const relative_task_shares = load_viewer_function('relative_task_shares');
const reference_task_metrics = load_viewer_function('reference_task_metrics');

describe('relative task demand within a single phase', () => {
  test('uses only the coherent reference case and preserves missing inputs', () => {
    expect(reference_task_metrics({ frequency: [1, 2, 8], active_minutes: [1, 4, 9], panel_fraction: [0, 0.25, 1] }))
      .toEqual({ occurrences: 2, active_minutes: 8, ui_minutes: 2 });
    expect(reference_task_metrics({ frequency: [0, null, 8], active_minutes: [1, 4, 9], panel_fraction: [0, 0.25, 1] }))
      .toEqual({ occurrences: null, active_minutes: null, ui_minutes: null });
    expect(reference_task_metrics({ frequency: [1, 2, 8], active_minutes: [1, 4, 9] }))
      .toEqual({ occurrences: 2, active_minutes: 8, ui_minutes: null });
  });
  test('uses a separate denominator for occurrences, active work and UI attention', () => {
    const rows = [
      { occurrences: 2, active_minutes: 8, ui_minutes: 0 },
      { occurrences: 6, active_minutes: 12, ui_minutes: 3 },
      { occurrences: 0, active_minutes: 0, ui_minutes: 0 },
    ];
    const original = structuredClone(rows);
    const expected = [
      { occurrences: 0.25, active_minutes: 0.4, ui_minutes: 0 },
      { occurrences: 0.75, active_minutes: 0.6, ui_minutes: 1 },
      { occurrences: 0, active_minutes: 0, ui_minutes: 0 },
    ];
    relative_task_shares(rows).forEach((row, index) => {
      for (const field of Object.keys(expected[index])) expect(row[field]).toBeCloseTo(expected[index][field], 12);
    });
    expect(rows).toEqual(original);
  });

  test('keeps an all-zero horizon unknown rather than inventing a distribution', () => {
    expect(relative_task_shares([{ occurrences: 0, active_minutes: 0, ui_minutes: 0 }]))
      .toEqual([{ occurrences: null, active_minutes: null, ui_minutes: null }]);
    expect(relative_task_shares([])).toEqual([]);
  });

  test('does not normalize a partially unknown dimension as though it were complete', () => {
    expect(relative_task_shares([
      { occurrences: 1, active_minutes: 2, ui_minutes: 1 },
      { occurrences: null, active_minutes: 2, ui_minutes: 0 },
    ])).toEqual([
      { occurrences: null, active_minutes: 0.5, ui_minutes: 1 },
      { occurrences: null, active_minutes: 0.5, ui_minutes: 0 },
    ]);
  });

  test('does not turn invalid or overflowing inputs into misleading percentages', () => {
    for (const invalid of [NaN, Infinity, -1, undefined, true]) {
      expect(relative_task_shares([{ occurrences: invalid, active_minutes: 1, ui_minutes: 1 }])[0].occurrences)
        .toBeNull();
    }
    expect(relative_task_shares([
      { occurrences: 1e308, active_minutes: 1e308, ui_minutes: 1e308 },
      { occurrences: 1e308, active_minutes: 1e308, ui_minutes: 1e308 },
    ])).toEqual([
      { occurrences: 0.5, active_minutes: 0.5, ui_minutes: 0.5 },
      { occurrences: 0.5, active_minutes: 0.5, ui_minutes: 0.5 },
    ]);
  });
});


describe('conditional workload timeline boundaries', () => {
  test('reads coherent scalar receipts instead of reconstructing marginal envelopes', () => {
    expect(reference_task_metrics({
      frequency: [1, 100, 1000], active_minutes: [1, 100, 1000], panel_fraction: [0, 1, 1],
      reference_metrics: { occurrences: 3, active_minutes: 7, ui_minutes: 2 },
    })).toEqual({ occurrences: 3, active_minutes: 7, ui_minutes: 2 });
    expect(reference_task_metrics({ frequency: [1, 2, 3], active_minutes: [1, 2, 3],
      reference_metrics: { occurrences: 0, active_minutes: null, ui_minutes: -1 },
    })).toEqual({ occurrences: 0, active_minutes: null, ui_minutes: null });
  });

  test('does not mix canonical and alternative-world timelines for the same machine', () => {
    const select_timelines = load_viewer_function('select_hypothetical_timelines');
    const timelines = [
      { id: 'canonical', machine_id: 'waterjet', profile_id: 'occasional', phase: 'day-to-day' },
      { id: 'raw-source', machine_id: 'waterjet', profile_id: 'occasional', phase: 'day-to-day', source_model_id: 'raw' },
      { id: 'chosen', machine_id: 'waterjet', profile_id: 'occasional', phase: 'day-to-day', source_model_id: 'conditional', conditional_world_id: 'chosen-world' },
      { id: 'other-world', machine_id: 'waterjet', profile_id: 'occasional', phase: 'day-to-day', source_model_id: 'conditional', conditional_world_id: 'other-world' },
      { id: 'setup', machine_id: 'waterjet', profile_id: 'occasional', phase: 'setup', source_model_id: 'conditional', conditional_world_id: 'chosen-world' },
      { id: 'other-profile', machine_id: 'waterjet', profile_id: 'professional', phase: 'day-to-day', source_model_id: 'conditional', conditional_world_id: 'chosen-world' },
    ];
    const selected = { machine_id: 'waterjet', conditional_world_id: 'chosen-world' };
    expect(select_timelines(timelines, selected, 'steady-state', 'occasional').map(t => t.id)).toEqual(['chosen']);
    expect(select_timelines(timelines, selected, 'setup', 'occasional').map(t => t.id)).toEqual(['setup']);
    expect(select_timelines(timelines, { machine_id: 'waterjet' }, 'day-to-day', 'occasional').map(t => t.id)).toEqual(['canonical']);
    expect(select_timelines(timelines, selected, 'day-to-day', '').map(t => t.id)).toEqual(['chosen', 'other-profile']);
    expect(select_timelines(timelines, undefined, 'day-to-day', '')).toEqual([]);
  });
});
