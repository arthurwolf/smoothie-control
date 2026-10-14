#include "internal/protocol.hpp"
namespace smoothie_control::machine_detail {
ProtocolProfile smoothieware_v1(){return {MachineProfile::Generation::v1,128,"https://github.com/Smoothieware/Smoothieware/tree/38e2cc083db0e4f768535a9bf2d32cdf104ea980/src",supported_operations()};}
}
