#pragma once
#include <sdkconfig.h>
#include "input.hpp"
#include "storage.hpp"
#include "power.hpp"
namespace smoothie_control::platform {
struct ControlPin {
    int port = -1;
    int number = -1;
    bool inverted = false;
    ControlPull pull = ControlPull::up;
};
struct ControlWiring {
    ControlScheme scheme = ControlScheme::none;
    std::map<std::string, ControlPin> pins;
};
struct HostConfiguration {
    uint32_t version=1;
    bool serial_electrically_confirmed=false,allow_machine=false,allow_mutations=false,allow_console=false;
    bool allow_cooperative_trusted_plugins=false;std::map<std::string,std::string> trusted_plugins;
    MachineProfile machine;
    std::optional<ControlWiring> controls;
    Status controls_error;
    std::vector<ButtonConfig> buttons;
    std::map<size_t, ControlPin> button_pins;
    std::optional<EncoderConfig> encoder;
    std::optional<JoystickConfig> joystick;
    TouchCalibration touch;PowerPolicy power;
#if CONFIG_SC_BOARD_EMULATED
    bool sound_enabled=true;double sound_volume=0.5,density=1;  // emulation only: the virtual audio sink then logs every played sound
#else
    bool sound_enabled=false;double sound_volume=0,density=1;
#endif
    std::optional<JsonValue::Object> theme_override;
};
// Host configuration is separate from interface content and guest permissions.
// Unknown fields/version are rejected so a future safety setting is not ignored.
Result<HostConfiguration> decode_host_configuration(const Bytes&);
Result<HostConfiguration> load_host_configuration(Settings&);
enum class HostConfigurationSource { unavailable, persisted, builtin_local };
// Explicit S3 USB-only startup route. A missing record may use a compiled,
// decoder-validated machine-disabled document only after Settings initialized.
Result<HostConfiguration> load_local_host_configuration(
    Settings&, const Status& settings_initialization, HostConfigurationSource& source);
// Explicit development provisioning: create a machine-disabled record only when missing.
Status provision_missing_machine_disabled_configuration(Settings&, const Status& settings_initialization);
Status save_host_configuration(Settings&,const Bytes&,bool operator_authorized);
}
