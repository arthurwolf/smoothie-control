import { expect, it } from 'bun:test';
import type { RenderFrame } from '@smoothie-control/contracts';
import { is_alarm_frame, is_system_priority_frame } from '../composition/alarm_frame';

it('requires the complete alarm frame before suspending host UI', () => {
 const ids = ['~alarm.backdrop', '~alarm.panel', '~alarm.title', '~alarm.reason', '~alarm.unlock', '~alarm.home'];
 const frame = (nodes: string[]) => ({ nodes: nodes.map(id => ({ id })) } as RenderFrame);
 expect(is_alarm_frame(undefined)).toBe(false);
 expect(is_alarm_frame(frame(['~alarm.backdrop']))).toBe(false);
 expect(is_alarm_frame(frame(ids.slice(0, 5)))).toBe(false);
 expect(is_alarm_frame(frame([...ids, 'authored']))).toBe(false);
 expect(is_alarm_frame(frame(ids))).toBe(true);
});

it('recognizes the home selector including its empty-axis variant', () => {
 const frame = (nodes: string[]) => ({ nodes: nodes.map(id => ({ id })) } as RenderFrame);
 const prefix = ['~home.backdrop', '~home.panel', '~home.title'];
 expect(is_system_priority_frame(frame([...prefix, '~home.cancel']))).toBe(true);
 expect(is_system_priority_frame(frame([...prefix, '~home.axis.X', '~home.cancel']))).toBe(true);
 expect(is_system_priority_frame(frame(['~home.backdrop']))).toBe(false);
 expect(is_system_priority_frame(frame([...prefix, 'authored', '~home.cancel']))).toBe(false);
});
