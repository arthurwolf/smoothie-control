// Generated from contracts/types/machine_catalog.json by contracts/types/generate.ts.
#pragma once
#include <map>
#include <set>
#include <string>
namespace smoothie_control::plugins {
inline const std::set<std::string> registry={"scene","navigation","dialogs","state","assets","sound","machine.connection","machine.observe","machine.homing","machine.movement","machine.output","machine.job","machine.console"};
inline const std::map<std::string,std::string> families={
 {"scene.present","scene"},
 {"navigation.request","navigation"},
 {"dialog.open","dialogs"},
 {"dialog.close","dialogs"},
 {"state.get","state"},
 {"state.set","state"},
 {"asset.read","assets"},
 {"sound.play","sound"}};
inline const std::map<std::string,std::string> machine_grants={
 {"connect","machine.connection"},
 {"disconnect","machine.connection"},
 {"refresh_status","machine.observe"},
 {"query","machine.observe"},
 {"home","machine.homing"},
 {"jog","machine.movement"},
 {"set_output","machine.output"},
 {"job_list","machine.observe"},
 {"job_select","machine.job"},
 {"job_start","machine.job"},
 {"job_pause","machine.job"},
 {"job_resume","machine.job"},
 {"job_cancel","machine.job"},
 {"stop","machine.job"},
 {"console_command","machine.console"},
 {"set_override","machine.output"},
 {"set_babystep","machine.movement"},
 {"set_z_offset","machine.output"},
 {"set_tool","machine.output"},
 {"set_work_offset","machine.output"},
 {"move_absolute_xy","machine.movement"},
 {"unlock","machine.console"},
 {"probe_search","machine.movement"},
 {"job_move","machine.job"},
 {"job_delete","machine.job"},
 {"probe_cycle","machine.movement"}};
}
