#pragma once
#include "base.hpp"
namespace smoothie_control::platform {
// Credential-free machine/download URI admission; no DNS or network effects.
Status validate_endpoint(const std::string& url,bool websocket=false);
}
