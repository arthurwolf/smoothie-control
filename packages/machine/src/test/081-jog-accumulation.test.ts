import { expect, it } from 'bun:test';
import { completions, harness, writes } from './harness';

function answer_polls(h: ReturnType<typeof harness>, channel: ReturnType<ReturnType<typeof harness>['open']>, first: ReturnType<ReturnType<typeof harness>['send']>, status_line: string, now: number) {
  const replies: Record<string, string> = { '$G\n': '[GC:G21]\nok\n', 'get status\n': `${status_line}\nok\n`, 'M114\n': 'X:1\nok\n', 'M105\n': 'ok\n', 'M119\n': 'X_min:0\nok\n', 'G28.6\n': 'X:1\nok\n', 'M27\n': 'Not SD printing\nok\n' };
  let effects = first;
  for (let turn = 0; turn < 12; turn++) { const commands = writes(effects); if (!commands.length) break; effects = h.data(channel, replies[commands[0]!] ?? 'ok\n', now); }
}

function connected_idle() {
  const h = harness();
  const channel = h.open();
  let effects = h.send(2, { kind: 'refresh_status' }, 10);
  const replies: Record<string, string> = { '$G\n': '[GC:G21]\nok\n', 'get status\n': 'Idle|WPos:1,0,0|MPos:1,0,0\nok\n', 'M114\n': 'X:1\nok\n', 'M105\n': 'ok\n', 'M119\n': 'X_min:0\nok\n', 'G28.6\n': 'X:1\nok\n', 'M27\n': 'Not SD printing\nok\n' };
  for (let turn = 0; turn < 12; turn++) { const commands = writes(effects); if (!commands.length) break; effects = h.data(channel, replies[commands[0]!] ?? 'ok\n', 10); }
  return { h, channel };
}

it('accepts a second jog while the first motion is still running and keeps the machine in Jog until a status says otherwise', () => {
  const { h, channel } = connected_idle();
  expect(writes(h.send(3, { kind: 'jog', axis: 'linear', delta: 10, feed_rate: 300 }, 11)).join('')).toContain('$J');
  h.data(channel, 'ok\n', 12);
  expect((h.service as any).telemetry.snapshot.machine_state).toBe('Jog');
  const second = h.send(4, { kind: 'jog', axis: 'linear', delta: 10, feed_rate: 300 }, 13);
  expect(writes(second).join('')).toContain('$J');
  expect(completions(second).some(c => !c.result.ok)).toBe(false);
});

it('treats the Run the controller reports for our own jog as Jog, so the next jog is accepted until Idle ends it', () => {
  const { h, channel } = connected_idle();
  const state = () => (h.service as any).telemetry.snapshot.machine_state;
  h.send(3, { kind: 'jog', axis: 'linear', delta: 10, feed_rate: 300 }, 11);
  h.data(channel, 'ok\n', 12);
  answer_polls(h, channel, h.send(4, { kind: 'refresh_status' }, 20), 'Run|WPos:1,0,0|MPos:1,0,0', 21);
  expect(state()).toBe('Jog');
  const second = h.send(5, { kind: 'jog', axis: 'linear', delta: 10, feed_rate: 300 }, 22);
  expect(writes(second).join('')).toContain('$J');
  h.data(channel, 'ok\n', 23);
  answer_polls(h, channel, h.send(6, { kind: 'refresh_status' }, 30), 'Idle|WPos:21,0,0|MPos:21,0,0', 31);
  expect(state()).toBe('Idle');
  answer_polls(h, channel, h.send(7, { kind: 'refresh_status' }, 40), 'Run|WPos:21,0,0|MPos:21,0,0', 41);
  expect(state()).toBe('Run');
  expect(writes(h.send(8, { kind: 'jog', axis: 'linear', delta: 10, feed_rate: 300 }, 42)).join('')).not.toContain('$J');
});

it('still refuses a jog while the controller reports Run, Hold or Alarm', () => {
  for (const state of ['Run', 'Hold', 'Alarm']) {
    const fresh = connected_idle();
    const sent = fresh.h.send(5, { kind: 'refresh_status' }, 30);
    let effects = sent;
    for (let turn = 0; turn < 12; turn++) { const commands = writes(effects); if (!commands.length) break; effects = fresh.h.data(fresh.channel, commands[0] === 'get status\n' ? `${state}|WPos:1,0,0|MPos:1,0,0\nok\n` : commands[0] === '$G\n' ? '[GC:G21]\nok\n' : 'ok\n', 30); }
    const jog = fresh.h.send(6, { kind: 'jog', axis: 'linear', delta: 10, feed_rate: 300 }, 31);
    expect(writes(jog).join('')).not.toContain('$J');
  }
});
