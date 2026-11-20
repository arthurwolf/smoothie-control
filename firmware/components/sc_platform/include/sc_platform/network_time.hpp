#pragma once
#include "base.hpp"
namespace smoothie_control::platform {
// Called on the network worker after connection; bounded and never on the UI thread.
Status synchronize_network_time();
}
