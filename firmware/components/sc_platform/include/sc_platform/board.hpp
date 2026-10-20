#pragma once
#include "base.hpp"
#include <driver/i2c_master.h>
#include <driver/spi_master.h>
#include <driver/gpio.h>
namespace smoothie_control::platform {
enum class Presence { present, absent, unknown };
enum class PinDomain { gpio, expander };
struct Pin {
    int number = -1;
    PinDomain domain = PinDomain::gpio;
    bool active_high = true;
};
struct Reservation { Pin pin; std::string role, owner, shared_bus; bool output; };
struct BoardProfile {
    std::string id, revision, evidence;
    Presence touch = Presence::unknown, sd = Presence::unknown, audio = Presence::unknown;
    size_t flash_bytes = 0, psram_bytes = 0;
    int width = 360, height = 360;
    int navigation_button = -1; // Readable BOOT button, never hardware RESET.
    int select_button = -1; // Readable PWR key; does not own the power-control output.
    int lcd_clock = -1, lcd_cs = -1, backlight = -1;
    std::array<int,4> lcd_data{{-1,-1,-1,-1}};
    Pin lcd_reset, touch_reset, sd_cs;
    int system_sda = -1, system_scl = -1, expander_address = -1;
    int touch_sda = -1, touch_scl = -1, touch_irq = -1, touch_address = -1;
    int sd_clock = -1, sd_mosi = -1, sd_miso = -1;
    int audio_data = -1, audio_ws = -1, audio_clock = -1;
    int uart_tx = -1, uart_rx = -1;
    std::vector<Reservation> pins;
    std::vector<int> external_control_pins; // Schematic-exposed, otherwise unassigned pins only.
    // Physical control scheme the board itself provides (controls-and-indicators-v0.1 section 2); the engine draws
    // key hints for it. Touch is separate: `none` means pointer only. Attached external controls may refine it.
    ControlScheme controls = ControlScheme::none;
    bool complete = false;
    bool emulated = false; // QEMU virtual board: no peripheral exists; the renderer draws into a framebuffer.
};
BoardProfile selected_profile();
Status validate_profile(const BoardProfile& profile, bool operator_confirmed);
class Board {
    BoardProfile profile_;
    i2c_master_bus_handle_t system_bus_ = nullptr, touch_bus_ = nullptr;
    i2c_master_dev_handle_t expander_ = nullptr;
    uint8_t output_ = 0xff, direction_ = 0xff;
    bool lcd_spi_owned_ = false, sd_spi_owned_ = false, backlight_owned_=false, ready_=false;
    std::mutex expander_mutex_;
public:
    explicit Board(BoardProfile profile) : profile_(std::move(profile)) {}
    ~Board() { retain_until_detached([this]{return shutdown();}); }
    const BoardProfile& profile() const { return profile_; }
    bool ready()const{return ready_;}
    i2c_master_bus_handle_t touch_bus() const { return touch_bus_; }
    Status initialize(bool confirmed);
    Status set_pin(Pin pin, bool asserted);
    Status configure_output(Pin pin, bool asserted);
    Status backlight(bool enabled);
    Status shutdown();
};
}
