#pragma once
#include "storage.hpp"
#include <smoothie_control/core.hpp>
namespace smoothie_control::platform {
/** Per-scheme NVS records. Invalid and newer records require explicit recovery, never silent replacement. */
class GesturePreferences {
    Settings& settings_;
public:
    explicit GesturePreferences(Settings& settings):settings_(settings){}
    Status read(ControlScheme scheme,GestureConfiguration& out);
    /** Persist the validated JSON/YAML document used by the shared settings contract. */
    Status write(ControlScheme scheme,const Bytes& document);
    Status read_favorites(FavoriteConfiguration& out);
    Status write_favorites(const Bytes& document);
};
}
