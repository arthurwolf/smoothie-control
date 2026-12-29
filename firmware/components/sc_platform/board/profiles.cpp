#include "sc_platform/board.hpp"
#include "sdkconfig.h"
namespace smoothie_control::platform {
BoardProfile selected_profile() {
    BoardProfile p;
    p.id = "unconfigured";
#if CONFIG_SC_BOARD_WS_ORIGINAL_TOUCH
    p.id = "waveshare-original-touch-185";
    p.pixels_per_mm = 7.66;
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
#elif CONFIG_SC_BOARD_WS_C6_AMOLED_216
    p.id = "waveshare-c6-touch-amoled-216";
    p.revision = "purchased unit, USB serial D4:05:92:B8:A3:40";
    p.evidence = "https://github.com/waveshareteam/ESP32-C6-Touch-AMOLED-2.16 (display_bsp, XiaoZhi board config)";
    p.flash_bytes = 16 * 1024 * 1024; p.psram_bytes = 0;
    p.width = p.height = 480; p.round_panel = false;
    p.panel = PanelKind::sh8601; p.brightness_dcs = true; p.touch_kind = TouchKind::cst9217;
    p.touch = Presence::present; p.sd = Presence::absent; p.audio = Presence::absent;
    // BOOT (GPIO9) is next; the PWR key sits on the AXP2101 power-key input, read over I2C (not a GPIO): tap = select.
    // Scheme stays none: declaring two_button makes the runtime build focus/entry state that exhausts this board's ~330 KiB heap at boot.
    p.controls = ControlScheme::none;
    p.navigation_button = 9;
    p.select_button = BoardProfile::kPmicKey;
    // Vendor sources disagree on LCD CS / touch INT (15/5 vs 5/15); 15/5 matches the vendor DisplayPort defaults and works on hardware (touch verified).
    p.lcd_clock = 0; p.lcd_data = {{1,2,3,4}}; p.lcd_cs = 15;
    p.touch_reset = {11, PinDomain::gpio, false}; // active low
    p.system_sda = 8; p.system_scl = 7; p.pmic_address = 0x34; p.display_rail = 3;
    p.touch_sda = 8; p.touch_scl = 7; p.touch_irq = 5; p.touch_address = 0x5A; // CST9217 default address (waveshare esp_lcd_touch_cst9217 1.0.4, Apache-2.0)
    for (int gpio : p.lcd_data) p.pins.push_back({{gpio}, "lcd_data", "lcd", "lcd_qspi", true});
    p.pins.push_back({{0},"lcd_clock","lcd","lcd_qspi",true});
    p.pins.push_back({{15},"lcd_select","lcd","",true});
    p.pins.push_back({{7},"system_scl","board","system_i2c",true});
    p.pins.push_back({{8},"system_sda","board","system_i2c",true});
    p.pins.push_back({{5},"touch_irq","touch","",false});
    p.pins.push_back({{11},"touch_reset","touch","",true});
    p.pins.push_back({{9},"boot_strap_button","board","",false});
    p.complete = true;
#elif CONFIG_SC_BOARD_CROWPANEL_ADVANCE_50
    p.id = "elecrow-crowpanel-advance-50";
    p.pixels_per_mm = 7.35;
    p.revision = "purchased unit, CH340 serial MAC 90:da:72:50:8e:a0; hardware version (1.0..1.3) unverified";
    p.evidence = "https://github.com/Elecrow-RD/CrowPanel-Advance-5.0-HMI-ESP32-AI-Display-800x480 (Version 1.3 hardware guide, LovyanGFX driver)";
    p.flash_bytes = 16 * 1024 * 1024; p.psram_bytes = 8 * 1024 * 1024;
    p.width = 800; p.height = 480; p.round_panel = false;
    p.panel = PanelKind::rgb_parallel; p.touch_kind = TouchKind::gt911;
    p.touch = Presence::present; p.sd = Presence::present; p.audio = Presence::absent; // I2S shares the SD pins.
    p.controls = ControlScheme::none; // Touch only; BOOT (GPIO0) is the one onboard key.
    p.navigation_button = 0;
    // D0..D15 = B0..B4, G0..G5, R0..R4 (vendor LovyanGFX configuration).
    p.rgb_data = {{21,47,48,45,38, 9,10,11,12,13,14, 7,17,18,3,46}};
    // A slower scan-out gives each bounce buffer more time to refill during framebuffer updates. Blanking of 8/4/8
    // (820 clocks by 500 lines) is below the common 800x480 data-enable minimum; SC_CROW_STANDARD_BLANKING selects
    // 40/48/40 by 13/3/32 (928 by 528).
    p.rgb_de = 42; p.rgb_vsync = 41; p.rgb_hsync = 40; p.rgb_pclk = 39;
#ifdef CONFIG_SC_CROW_PCLK_HZ
    p.rgb_pclk_hz = CONFIG_SC_CROW_PCLK_HZ;
#else
    p.rgb_pclk_hz = 14000000;
#endif
#if CONFIG_SC_CROW_STANDARD_BLANKING
    p.rgb_hporch[0] = 40; p.rgb_hporch[1] = 48; p.rgb_hporch[2] = 40;
    p.rgb_vporch[0] = 13; p.rgb_vporch[1] = 3; p.rgb_vporch[2] = 32;
#else
    p.rgb_hporch[0] = 8; p.rgb_hporch[1] = 4; p.rgb_hporch[2] = 8;
    p.rgb_vporch[0] = 8; p.rgb_vporch[1] = 4; p.rgb_vporch[2] = 8;
#endif
    p.system_sda = p.touch_sda = 15; p.system_scl = p.touch_scl = 16;
    p.touch_irq = 1; p.touch_address = 0x5d; p.stc_address = 0x30;
    p.sd_clock = 5; p.sd_mosi = 6; p.sd_miso = 4; // Chip select is not wired to a GPIO; the K1 DIP switch routes these pins.
    for (int gpio : p.rgb_data) p.pins.push_back({{gpio}, "rgb_data", "lcd", "", true});
    p.pins.push_back({{42},"rgb_de","lcd","",true});
    p.pins.push_back({{41},"rgb_vsync","lcd","",true});
    p.pins.push_back({{40},"rgb_hsync","lcd","",true});
    p.pins.push_back({{39},"rgb_pclk","lcd","",true});
    p.pins.push_back({{15},"system_sda","board","system_i2c",true});
    p.pins.push_back({{16},"system_scl","board","system_i2c",true});
    p.pins.push_back({{1},"touch_irq","touch","",false});
    p.pins.push_back({{5},"sd_clock","sd","sd_spi",true});
    p.pins.push_back({{6},"sd_mosi","sd","sd_spi",true});
    p.pins.push_back({{4},"sd_miso","sd","sd_spi",false});
    p.pins.push_back({{0},"boot_strap_button","board","",false});
    for(int pin=26;pin<=37;++pin)p.pins.push_back({{pin},"flash_psram_reserved","memory","",false});
    p.complete = true;
#elif CONFIG_SC_BOARD_WS_349_BAR
    // Pins from the vendor Arduino example 07_BATT_PWR_Test/user_config.h (waveshareteam/ESP32-S3-Touch-LCD-3.49).
    // Native panel orientation is 172 wide by 640 tall; the vendor's Rotated flag is off.
    p.id = "waveshare-349-bar";
    p.pixels_per_mm = 7.48;
    p.revision = "Waveshare ESP32-S3-Touch-LCD-3.49 V1";
    p.evidence = "https://github.com/waveshareteam/ESP32-S3-Touch-LCD-3.49 (Examples/Arduino/07_BATT_PWR_Test/user_config.h); https://docs.waveshare.com/ESP32-S3-Touch-LCD-3.49";
    p.flash_bytes = 16 * 1024 * 1024; p.psram_bytes = 8 * 1024 * 1024;
    p.width = 172; p.height = 640; p.round_panel = false;
    p.panel = PanelKind::axs15231b; p.touch_kind = TouchKind::axs15231b;
    p.touch = Presence::present; p.sd = Presence::present; p.audio = Presence::absent;
    p.controls = ControlScheme::two_button;
    p.navigation_button = 0;
    p.select_button = 16; // Vendor button_bsp.c: active-low USER_KEY_2; GPIO0 is USER_KEY_1.
    p.lcd_clock = 10; p.lcd_cs = 9; p.lcd_data = {{11,12,13,14}};
#if CONFIG_SC_BAR_REVISION_2
    p.revision = "Waveshare ESP32-S3-Touch-LCD-3.49 V2 (Rev1.1)";
    p.evidence = "https://github.com/waveshareteam/ESP32-S3-Touch-LCD-3.49-V2/tree/main/ESP-IDF/09_LVGL_V8_Test/main";
    p.backlight = 42;
    p.backlight_enable = {1, PinDomain::expander, true};
    p.lcd_reset_alt = {5, PinDomain::expander, false};
    p.pins.push_back({{21},"lcd_te","lcd","",false});
    p.pins.push_back({{8},"expander_irq","board","",false});
    p.pins.push_back({p.backlight_enable,"backlight_enable","lcd","",true});
    p.pins.push_back({p.lcd_reset_alt,"lcd_reset","lcd","",true});
#else
    p.backlight = 8;
    p.lcd_reset = {21, PinDomain::gpio, false}; // Vendor pulses RST low (active low).
    p.pins.push_back({p.lcd_reset,"lcd_reset","lcd","",true});
#endif
    p.expander_address = 0x20;
    p.touch_sda = 17; p.touch_scl = 18; p.touch_address = 0x3b; p.touch_irq = -1; // INT and RST are not wired in the vendor example.
    p.touch_reset = {-1, PinDomain::gpio, false};
    p.system_sda = 47; p.system_scl = 48; // RTC (0x51), IMU (0x6b) and the TCA9554 expander (0x20) share this bus.
    p.sd_transport = SdTransport::sdmmc_1bit;
    p.sd_clock = 41; p.sd_cmd = 39; p.sd_d0 = 40;
    p.pins.push_back({{9},"lcd_select","lcd","",true});
    p.pins.push_back({{10},"lcd_clock","lcd","lcd_qspi",true});
    for (int gpio : p.lcd_data) p.pins.push_back({{gpio}, "lcd_data", "lcd", "lcd_qspi", true});
    p.pins.push_back({{p.backlight},"backlight","lcd","",true});
    p.pins.push_back({{17},"touch_sda","touch","touch_i2c",true});
    p.pins.push_back({{18},"touch_scl","touch","touch_i2c",true});
    p.pins.push_back({{47},"system_sda","board","system_i2c",true});
    p.pins.push_back({{48},"system_scl","board","system_i2c",true});
    p.pins.push_back({{41},"sd_clock","sd","sdmmc",true});
    p.pins.push_back({{39},"sd_cmd","sd","sdmmc",true});
    p.pins.push_back({{40},"sd_d0","sd","sdmmc",true});
    p.pins.push_back({{0},"boot_strap_button","board","",false});
    p.pins.push_back({{16},"battery_key","board","",false});
    p.pins.push_back({{19},"usb_dn","debug","usb",true});
    p.pins.push_back({{20},"usb_dp","debug","usb",true});
    for(int pin=26;pin<=37;++pin)p.pins.push_back({{pin},"flash_psram_reserved","memory","",false});
    p.complete = true;
#elif CONFIG_SC_BOARD_WS_241_AMOLED
    // Pins from the vendor ESP-IDF demo 09_LVGL_Test / 10_FactoryProgram (Waveshare ESP32-S3-Touch-AMOLED-2.41 demo package)
    // and the schematic: QSPI panel on GPIO9..14, panel RST GPIO21, touch RST GPIO3 (INT is on TCA9554 EXIO2, not read),
    // touch and system devices share I2C GPIO47/48, SD over SPI on GPIO2/4/5/6. Landscape 600x450 (MADCTL 0x30).
    p.id = "waveshare-241-amoled";
    p.pixels_per_mm = 12.25;
    p.revision = "Waveshare ESP32-S3-Touch-AMOLED-2.41 bring-up; RM690B0 panel, FT6336 touch";
    p.evidence = "https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.41 (demo 09_LVGL_Test, 10_FactoryProgram, schematic)";
    p.flash_bytes = 16 * 1024 * 1024; p.psram_bytes = 8 * 1024 * 1024;
    p.width = 600; p.height = 450; p.round_panel = false;
    p.panel = PanelKind::rm690b0; p.touch_kind = TouchKind::ft6336;
    p.touch = Presence::present; p.sd = Presence::present; p.audio = Presence::absent; // SD socket is wired (SPI); mount failure without a card is handled by storage.
    p.controls = ControlScheme::none; // Only BOOT (GPIO0) is a free key; touch is the pointer.
    p.navigation_button = 0;
    p.lcd_clock = 10; p.lcd_cs = 9; p.lcd_data = {{11,12,13,14}}; p.backlight = -1; p.brightness_dcs = true;
    p.lcd_reset = {21, PinDomain::gpio, false};
    p.touch_sda = 47; p.touch_scl = 48; p.touch_address = 0x38; p.touch_irq = -1;
    p.touch_reset = {3, PinDomain::gpio, false};
    p.system_sda = 47; p.system_scl = 48; // TCA9554 (0x20), QMI8658, PCF85063 and the FT6336 share this bus.
    // Revision 2 boards ("Rev2.0" silkscreen) move panel RST from GPIO21 to TCA9554 EXIO0 (docs.waveshare.com table:
    // V1 GPIO21, V2 EXIO0). The purchased revision is not confirmed, so both lines are pulsed; EXIO1 (V1 PWR_EN, V2
    // touch reset) is never driven.
    p.lcd_reset_alt = {0, PinDomain::expander, false}; p.expander_address = 0x20;
    p.sd_cs = {2, PinDomain::gpio, false}; p.sd_clock = 4; p.sd_mosi = 5; p.sd_miso = 6;
    p.pins.push_back({{9},"lcd_select","lcd","",true});
    p.pins.push_back({{10},"lcd_clock","lcd","lcd_qspi",true});
    for (int gpio : p.lcd_data) p.pins.push_back({{gpio}, "lcd_data", "lcd", "lcd_qspi", true});
    p.pins.push_back({{21},"lcd_reset","lcd","",true});
    p.pins.push_back({{3},"touch_reset","touch","",true});
    p.pins.push_back({{47},"touch_sda","touch","shared_i2c",true});
    p.pins.push_back({{48},"touch_scl","touch","shared_i2c",true});
    p.pins.push_back({{2},"sd_select","sd","",true});
    p.pins.push_back({{4},"sd_clock","sd","sd_spi",true});
    p.pins.push_back({{5},"sd_mosi","sd","sd_spi",true});
    p.pins.push_back({{6},"sd_miso","sd","sd_spi",false});
    p.pins.push_back({{0},"boot_strap_button","board","",false});
    p.pins.push_back({{19},"usb_dn","debug","usb",true});
    p.pins.push_back({{20},"usb_dp","debug","usb",true});
    for(int pin=26;pin<=37;++pin)p.pins.push_back({{pin},"flash_psram_reserved","memory","",false});
    p.complete = true;
#elif CONFIG_SC_BOARD_EMULATED
    // Emulation only. Mirrors the shipped panel's 360x360 geometry and memory sizes so layout and heap pressure are
    // comparable; every peripheral is absent. Buttons arrive through the debug console, not GPIO.
    p.id = "qemu-virtual-360";
#if CONFIG_SC_EMULATED_SHORT_RECTANGLE
    p.id = "qemu-virtual-640x172";
    p.width = 640;
    p.height = 172;
    p.round_panel = false;
#endif
    p.revision = "QEMU ESP32-S3 virtual board";
    p.evidence = "emulation: no hardware";
    p.flash_bytes = 16 * 1024 * 1024; p.psram_bytes = 8 * 1024 * 1024;
    p.touch = Presence::absent;
    p.audio = Presence::present; // virtual PCM sink, see audio/audio.cpp
    p.sd = Presence::present;  // host-served directory over UART2, see storage/emulated_sd.cpp
    p.controls = ControlScheme::two_button;
    p.emulated = true;
    p.complete = true;
#elif CONFIG_SC_BOARD_WS_185B
    p.id = "waveshare-touch-185b";
    p.pixels_per_mm = 7.66;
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
