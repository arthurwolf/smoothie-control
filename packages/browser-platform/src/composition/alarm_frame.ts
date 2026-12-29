/** Only node identity and order participate in system screen recognition. */
interface FrameIdentity {
 readonly nodes: readonly { readonly id: string }[];
}

const home_axis = '~home.axis.';
const axes = 'XYZABC';
const alarm_nodes = ['~alarm.backdrop', '~alarm.panel', '~alarm.title', '~alarm.reason', '~alarm.unlock', '~alarm.home'];

/** Recognize the complete runtime-owned alarm frame, not an individual authored node. */
export function is_alarm_frame(frame: FrameIdentity | undefined): boolean {
 return frame?.nodes.length === alarm_nodes.length && alarm_nodes.every((id, index) => frame.nodes[index]?.id === id);
}

/** Most frames are ordinary screens. Reject those before traversing their nodes. */
export function is_system_priority_frame(frame: FrameIdentity | undefined): boolean {
 if (is_alarm_frame(frame)) return true;
 const nodes = frame?.nodes;
 if (!nodes || nodes.length < 4 || nodes.length > 4 + axes.length || nodes[0]?.id !== '~home.backdrop' || nodes[1]?.id !== '~home.panel' ||
     nodes[2]?.id !== '~home.title' || nodes.at(-1)?.id !== '~home.cancel') return false;
 let seen = 0;
 for (let index = 3; index < nodes.length - 1; index++) {
  const id = nodes[index]?.id;
  if (!id || id.length !== home_axis.length + 1 || !id.startsWith(home_axis)) return false;
  const axis = axes.indexOf(id.charAt(home_axis.length));
  if (axis < 0 || (seen & (1 << axis))) return false;
  seen |= 1 << axis;
 }
 return true;
}
