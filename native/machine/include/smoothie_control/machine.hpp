#pragma once
#include <smoothie_control/contracts.hpp>
#include <memory>

namespace smoothie_control {
namespace probe {class Qualification;}
// Config ports are non-owning and must outlive this service. No transport I/O occurs here.
// Drain shutdown effects before dispose; neither disposal nor destruction stops a machine.
Result<std::unique_ptr<MachineService>> create_machine_service(const MachineConfig& config);
Result<std::unique_ptr<MachineService>> create_machine_service(const MachineConfig&,const probe::Qualification*);
}
