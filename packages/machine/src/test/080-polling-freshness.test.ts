import { expect, test } from 'bun:test';
import { PollingScheduler } from '../polling_scheduler';
import { config, harness, writes } from './harness';

const KINDS = ['status', 'position', 'temperature', 'endstops', 'homing', 'job_progress', 'job_time'];

test('the scheduler visits every query kind in turn', () => {
  const scheduler = new PollingScheduler();
  const order: string[] = [];
  for (let now = 1000; now <= 14000; now += 1000) order.push(scheduler.due(now, 1000, KINDS)!);
  expect(order.slice(0, 7)).toEqual(KINDS);
  expect(order.slice(7, 14)).toEqual(KINDS);
});

test('the service polls fast enough that every query kind refreshes inside the stale window', () => {
  const stale_after_ms = 5000;
  const base = config();
  const h = harness({ ...base, telemetry_policy: { stale_after_ms, poll_interval_ms: 1000 } });
  const channel = h.open();
  const replies: Record<string, string> = { '$G\n': '[GC:G21]\nok\n', 'get status\n': 'Idle|WPos:1,0,0|MPos:1,0,0\nok\n', 'M114\n': 'X:1\nok\n', 'M105\n': 'ok\n', 'M119\n': 'X_min:0\nok\n', 'G28.6\n': 'X:1\nok\n', 'M27\n': 'Not SD printing\nok\n' };
  const seen: Record<string, number[]> = {};
  for (let now = 100; now <= 60000; now += 100) {
    let effects = h.dispatch({ kind: 'tick', now_ms: now });
    for (let turn = 0; turn < 12; turn++) {
      const commands = writes(effects);
      if (!commands.length) break;
      for (const command of commands) (seen[command] ??= []).push(now);
      effects = h.data(channel, replies[commands[0]!] ?? 'ok\n', now);
    }
  }
  const polled = Object.keys(seen).filter(command => command !== '$G\n');
  expect(polled).toContain('get status\n');
  expect(polled.length).toBeGreaterThanOrEqual(4);
  for (const command of polled) {
    const times = seen[command]!;
    expect(times.length).toBeGreaterThan(3);
    const gaps = times.slice(1).map((time, index) => time - times[index]!);
    expect(Math.max(...gaps)).toBeLessThan(stale_after_ms);
  }
});

test('v2 halts suppress lock-generating polls until the next clear status', () => {
  const h = harness({...config(),telemetry_policy:{poll_interval_ms:10,stale_after_ms:5000}});
  const channel = h.open();
  h.data(channel,'ALARM: Probe fail\n',2);
  const normal = ['$G\n','M114\n','M105\n','M119\n','G28.6\n','M27\n'];
  for (const [slot,command] of [...normal.slice(0,4),...normal.slice(0,4),...normal].entries()) {
    const now = 20 + slot * 20;
    let effects=h.dispatch({kind:'tick',now_ms:now});
    if (command === 'M114\n') {
      expect(writes(effects)).toEqual(['$G\n']);
      effects=h.data(channel,'[GC:G21]\nok\n',now);
    }
    expect(writes(effects)).toEqual([command]);
    if (command === '$G\n') {
      expect(writes(h.data(channel,'[GC:G21]\nok\n',now))).toEqual(['get status\n']);
      h.data(channel,(slot<8?'Alarm':'Idle')+'|MPos:1,0,0|WPos:1,0,0\nok\n',now);
    } else h.data(channel,'ok\n',now);
  }
});
