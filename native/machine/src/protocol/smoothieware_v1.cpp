// Generated from contracts/types/machine_catalog.json by contracts/types/generate.ts.
#include "internal/protocol.hpp"
namespace smoothie_control::machine_detail {
ProtocolProfile smoothieware_v1(){
 auto operations=supported_operations();
 return {MachineProfile::Generation::v1,128,"https://github.com/Smoothieware/Smoothieware/tree/38e2cc083db0e4f768535a9bf2d32cdf104ea980/src",std::move(operations)};
}
}
