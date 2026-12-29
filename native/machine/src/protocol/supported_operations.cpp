// Generated from contracts/types/machine_catalog.json by contracts/types/generate.ts.
#include "internal/protocol.hpp"
namespace smoothie_control::machine_detail {
std::vector<OperationSpec> supported_operations(){return {
 {"firmware_identity","query.firmware_identity","GcodeDispatch or CommandShell M115","Controller-reported Smoothieware generation and build",false},
 {"machine_config","query.machine_config","SimpleShell cat -d 0 / CommandShell cat -d; Ctrl-Z EOF","Advisory SD configuration hints; no capability discovery or physical identity proof",false},
 {"job_time","query.job_time","Player progress_command","Observed elapsed and estimated remaining seconds of the board-resident file",false},
 {"modal_state","query.modal_state","SimpleShell $G / CommandShell grblDG_cmd","Observed G20/G21 length mode; no mode mutation",false},
 {"status","query.status","Robot::get_query_string; shell get status","Parsed controller state observation",false},
 {"position","query.position","Robot M114 default work coordinates","Parsed work-position observation",false},
 {"temperature","query.temperature","TemperatureControl M105","Parsed current/target temperature observation",false},
 {"endstops","query.endstops","Endstops M119","Parsed endstop observation, not homing proof",false},
 {"homing","query.homing","Endstops G28.6","Explicit axis homing flags",false},
 {"job_progress","query.job_progress","Player M27 progress_command -b","Observed file byte position, not time remaining",false},
 {"home","home","Endstops G28 (non-GRBL) / G28.2 (GRBL)","Controller accepted home command; no homed-state inference",true},
 {"jog","jog","SimpleShell/CommandShell $J -r axis F","Controller reply after handler; no independent physical position proof",true},
 {"move_absolute_xy","move_absolute_xy","Pinned SimpleShell/CommandShell noncontinuous XY delta vector","Controller acknowledged the coordinated request; arrival requires observation",true},
 {"set_output","set_output","Configured Switch/Spindle/TemperatureControl bindings","Setter processed; measured output remains unchanged",true},
 {"job_list","job.list","SimpleShell/CommandShell M20 Begin/End file list","Bounded root listing, no recursive enumeration",false},
 {"job_select","job.select","Player M23/handle_m23","File selected and not started",true},
 {"job_start","job.start","Player M24","Start requested for selected file; running requires observation",true},
 {"job_pause","job.pause","Player M25","File feeder paused; queued motion can remain",true},
 {"job_resume","job.resume","Player M24 after M25 only","Paused feeder resumed; not M600 suspend recovery",true},
 {"job_cancel","job.cancel","Player abort_command","Board-resident file abort requested; heaters not guaranteed off",true},
 {"stop","stop","Dispatcher M112 / Kernel halt","Best-effort software halt; no safety-rated or physical-stop claim",true},
 {"set_override","override","Robot M220; Extruder/Laser M221","Override percent accepted by the controller; the effective value is known only from later telemetry",true},
 {"set_babystep","babystep","Robot G43.2 incremental tool offset","Offset step accepted; no physical position proof",true},
 {"set_z_offset","z_offset","Endstops M206 home offset","Home offset accepted; takes effect at the next homing cycle",true},
 {"set_tool","tool","ToolManager T<n>","Tool select accepted; no tool-presence proof",true},
 {"set_work_offset","work_offset","Robot G54-G59.3 / G10 L20 P<n>","Work coordinate system command accepted; no position proof",true},
 {"unlock","console","Smoothieware M999 halt reset","Controller acknowledged unlock; machine state requires fresh telemetry",true},
 {"console_command","console","Single-line console dispatcher","Privileged command handler replied; command conservatively mutating",true}
};}
}
