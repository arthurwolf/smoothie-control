#include "sc_platform/board.hpp"
#include <esp_flash.h>
#include <esp_psram.h>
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
    uint32_t flash = 0;
    s = idf_status(esp_flash_get_size(nullptr, &flash), "flash size");
    if (!s.ok())
        return s;
    if (flash < profile_.flash_bytes || esp_psram_get_size() < profile_.psram_bytes)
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
    dev.device_address = profile_.expander_address;
    dev.scl_speed_hz = 400000;
    s = idf_status(i2c_master_bus_add_device(system_bus_, &dev, &expander_), "expander attach");
    if (!s.ok())
        return s;
    s = create_i2c(1, profile_.touch_sda, profile_.touch_scl, &touch_bus_);
    if (!s.ok())
        return s;
    s = configure_output(profile_.lcd_reset, true);
    if (!s.ok())
        return s;
    s = configure_output(profile_.touch_reset, true);
    if (!s.ok())
        return s;
    s = configure_output(profile_.sd_cs, false);
    if (!s.ok())
        return s;
    vTaskDelay(pdMS_TO_TICKS(20));
    s = set_pin(profile_.lcd_reset, false);
    if (!s.ok())
        return s;
    s = set_pin(profile_.touch_reset, false);
    if (!s.ok())
        return s;
    vTaskDelay(pdMS_TO_TICKS(120));
    spi_bus_config_t lcd{};
    lcd.sclk_io_num = profile_.lcd_clock;
    lcd.data0_io_num = profile_.lcd_data[0];
    lcd.data1_io_num = profile_.lcd_data[1];
    lcd.data2_io_num = profile_.lcd_data[2];
    lcd.data3_io_num = profile_.lcd_data[3];
    lcd.data4_io_num = lcd.data5_io_num = lcd.data6_io_num = lcd.data7_io_num = -1;
    lcd.max_transfer_sz = 360 * 60 * 2;
    lcd.flags = SPICOMMON_BUSFLAG_MASTER | SPICOMMON_BUSFLAG_QUAD;
    s = idf_status(spi_bus_initialize(SPI2_HOST, &lcd, SPI_DMA_CH_AUTO), "lcd bus");
    if (!s.ok())
        return s;
    lcd_spi_owned_ = true;
    spi_bus_config_t sd{};
    sd.sclk_io_num = profile_.sd_clock;
    sd.mosi_io_num = profile_.sd_mosi;
    sd.data4_io_num = sd.data5_io_num = sd.data6_io_num = sd.data7_io_num = -1;
    sd.miso_io_num = profile_.sd_miso;
    sd.quadwp_io_num = -1;
    sd.quadhd_io_num = -1;
    sd.max_transfer_sz = CONFIG_SC_SD_MAX_TRANSFER_BYTES;
    s = idf_status(spi_bus_initialize(SPI3_HOST, &sd, SPI_DMA_CH_AUTO), "sd bus");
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
Status Board::backlight(bool enabled) {
    if (profile_.emulated)
        return {};
    auto status = configure_output({profile_.backlight}, enabled);
    if (status.ok())
        backlight_owned_ = true;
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
        auto s = idf_status(spi_bus_free(SPI3_HOST), "SD bus release");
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
    if (expander_) {
        auto s = idf_status(i2c_master_bus_rm_device(expander_), "expander release");
        if (!s.ok())
            return s;
        expander_ = nullptr;
    }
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
