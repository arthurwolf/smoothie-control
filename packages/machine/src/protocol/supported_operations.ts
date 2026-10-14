import type { OperationSpec } from './profile_types';
/** Registry is generation-pinned in profile files; capabilities additionally require host configuration. */
export const supported_operations: readonly OperationSpec[] = Object.freeze([
  {kind:'modal_state',capability:'query.modal_state',mutating:false,evidence:'SimpleShell $G / CommandShell grblDG_cmd',meaning:'Observed G20/G21 length mode; no mode mutation'},
  {kind:'status',capability:'query.status',mutating:false,evidence:'Robot::get_query_string; shell get status',meaning:'Parsed controller state observation'},
  {kind:'position',capability:'query.position',mutating:false,evidence:'Robot M114 default; work coordinates',meaning:'Parsed work-position observation'},
  {kind:'temperature',capability:'query.temperature',mutating:false,evidence:'TemperatureControl M105',meaning:'Parsed current/target temperature observation'},
  {kind:'endstops',capability:'query.endstops',mutating:false,evidence:'Endstops M119',meaning:'Parsed endstop observation, not homing proof'},
  {kind:'homing',capability:'query.homing',mutating:false,evidence:'Endstops G28.6',meaning:'Explicit axis homing flags'},
  {kind:'job_progress',capability:'query.job_progress',mutating:false,evidence:'Player M27; progress_command -b',meaning:'Observed file byte position, not time remaining'},
  {kind:'home',capability:'home',mutating:true,evidence:'Endstops G28.2 (GRBL home) or G28 (non-GRBL); $H excluded because it clears halt',meaning:'Controller accepted home command; no homed-state inference'},
  {kind:'jog',capability:'jog',mutating:true,evidence:'SimpleShell/CommandShell $J -r axis F; bounded noncontinuous relative delta',meaning:'Controller reply after handler; no independent physical position proof'},
  {kind:'set_output',capability:'set_output',mutating:true,evidence:'Configured Switch/Spindle/TemperatureControl command bindings',meaning:'Setter processed; measured output remains unchanged'},
  {kind:'job_list',capability:'job.list',mutating:false,evidence:'SimpleShell/CommandShell M20; Begin/End file list',meaning:'Bounded root listing, no recursive enumeration'},
  {kind:'job_select',capability:'job.select',mutating:true,evidence:'Player M23/handle_m23',meaning:'File selected and not started'},
  {kind:'job_start',capability:'job.start',mutating:true,evidence:'Player M24',meaning:'Start requested for selected file; running requires observation'},
  {kind:'job_pause',capability:'job.pause',mutating:true,evidence:'Player M25',meaning:'File feeder paused; queued motion can remain'},
  {kind:'job_resume',capability:'job.resume',mutating:true,evidence:'Player M24 after M25 only',meaning:'Paused feeder resumed; not M600 suspend recovery'},
  {kind:'job_cancel',capability:'job.cancel',mutating:true,evidence:'Player abort_command',meaning:'Board-resident file abort requested; heaters not guaranteed off'},
  {kind:'stop',capability:'stop',mutating:true,evidence:'Dispatcher M112/Kernel halt; ordered software command',meaning:'Best-effort software halt; no safety-rated or physical-stop claim'},
  {kind:'console_command',capability:'console',mutating:true,evidence:'Serial console/shell single-line dispatcher',meaning:'Privileged command handler replied; command conservatively mutating'},
]);
