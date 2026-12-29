import { expect, it } from 'bun:test';
import { is_alarm_frame, is_system_priority_frame } from '../composition/alarm_frame';

it('requires the complete alarm frame before suspending host UI', () => {
 const ids = ['~alarm.backdrop', '~alarm.panel', '~alarm.title', '~alarm.reason', '~alarm.unlock', '~alarm.home'];
 const frame = (nodes: string[]) => ({ nodes: nodes.map(id => ({ id })) });
 expect(is_alarm_frame(undefined)).toBe(false);
 expect(is_alarm_frame(frame(['~alarm.backdrop']))).toBe(false);
 expect(is_alarm_frame(frame(ids.slice(0, 5)))).toBe(false);
 expect(is_alarm_frame(frame([...ids, 'authored']))).toBe(false);
 expect(is_alarm_frame(frame(ids))).toBe(true);
});

it('recognizes the home selector including its empty-axis variant', () => {
 const frame = (nodes: string[]) => ({ nodes: nodes.map(id => ({ id })) });
 const prefix = ['~home.backdrop', '~home.panel', '~home.title'];
 expect(is_system_priority_frame(frame([...prefix, '~home.cancel']))).toBe(true);
 expect(is_system_priority_frame(frame([...prefix, '~home.axis.X', '~home.cancel']))).toBe(true);
 const axes = [...'XYZABC'].map(letter => '~home.axis.' + letter);
 expect(is_system_priority_frame(frame([...prefix, ...axes, '~home.cancel']))).toBe(true);
 for (const invalid of ['~home.axis.', '~home.axis.Q', '~home.axis.XY', '~home.axis.X']) {
  expect(is_system_priority_frame(frame([...prefix, '~home.axis.X', invalid, '~home.cancel']))).toBe(false);
 }
 expect(is_system_priority_frame(frame(['~home.backdrop']))).toBe(false);
 expect(is_system_priority_frame(frame([...prefix, 'authored', '~home.cancel']))).toBe(false);
});
