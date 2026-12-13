#pragma once
#include "base.hpp"
#include <map>
#include <driver/i2c_master.h>
#include <driver/spi_master.h>
#include <driver/gpio.h>
#if __has_include(<soc/soc_caps.h>)
#include <soc/soc_caps.h>
#endif
namespace smoothie_control::platform {
// SPI host for the SD card: SPI3 where the chip has it, else (ESP32-C6, which has only SPI2) SPI2 -- never both in use.
#if defined(SOC_SPI_PERIPH_NUM) && SOC_SPI_PERIPH_NUM < 3
inline constexpr auto kSdSpiHost = SPI2_HOST;
#else
inline constexpr auto kSdSpiHost = SPI3_HOST;
#endif
enum class Presence { present, absent, unknown };
enum class SdTransport { spi, sdmmc_1bit };
enum class PinDomain { gpio, expander };
struct Pin {
    int number = -1;
    PinDomain domain = PinDomain::gpio;
    bool active_high = true;
};
enum class PanelKind { st77916, sh8601, rgb_parallel, axs15231b, rm690b0 };
enum class TouchKind { cst816, cst9217, gt911, axs15231b, ft6336 };
struct Reservation { Pin pin; std::string role, owner, shared_bus; bool output; };
struct BoardProfile {
    std::string id, revision, evidence;
    Presence touch = Presence::unknown, sd = Presence::unknown, audio = Presence::unknown;
    size_t flash_bytes = 0, psram_bytes = 0;
    int width = 360, height = 360;
    double pixels_per_mm = 0; // From the panel's resolution and nominal diagonal; 0 when unknown.
    int navigation_button = -1; // Readable BOOT button, never hardware RESET.
    int select_button = -1; // Readable PWR key; does not own the power-control output. kPmicKey: AXP2101 power key, read over I2C.
    static constexpr int kPmicKey = -2;
    int lcd_clock = -1, lcd_cs = -1, backlight = -1;
    std::array<int,4> lcd_data{{-1,-1,-1,-1}};
    Pin lcd_reset, touch_reset, sd_cs;
    // Second panel reset line pulsed together with lcd_reset. Waveshare 3.49 revision 2 routes the panel RST to
    // TCA9554 EXIO5 (GPIO21 becomes the tearing-effect input); revision 1 uses GPIO21. The purchased revision is not
    // known, so both are pulsed; an expander that does not answer is skipped.
    Pin lcd_reset_alt;
    int system_sda = -1, system_scl = -1, expander_address = -1;
    int touch_sda = -1, touch_scl = -1, touch_irq = -1, touch_address = -1;
    int sd_clock = -1, sd_mosi = -1, sd_miso = -1;
    SdTransport sd_transport = SdTransport::spi;
    int sd_cmd = -1, sd_d0 = -1;
    int audio_data = -1, audio_ws = -1, audio_clock = -1;
    int uart_tx = -1, uart_rx = -1;
    std::vector<Reservation> pins;
    std::map<std::pair<int, int>, int> control_port_pins; // Verified connector port/pin to GPIO.
    std::vector<int> external_control_pins; // Schematic-exposed, otherwise unassigned pins only.
    // Physical control scheme the board itself provides (controls-and-indicators-v0.1 section 2); the engine draws
    // key hints for it. Touch is separate: `none` means pointer only. Attached external controls may refine it.
    ControlScheme controls = ControlScheme::none;
    PanelKind panel = PanelKind::st77916;
    TouchKind touch_kind = TouchKind::cst816;
    bool round_panel = true; // false: rectangular layout, no chord clipping.
    int pmic_address = -1; // AXP2101 on the system bus; powers the display before it is reset.
    int display_rail = -1; // PMIC ALDO number (1..4) that is power cycled to reset the display (no reset GPIO).
    bool brightness_dcs = false; // Brightness through DCS 0x51, no backlight pin.
    // Parallel RGB565 panel (PanelKind::rgb_parallel): data pins D0..D15 (blue, green, red), sync/clock pins, timing.
    std::array<int,16> rgb_data{{-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1}};
    int rgb_de = -1, rgb_vsync = -1, rgb_hsync = -1, rgb_pclk = -1, rgb_pclk_hz = 0;
    int rgb_hporch[3]{0,0,0}, rgb_vporch[3]{0,0,0}; // front porch, pulse width, back porch
    // STC8H1K28 board controller (I2C, one command byte): backlight 0 (bright)..245 (off), 250 recovers touch.
    int stc_address = -1;
    bool complete = false;
    bool emulated = false; // QEMU virtual board: no peripheral exists; the renderer draws into a framebuffer.
};
BoardProfile selected_profile();
Status validate_profile(const BoardProfile& profile, bool operator_confirmed);
class Board {
    BoardProfile profile_;
    i2c_master_bus_handle_t system_bus_ = nullptr, touch_bus_ = nullptr;
    i2c_master_dev_handle_t expander_ = nullptr, pmic_ = nullptr, stc_ = nullptr;
    uint8_t output_ = 0xff, direction_ = 0xff;
    bool lcd_spi_owned_ = false, sd_spi_owned_ = false, backlight_owned_=false, ready_=false;
    uint64_t backlight_on_us_ = 0;
    bool alt_reset_ready_ = false;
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
    /// Pulses the second panel reset line (expander EXIO5 on revision 2 boards); a no-op when it is absent or silent.
    Status pulse_alt_lcd_reset();
    /// Monotonic microsecond time (esp_timer) at which the backlight was last switched on; 0 if never. Diagnostics only.
    uint64_t backlight_on_us() const { return backlight_on_us_; }
    Status stc_command(uint8_t command); // STC8H1K28 board controller (CrowPanel): backlight level, touch recovery
    Status pmic_read(uint8_t reg, uint8_t& value);
    Status pmic_write(uint8_t reg, uint8_t value);
    Status pmic_set_bits(uint8_t reg, uint8_t mask, bool set = true);
    Status pmic_start_rails();
    Status shutdown();
};
}
