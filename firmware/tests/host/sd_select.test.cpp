#include "sc_platform/sd_select.hpp"
#include <cassert>
#include <string>
#include <vector>

using namespace smoothie_control::platform;
static std::vector<std::string> events;
static bool fail_release=false;
static bool selected=false;
static esp_err_t command_result=ESP_OK;

esp_err_t spi_bus_add_device(int,const spi_device_interface_config_t*,spi_device_handle_t* out) {
    *out=reinterpret_cast<void*>(1);
    return ESP_OK;
}
esp_err_t spi_bus_remove_device(spi_device_handle_t) { return ESP_OK; }
esp_err_t spi_device_polling_transmit(spi_device_handle_t,spi_transaction_t* transaction) {
    events.push_back("clocks:"+std::to_string(transaction->length));
    return ESP_OK;
}
esp_err_t sdspi_host_do_transaction(int,sdmmc_command_t*) {
    events.push_back("command");
    return command_result;
}
namespace smoothie_control::platform {
Status Board::shutdown() { return {}; }
Status Board::set_pin(Pin,bool asserted) {
    events.push_back(asserted ? "select" : "release");
    if (!asserted && selected && fail_release) return {"io_error","release failed"};
    selected=asserted;
    return {};
}
}

int main() {
    BoardProfile profile; profile.sd_cs={2,PinDomain::expander,false};
    Board board(profile);
    SdSelect select(board);
    assert(select.initialize().ok());
    events.clear();
    sdmmc_command_t command{};
    assert(SdSelect::transaction(0,&command)==ESP_OK);
    assert((events==std::vector<std::string>{"release","clocks:80","select","command","release","clocks:8"}));

    events.clear(); command.opcode=17; fail_release=true;
    assert(SdSelect::transaction(0,&command)==ESP_FAIL);
    // A failed I2C deassertion leaves the physical select state uncertain:
    // no additional clock edges may be issued under that uncertainty.
    assert((events==std::vector<std::string>{"release","select","command","release"}));
    fail_release=false;
    assert(board.set_pin(profile.sd_cs,false).ok());

    events.clear(); command_result=ESP_ERR_TIMEOUT;
    assert(SdSelect::transaction(0,&command)==ESP_ERR_TIMEOUT);
    assert((events==std::vector<std::string>{"release","select","command","release","clocks:8"}));
    assert(select.shutdown().ok());
}
