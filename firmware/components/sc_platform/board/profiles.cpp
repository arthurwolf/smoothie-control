#include "sc_platform/board.hpp"
#include "sdkconfig.h"
namespace smoothie_control::platform {
BoardProfile selected_profile() {
    BoardProfile p;
    p.id = "unconfigured";
#if CONFIG_SC_BOARD_WS_ORIGINAL_TOUCH
    p.id = "waveshare-original-touch-185";
    p.revision = "original touch design; purchased revision unverified";
    p.evidence = "https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85#internal-hardware-connections";
    p.flash_bytes = 16 * 1024 * 1024; p.psram_bytes = 8 * 1024 * 1024;
    p.touch = p.sd = p.audio = Presence::present;
    p.navigation_button=0; // Original schematic BOOT active-low GPIO0; RESET is EN.
    p.select_button=6; // Manufacturer PWR_Key.h/PWR_Loop: active-low input; GPIO7 is separate.
    // The board has no encoder or 4-way key: BOOT (next) and PWR (click) are the only onboard physical controls, so the
    // scheme is two_button (both held = back); CST816 touch is independent of it.
    p.controls=ControlScheme::two_button;
    p.lcd_clock=40; p.lcd_cs=21; p.lcd_data={{46,45,42,41}}; p.backlight=5;
    p.lcd_reset={1,PinDomain::expander,false};
    p.touch_reset={0,PinDomain::expander,false};
    p.sd_cs={2,PinDomain::expander,false};
    p.system_scl=10; p.system_sda=11;
    // Manufacturer ESP-IDF demo main/EXIO/TCA9554PWR.h uses 0x20.
    // Its shipped test firmware matches the attached original panel's project.
    // The published schematic suggests 0x21 (A0/R50); that discrepancy is
    // retained in the handoff, not silently treated as interchangeable wiring.
    // EXIO1/2/3 labels correspond to P0/P1/P2, not bit numbers 1/2/3.
    p.expander_address=0x20;
    p.touch_sda=1; p.touch_scl=3; p.touch_irq=4; p.touch_address=0x15;
    p.sd_clock=14; p.sd_mosi=17; p.sd_miso=16;
    p.audio_data=47; p.audio_ws=38; p.audio_clock=48;
    p.uart_tx=43; p.uart_rx=44;
    p.external_control_pins={12,13}; // Manufacturer schematic test pads; electrical attachment still explicit.
    for (int gpio : p.lcd_data) p.pins.push_back({{gpio}, "lcd_data", "lcd", "lcd_qspi", true});
    p.pins.push_back({{40},"lcd_clock","lcd","lcd_qspi",true});
    p.pins.push_back({{21},"lcd_select","lcd","",true});
    p.pins.push_back({{18},"lcd_te","lcd","",false});
    p.pins.push_back({{5},"backlight","lcd","",true});
    p.pins.push_back({{10},"system_scl","board","system_i2c",true});
    p.pins.push_back({{11},"system_sda","board","system_i2c",true});
    p.pins.push_back({{1},"touch_sda","touch","touch_i2c",true});
    p.pins.push_back({{3},"touch_scl","touch","touch_i2c",true});
    p.pins.push_back({{4},"touch_irq","touch","",false});
    p.pins.push_back({{14},"sd_clock","sd","sd_spi",true});
    p.pins.push_back({{17},"sd_mosi","sd","sd_spi",true});
    p.pins.push_back({{16},"sd_miso","sd","sd_spi",false});
    p.pins.push_back({{47},"audio_data","audio","i2s",true});
    p.pins.push_back({{38},"audio_ws","audio","i2s",true});
    p.pins.push_back({{48},"audio_clock","audio","i2s",true});
    p.pins.push_back({{19},"usb_dn","debug","usb",true});
    p.pins.push_back({{20},"usb_dp","debug","usb",true});
    p.pins.push_back({{43},"controller_uart_tx_shared_type_c","uart","",true});
    p.pins.push_back({{44},"controller_uart_rx_shared_type_c","uart","",false});
    p.pins.push_back({{0},"boot_strap_button","board","",false});
    p.pins.push_back({{6},"battery_key","board","",false});
    p.pins.push_back({{7},"battery_power_control","board","",true});
    p.pins.push_back({{2},"microphone_word_select","microphone","",true});
    p.pins.push_back({{15},"microphone_clock","microphone","",true});
    p.pins.push_back({{39},"microphone_data","microphone","",false});
    p.pins.push_back({{8},"battery_adc","board","",false});
    p.pins.push_back({{9},"rtc_interrupt","board","",false});
    for(int pin=26;pin<=37;++pin)p.pins.push_back({{pin},"flash_psram_reserved","memory","",false});
    p.pins.push_back({p.lcd_reset,"lcd_reset","lcd","",true});
    p.pins.push_back({p.touch_reset,"touch_reset","touch","",true});
    p.pins.push_back({p.sd_cs,"sd_select","sd","",true});
    p.complete = p.expander_address >= 0;
#elif CONFIG_SC_BOARD_EMULATED
    // Emulation only. Mirrors the shipped panel's 360x360 geometry and memory sizes so layout and heap pressure are
    // comparable; every peripheral is absent. Buttons arrive through the debug console, not GPIO.
    p.id = "qemu-virtual-360";
    p.revision = "QEMU ESP32-S3 virtual board";
    p.evidence = "emulation: no hardware";
    p.flash_bytes = 16 * 1024 * 1024; p.psram_bytes = 8 * 1024 * 1024;
    p.touch = p.sd = p.audio = Presence::absent;
    p.controls = ControlScheme::two_button;
    p.emulated = true;
    p.complete = true;
#elif CONFIG_SC_BOARD_WS_185B
    p.id = "waveshare-touch-185b";
    p.evidence = "https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.85B";
    p.revision = "B design; not interchangeable with original";
    // Deliberately no cloned wiring. SDMMC GPIO12..17 alone is insufficient.
#endif
    return p;
}
Status validate_profile(const BoardProfile& p, bool confirmed) {
    if (!p.complete) return Status::failure("board_profile_incomplete", p.id + ": complete schematic pin/reset/address evidence required");
    if (p.emulated) return {}; // No pins to validate; there is no purchased SKU to confirm.
    if (!confirmed) return Status::failure("board_profile_unconfirmed", "Purchased SKU/revision has not been confirmed");
    for (size_t i=0; i<p.pins.size(); ++i) {
        const auto& a=p.pins[i];
        if (a.pin.number<0 || (a.pin.domain==PinDomain::gpio && !GPIO_IS_VALID_GPIO(a.pin.number)) ||
            (a.pin.domain==PinDomain::expander && a.pin.number>7))
            return Status::failure("invalid_pin", a.role);
        for (size_t j=0; j<i; ++j) {
            const auto& b=p.pins[j];
            if (a.pin.number!=b.pin.number || a.pin.domain!=b.pin.domain) continue;
            if (!a.shared_bus.empty() && a.shared_bus==b.shared_bus && a.role==b.role) continue;
            return Status::failure("pin_conflict", a.role + " conflicts with " + b.role);
        }
    }
    return {};
}
}
