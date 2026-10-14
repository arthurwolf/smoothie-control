#include "internal/protocol.hpp"
namespace smoothie_control::machine_detail {
std::vector<OperationSpec> supported_operations(){return {
 {"modal_state","query.modal_state","SimpleShell $G / CommandShell grblDG_cmd","Observed G20/G21 length mode; no mode mutation",false},
 {"status","query.status","Robot::get_query_string; shell get status","Parsed controller state observation",false},
 {"position","query.position","Robot M114 default work coordinates","Parsed work-position observation",false},
 {"temperature","query.temperature","TemperatureControl M105","Parsed temperature observation",false},
 {"endstops","query.endstops","Endstops M119","Parsed endstop observation, not homing proof",false},
 {"homing","query.homing","Endstops G28.6","Explicit axis homing flags",false},
 {"job_progress","query.job_progress","Player M27 progress_command -b","Observed file byte position, not time remaining",false},
 {"home","home","Endstops G28 (non-GRBL) / G28.2 (GRBL)","Controller accepted home command; no homed-state inference",true},
 {"jog","jog","SimpleShell/CommandShell $J -r axis F","Handler reply; no independent physical position proof",true},
 {"set_output","set_output","Configured Switch/Spindle/TemperatureControl bindings","Setter processed; measured output remains unchanged",true},
 {"job_list","job.list","SimpleShell/CommandShell M20 Begin/End file list","Bounded root listing; no recursive enumeration",false},
 {"job_select","job.select","Player M23/handle_m23","File selected and not started",true},
 {"job_start","job.start","Player M24","Start requested; running requires observation",true},
 {"job_pause","job.pause","Player M25","File feeder paused; queued motion can remain",true},
 {"job_resume","job.resume","Player M24 after M25 only","Paused feeder resumed; not M600 recovery",true},
 {"job_cancel","job.cancel","Player abort_command","File abort requested; heaters not guaranteed off",true},
 {"stop","stop","Dispatcher M112 / Kernel halt","Best-effort software halt; no physical-stop claim",true},
 {"console_command","console","Single-line console dispatcher","Privileged handler replied; conservatively mutating",true}
};}
}
