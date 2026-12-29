import type { MachineIntent } from '@smoothie-control/contracts';

/** The capability each machine request needs. Stop is absent: it stays reachable, and a refusal is reported. */
const REQUIRED: Readonly<Partial<Record<MachineIntent['kind'], string>>> = {
 job_list: 'job.list',
 job_select: 'job.select',
 job_move: 'job.move',
 job_delete: 'job.delete',
 job_start: 'job.start',
 job_pause: 'job.pause',
 job_resume: 'job.resume',
 job_cancel: 'job.cancel',
 home: 'home',
 jog: 'jog',
 probe_search: 'probe_search',
 probe_cycle: 'probe_cycle',
 move_absolute_xy: 'move_absolute_xy',
 set_output: 'set_output',
 set_override: 'override',
 set_babystep: 'babystep',
 set_z_offset: 'z_offset',
 set_tool: 'tool',
 set_work_offset: 'work_offset',
 console_command: 'console'
};

/** Withdraw what the host refuses, so screens show it as unavailable instead of failing after a tap. */
export function restrict_capabilities(
 capabilities: Readonly<Record<string, boolean>>,
 allowed_intents: readonly MachineIntent['kind'][]
): Record<string, boolean> {
 const restricted = { ...capabilities };
 for (const [intent, capability] of Object.entries(REQUIRED)) {
  if (capability in restricted && !allowed_intents.includes(intent as MachineIntent['kind']) && !(intent === 'console_command' && allowed_intents.includes('unlock'))) restricted[capability] = false;
 }
 return restricted;
}
