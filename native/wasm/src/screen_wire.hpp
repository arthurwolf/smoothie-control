#pragma once
#include "wire.hpp"

namespace smoothie_control::wire {
/** TS `ScreenDefinition` of an authored screen the native decoder has already accepted (without source_locations). */
JsonValue screen_wire(const JsonValue& authored, const Limits& limits, const ComponentRegistry* registry);
/** TS `Record<pointer, SourceLocation>`. */
JsonValue source_locations_json(const std::map<std::string, SourceLocation>& locations);
}
