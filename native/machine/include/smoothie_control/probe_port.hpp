#pragma once
#include <smoothie_control/probe_session.hpp>
#include <smoothie_control/probe_pickup.hpp>

namespace smoothie_control::probe {
// Read-only boundary. A host must independently verify tool, holder, stock,
// collision envelope and interlocks for this controller before opting in.
// Queries run inside a transactional dispatch and must have no side effects.
class Qualification:public Clearance {
 public:
 virtual std::optional<RackReading> rack(const MachineSnapshot&,std::uint64_t)const{return {};}
 virtual bool supports(const MachineSnapshot&,Routine) const=0;
 // Supply the independent observation time on the same monotonic clock
 // as now, and the session that produced it. A status query cannot renew it.
 virtual std::optional<Context> observe(const MachineSnapshot&,Routine,std::uint64_t now) const=0;
};
}
