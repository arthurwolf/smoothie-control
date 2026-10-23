import { expect, test } from 'bun:test';

const source = await Bun.file(new URL('./viewer.js', import.meta.url)).text();
const start = source.indexOf('function fluid_task_scenario_rows(');
if (start < 0) throw new Error('Viewer lacks the separate fluid-task scenario projection');
let end = source.indexOf('{', start), depth = 1;
while (depth && ++end < source.length) {
  if (source[end] === '{') depth++;
  if (source[end] === '}') depth--;
}
const project = new Function(`return (${source.slice(start, end + 1)});`)();
const document = await Bun.file(new URL('./cnc-fluid-analytical-scenarios.json', import.meta.url)).json();

test('all six existing tasks expose exactly nine unchanged analyst scenarios', () => {
  const original = structuredClone(document);
  let count = 0;
  for (const entry of document.task_entries) {
    const rows = project(document, entry.id);
    expect(rows).toHaveLength(9);
    for (const row of rows) {
      const index = ['low', 'reference', 'high'].indexOf(row.workload_case);
      expect(row.frequency).toBe(entry.frequency_by_profile[row.profile_id].low_reference_high_per_30_calendar_days[index]);
      expect(row.active_minutes).toEqual(entry.active_minutes_by_profile[row.profile_id].low_reference_high_ranges[index]);
      expect(row.panel_fraction).toBeNull();
      expect(row.screen_importance).toBeNull();
      count++;
    }
  }
  expect(count).toBe(54);
  expect(document).toEqual(original);
});

test('a missing document or unrelated task has no separate estimates', () => {
  expect(project(null, document.task_entries[0].id)).toEqual([]);
  expect(project(document, 'unrelated-task')).toEqual([]);
});

test('ambiguous task references and malformed estimates fail closed', () => {
  const id = document.task_entries[0].id;
  const duplicate = structuredClone(document);
  duplicate.task_entries.push(duplicate.task_entries[0]);
  expect(() => project(duplicate, id)).toThrow();
  for (const invalid of [null, true, -1, Infinity]) {
    const bad = structuredClone(document);
    bad.task_entries[0].frequency_by_profile.occasional.low_reference_high_per_30_calendar_days[0] = invalid;
    expect(() => project(bad, id)).toThrow();
  }
  const bad_range = structuredClone(document);
  bad_range.task_entries[0].active_minutes_by_profile.occasional.low_reference_high_ranges[0] = [8, 2];
  expect(() => project(bad_range, id)).toThrow();
});

test('zero is a valid authored frequency, while a missing profile is not zero', () => {
  const doc = structuredClone(document), id = doc.task_entries[0].id;
  doc.task_entries[0].frequency_by_profile.occasional.low_reference_high_per_30_calendar_days[0] = 0;
  expect(project(doc, id)[0].frequency).toBe(0);
  delete doc.task_entries[0].frequency_by_profile.occasional;
  expect(() => project(doc, id)).toThrow();
});
