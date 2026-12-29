#include "sc_platform/board.hpp"
#include <esp_timer.h>
#include <esp_log.h>
#include <esp_flash.h>
#include <soc/soc_caps.h>
#if SOC_SPIRAM_SUPPORTED
#include <esp_psram.h>
#endif
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <sdkconfig.h>
namespace smoothie_control::platform {
static Status create_i2c(int port, int sda, int scl, i2c_master_bus_handle_t *bus) {
    i2c_master_bus_config_t c{};
    c.i2c_port = port;
    c.sda_io_num = gpio_num_t(sda);
    c.scl_io_num = gpio_num_t(scl);
    c.clk_source = I2C_CLK_SRC_DEFAULT;
    c.glitch_ignore_cnt = 7;
    c.flags.enable_internal_pullup = true;
    return idf_status(i2c_new_master_bus(&c, bus), "i2c_new_master_bus");
}
Status Board::initialize(bool confirmed) {
    auto s = validate_profile(profile_, confirmed);
    if (!s.ok())
        return s;
    if (profile_.id == "waveshare-original-touch-185") {
        // Manufacturer demo drives GPIO7 (battery power control) high at start; left unclaimed the latch can open and the
        // board powers off. Write the level before enabling the output so the pin never glitches low.
        gpio_set_level(GPIO_NUM_7, 1);
        gpio_config_t latch{};
        latch.pin_bit_mask = 1ULL << 7;
        latch.mode = GPIO_MODE_OUTPUT;
        s = idf_status(gpio_config(&latch), "power hold GPIO7");
        if (!s.ok())
            return s;
        gpio_set_level(GPIO_NUM_7, 1);
    }
    // After the RST button the panel is lit and scanning garbage while this pin floats during the ~0.8 s bootloader
    // load. Drive the backlight dark as the very first action of the application, before any other setup step.
    if (profile_.panel == PanelKind::axs15231b && profile_.backlight >= 0 && !profile_.emulated) {
        gpio_set_level(gpio_num_t(profile_.backlight), 0);
        gpio_config_t dark{};
        dark.pin_bit_mask = 1ULL << profile_.backlight;
        dark.mode = GPIO_MODE_OUTPUT;
        gpio_config(&dark);
        gpio_set_level(gpio_num_t(profile_.backlight), 0);
        backlight_owned_ = true;
    }
    uint32_t flash = 0;
    s = idf_status(esp_flash_get_size(nullptr, &flash), "flash size");
    if (!s.ok())
        return s;
#if SOC_SPIRAM_SUPPORTED
    const size_t psram = esp_psram_get_size();
#else
    const size_t psram = 0;
#endif
    if (flash < profile_.flash_bytes || psram < profile_.psram_bytes)
        return Status::failure("resource_mismatch", "Flash or PSRAM below selected profile capacity");
    if (profile_.emulated) {
        ready_ = true; // No bus exists to bring up; display, storage and inputs are virtual.
        return {};
    }
    s = create_i2c(0, profile_.system_sda, profile_.system_scl, &system_bus_);
    if (!s.ok())
        return s;
    i2c_device_config_t dev{};
    dev.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dev.scl_speed_hz = 400000;
    if (profile_.expander_address >= 0) {
        dev.device_address = profile_.expander_address;
        s = idf_status(i2c_master_bus_add_device(system_bus_, &dev, &expander_), "expander attach");
        if (!s.ok())
            return s;
    }
    if (profile_.touch_sda == profile_.system_sda && profile_.touch_scl == profile_.system_scl)
        touch_bus_ = system_bus_; // One physical bus; shutdown() deletes it once.
    else {
        s = create_i2c(1, profile_.touch_sda, profile_.touch_scl, &touch_bus_);
        if (!s.ok())
            return s;
    }
    if (profile_.pmic_address >= 0) {
        dev.device_address = profile_.pmic_address;
        s = idf_status(i2c_master_bus_add_device(system_bus_, &dev, &pmic_), "pmic attach");
        if (!s.ok())
            return s;
        s = pmic_start_rails(); // Rails must be up before the display is addressed.
        if (!s.ok())
            return s;
    }
    if (profile_.stc_address >= 0) {
        // CrowPanel: the STC8H1K28 owns backlight and touch reset, the RGB panel has no SPI bus and no reset pin.
        dev.device_address = profile_.stc_address;
        s = idf_status(i2c_master_bus_add_device(system_bus_, &dev, &stc_), "board controller attach");
        if (!s.ok())
            return s;
        s = stc_command(245); // Backlight off while the panel is brought up.
        if (!s.ok())
            return s;
        // Vendor touch recovery: command 250, INT low for 120 ms, then INT back to input (never driven high).
        s = stc_command(250);
        if (!s.ok())
            return s;
        gpio_config_t irq{};
        irq.pin_bit_mask = 1ULL << profile_.touch_irq;
        irq.mode = GPIO_MODE_OUTPUT;
        s = idf_status(gpio_config(&irq), "touch interrupt pulse");
        if (!s.ok())
            return s;
        gpio_set_level(gpio_num_t(profile_.touch_irq), 0);
        vTaskDelay(pdMS_TO_TICKS(120));
        irq.mode = GPIO_MODE_INPUT;
        s = idf_status(gpio_config(&irq), "touch interrupt release");
        if (!s.ok())
            return s;
        vTaskDelay(pdMS_TO_TICKS(100));
        if (profile_.sd_clock >= 0) {
            spi_bus_config_t sd{};
            sd.sclk_io_num = profile_.sd_clock;
            sd.mosi_io_num = profile_.sd_mosi;
            sd.miso_io_num = profile_.sd_miso;
            sd.data2_io_num = sd.data3_io_num = sd.data4_io_num = sd.data5_io_num = sd.data6_io_num = sd.data7_io_num = -1;
            sd.max_transfer_sz = CONFIG_SC_SD_MAX_TRANSFER_BYTES;
            s = idf_status(spi_bus_initialize(kSdSpiHost, &sd, SPI_DMA_CH_AUTO), "sd bus");
            if (!s.ok())
                return s;
            sd_spi_owned_ = true;
        }
        ready_ = true;
        return {};
    }
    if (profile_.lcd_reset.number >= 0) {
        s = configure_output(profile_.lcd_reset, true);
        if (!s.ok())
            return s;
    }
    // The TCA9554 has no reset pin, so its output latch survives the RST button. Read the real state instead of
    // assuming power-on defaults, so pulsing EXIO5 never changes another line (EXIO6 is the system enable).
    if (profile_.lcd_reset_alt.number >= 0 && expander_) {
        uint8_t reg = 1, value = 0;
        auto read = i2c_master_transmit_receive(expander_, &reg, 1, &value, 1, 50);
        uint8_t direction = 0xff;
        reg = 3;
        if (read == ESP_OK)
            read = i2c_master_transmit_receive(expander_, &reg, 1, &direction, 1, 50);
        if (read == ESP_OK) {
            output_ = value;
            direction_ = direction;
            ESP_LOGI("sc_board", "TCA9554 output=%02x direction=%02x before panel reset", value, direction);
            if (profile_.backlight_enable.number >= 0) {
                s = configure_output(profile_.backlight_enable, false);
                if (!s.ok()) return s;
            }
            s = configure_output(profile_.lcd_reset_alt, profile_.lcd_reset.number >= 0);
            if (!s.ok() && profile_.lcd_reset.number < 0) return s;
            alt_reset_ready_ = s.ok();
        } else {
            if (profile_.lcd_reset.number < 0) return idf_status(read, "panel reset expander");
            ESP_LOGW("sc_board", "TCA9554 not answering (%s); panel reset uses GPIO only", esp_err_to_name(read));
        }
    }
    if (profile_.touch_reset.number >= 0) {
        s = configure_output(profile_.touch_reset, true);
        if (!s.ok())
            return s;
    }
    if (profile_.sd_cs.number >= 0) {
        s = configure_output(profile_.sd_cs, false);
        if (!s.ok())
            return s;
    }
    vTaskDelay(pdMS_TO_TICKS(30)); // Reset held low well above the panel's 10 ms minimum.
    if (profile_.lcd_reset.number >= 0) {
        s = set_pin(profile_.lcd_reset, false);
        if (!s.ok())
            return s;
    }
    if (alt_reset_ready_ && profile_.lcd_reset.number >= 0) {
        s = set_pin(profile_.lcd_reset_alt, false);
        if (!s.ok())
            return s;
    }
    if (profile_.touch_reset.number >= 0) {
        s = set_pin(profile_.touch_reset, false);
        if (!s.ok())
            return s;
    }
    vTaskDelay(pdMS_TO_TICKS(150));
    spi_bus_config_t lcd{};
    lcd.sclk_io_num = profile_.lcd_clock;
    lcd.data0_io_num = profile_.lcd_data[0];
    lcd.data1_io_num = profile_.lcd_data[1];
    lcd.data2_io_num = profile_.lcd_data[2];
    lcd.data3_io_num = profile_.lcd_data[3];
    lcd.data4_io_num = lcd.data5_io_num = lcd.data6_io_num = lcd.data7_io_num = -1;
    lcd.max_transfer_sz = profile_.width * 60 * 2;
    lcd.flags = SPICOMMON_BUSFLAG_MASTER | SPICOMMON_BUSFLAG_QUAD;
    s = idf_status(spi_bus_initialize(SPI2_HOST, &lcd, SPI_DMA_CH_AUTO), "lcd bus");
    if (!s.ok())
        return s;
    lcd_spi_owned_ = true;
    if (profile_.sd_clock < 0 || profile_.sd_transport != SdTransport::spi) { // SDMMC owns its own bus during mount.
        s = backlight(false);
        ready_ = s.ok();
        return s;
    }
    spi_bus_config_t sd{};
    sd.sclk_io_num = profile_.sd_clock;
    sd.mosi_io_num = profile_.sd_mosi;
    sd.data4_io_num = sd.data5_io_num = sd.data6_io_num = sd.data7_io_num = -1;
    sd.miso_io_num = profile_.sd_miso;
    sd.quadwp_io_num = -1;
    sd.quadhd_io_num = -1;
    sd.max_transfer_sz = CONFIG_SC_SD_MAX_TRANSFER_BYTES;
    s = idf_status(spi_bus_initialize(kSdSpiHost, &sd, SPI_DMA_CH_AUTO), "sd bus");
    if (!s.ok())
        return s;
    sd_spi_owned_ = true;
    s = backlight(false);
    ready_ = s.ok();
    return s;
}
Status Board::configure_output(Pin pin, bool asserted) {
    if (pin.domain == PinDomain::gpio) {
        gpio_config_t c{};
        c.pin_bit_mask = 1ULL << pin.number;
        c.mode = GPIO_MODE_OUTPUT;
        auto s = idf_status(gpio_config(&c), "configure GPIO");
        if (!s.ok())
            return s;
        if (pin.number == profile_.backlight)
            backlight_owned_ = true;
        return set_pin(pin, asserted);
    }
    std::lock_guard<std::mutex> lock(expander_mutex_);
    if (!expander_ || pin.number < 0 || pin.number > 7)
        return Status::failure("expander_unavailable", "TCA9554 output");
    const bool high = asserted == pin.active_high;
    const uint8_t next_output = high ? uint8_t(output_ | (1U << pin.number)) : uint8_t(output_ & ~(1U << pin.number));
    uint8_t bytes[2] = {1, next_output};
    auto s = idf_status(i2c_master_transmit(expander_, bytes, 2, 50), "expander latch");
    if (!s.ok())
        return s;
    output_ = next_output;
    const uint8_t next_direction = direction_ & ~(1U << pin.number);
    bytes[0] = 3;
    bytes[1] = next_direction;
    s = idf_status(i2c_master_transmit(expander_, bytes, 2, 50), "expander direction");
    if (s.ok())
        direction_ = next_direction;
    return s;
}
Status Board::set_pin(Pin pin, bool asserted) {
    if (pin.domain == PinDomain::gpio)
        return idf_status(gpio_set_level(gpio_num_t(pin.number), asserted == pin.active_high), "GPIO level");
    std::lock_guard<std::mutex> lock(expander_mutex_);
    if (!expander_)
        return Status::failure("expander_unavailable", "TCA9554 write");
    uint8_t candidate =
        asserted == pin.active_high ? uint8_t(output_ | (1U << pin.number)) : uint8_t(output_ & ~(1U << pin.number));
    uint8_t bytes[2] = {1, candidate};
    auto s = idf_status(i2c_master_transmit(expander_, bytes, 2, 50), "expander write");
    if (s.ok())
        output_ = candidate;
    return s;
}
Status Board::pmic_read(uint8_t reg, uint8_t& value) {
    if (!pmic_)
        return Status::failure("pmic_unavailable", "AXP2101 read");
    return idf_status(i2c_master_transmit_receive(pmic_, &reg, 1, &value, 1, 50), "pmic read");
}
Status Board::pmic_write(uint8_t reg, uint8_t value) {
    if (!pmic_)
        return Status::failure("pmic_unavailable", "AXP2101 write");
    uint8_t bytes[2] = {reg, value};
    return idf_status(i2c_master_transmit(pmic_, bytes, 2, 50), "pmic write");
}
Status Board::pmic_set_bits(uint8_t reg, uint8_t mask, bool set) {
    if (!pmic_)
        return Status::failure("pmic_unavailable", "AXP2101 read");
    uint8_t value = 0;
    auto s = idf_status(i2c_master_transmit_receive(pmic_, &reg, 1, &value, 1, 50), "pmic read");
    return s.ok() ? pmic_write(reg, set ? (value | mask) : (value & ~mask)) : s;
}
// AXP2101 registers (vendor pmicpower library, rewritten): DC1 voltage 0x82 = (mV-1500)/100, enable 0x80 bit0;
// ALDO1..4 voltage 0x92..0x95 low 5 bits = (mV-500)/100, enable 0x90 bits 0..3. All set to 3300 mV.
Status Board::pmic_start_rails() {
    Status s;
    if (profile_.display_rail > 0) {
        // The panel has no reset pin: power-cycle its rail (ALDO<n>, enable bit n-1 of reg 0x90) so it always starts clean.
        s = pmic_set_bits(0x90, uint8_t(1u << (profile_.display_rail - 1)), false);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    auto write_if_different = [&](uint8_t reg, uint8_t wanted) {
        uint8_t value = 0;
        auto r = idf_status(i2c_master_transmit_receive(pmic_, &reg, 1, &value, 1, 50), "pmic read");
        if (r.ok() && (value & 0x1f) != wanted) {
            ESP_LOGW("sc_board", "AXP2101 reg %02x was %02x, setting %02x", reg, value, wanted);
            return pmic_write(reg, wanted);
        }
        return r;
    };
    if (s.ok())
        s = write_if_different(0x82, (3300 - 1500) / 100);
    for (uint8_t reg = 0x92; s.ok() && reg <= 0x95; ++reg)
        s = write_if_different(reg, (3300 - 500) / 100);
    if (s.ok())
        s = pmic_set_bits(0x90, 0x0f);
    vTaskDelay(pdMS_TO_TICKS(100));
    return s;
}
Status Board::stc_command(uint8_t command) {
    if (!stc_)
        return Status::failure("board_controller_missing", "STC8H1K28 not attached");
    return idf_status(i2c_master_transmit(stc_, &command, 1, 100), "board controller command");
}
Status Board::pulse_alt_lcd_reset() {
    if (!alt_reset_ready_)
        return {};
    const bool sole_reset = profile_.lcd_reset.number < 0;
    if (sole_reset) vTaskDelay(pdMS_TO_TICKS(30));
    auto s = set_pin(profile_.lcd_reset_alt, true);
    if (!s.ok())
        return s;
    vTaskDelay(pdMS_TO_TICKS(sole_reset ? 250 : 30));
    s = set_pin(profile_.lcd_reset_alt, false);
    vTaskDelay(pdMS_TO_TICKS(sole_reset ? 30 : 150));
    return s;
}
Status Board::backlight(bool enabled) {
    if (profile_.emulated)
        return {};
    if (stc_)
        return stc_command(enabled ? 0 : 245); // 0 brightest, 245 off (vendor guide, hardware version 1.2 and later).
    if (profile_.backlight < 0)
        return {}; // Brightness is a panel command (profile_.brightness_dcs), not a pin.
    auto status = configure_output({profile_.backlight}, enabled);
    if (status.ok() && profile_.backlight_enable.number >= 0)
        status = set_pin(profile_.backlight_enable, enabled);
    if (status.ok()) {
        backlight_owned_ = true;
        if (enabled)
            backlight_on_us_ = uint64_t(esp_timer_get_time());
    }
    return status;
}
Status Board::shutdown() {
    ready_ = false;
    if (backlight_owned_) {
        auto s = idf_status(gpio_set_level(gpio_num_t(profile_.backlight), 0), "backlight off");
        if (!s.ok())
            return s;
        s = idf_status(gpio_reset_pin(gpio_num_t(profile_.backlight)), "backlight release");
        if (!s.ok())
            return s;
        backlight_owned_ = false;
    }
    if (sd_spi_owned_) {
        auto s = idf_status(spi_bus_free(kSdSpiHost), "SD bus release");
        if (!s.ok())
            return s;
        sd_spi_owned_ = false;
    }
    if (lcd_spi_owned_) {
        auto s = idf_status(spi_bus_free(SPI2_HOST), "LCD bus release");
        if (!s.ok())
            return s;
        lcd_spi_owned_ = false;
    }
    if (stc_) {
        auto s = idf_status(i2c_master_bus_rm_device(stc_), "board controller release");
        if (!s.ok())
            return s;
        stc_ = nullptr;
    }
    if (pmic_) {
        auto s = idf_status(i2c_master_bus_rm_device(pmic_), "pmic release");
        if (!s.ok())
            return s;
        pmic_ = nullptr;
    }
    if (expander_) {
        auto s = idf_status(i2c_master_bus_rm_device(expander_), "expander release");
        if (!s.ok())
            return s;
        expander_ = nullptr;
    }
    if (touch_bus_ == system_bus_)
        touch_bus_ = nullptr;
    if (touch_bus_) {
        auto s = idf_status(i2c_del_master_bus(touch_bus_), "touch bus release");
        if (!s.ok())
            return s;
        touch_bus_ = nullptr;
    }
    if (system_bus_) {
        auto s = idf_status(i2c_del_master_bus(system_bus_), "system bus release");
        if (!s.ok())
            return s;
        system_bus_ = nullptr;
    }
    return {};
}
} // namespace smoothie_control::platform
