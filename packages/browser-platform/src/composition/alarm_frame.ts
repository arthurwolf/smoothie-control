import type { RenderFrame } from '@smoothie-control/contracts';

/** Recognize the complete runtime-owned alarm frame, not an individual authored node. */
export function is_alarm_frame(frame: RenderFrame | undefined): boolean {
 const signature = ['~alarm.backdrop', '~alarm.panel', '~alarm.title', '~alarm.reason', '~alarm.unlock', '~alarm.home'];
 return frame?.nodes.length === signature.length && signature.every((id, index) => frame.nodes[index]?.id === id);
}

/** Both system screens take precedence over host-owned modals and editors. */
export function is_system_priority_frame(frame: RenderFrame | undefined): boolean {
 if (is_alarm_frame(frame)) return true;
 const ids = frame?.nodes.map(node => node.id);
 return !!ids && ids.length >= 4 && ids[0] === '~home.backdrop' && ids[1] === '~home.panel' && ids[2] === '~home.title' && ids.at(-1) === '~home.cancel' && ids.slice(3, -1).every(id => id.startsWith('~home.axis.'));
}
