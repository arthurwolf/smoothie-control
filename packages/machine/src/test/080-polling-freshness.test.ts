import { expect, test } from 'bun:test';
import { PollingScheduler } from '../polling_scheduler';

const KINDS = ['status', 'position', 'temperature', 'endstops', 'homing', 'job_progress', 'job_time'];
const STALE_AFTER_MS = 5000;

test('status and position are refreshed well inside the stale window while the other queries still rotate', () => {
  const scheduler = new PollingScheduler();
  const seen: Record<string, number[]> = {};
  for (let now = 1000; now <= 60000; now += 1000) {
    const kind = scheduler.due(now, 1000, KINDS);
    if (kind) (seen[kind] ??= []).push(now);
  }
  for (const critical of ['status', 'position']) {
    const times = seen[critical]!;
    const gaps = times.slice(1).map((time, index) => time - times[index]!);
    expect(Math.max(...gaps)).toBeLessThan(STALE_AFTER_MS);
  }
  for (const kind of KINDS) expect(seen[kind]?.length ?? 0).toBeGreaterThan(2);
});
