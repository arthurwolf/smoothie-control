/* Preserve the pinned ESP-IDF 5.5.2 startup, validation and rollback code.
 * Interpose only its selection call; no copied vendor startup can drift. */
#include "sdkconfig.h"
#include "bootloader_utility.h"
#include "bootloader_common.h"
#include "esp_rom_sys.h"
#include "sc_recovery_policy.h"

#if !CONFIG_SC_BOARD_EMULATED && CONFIG_BOOTLOADER_CUSTOM_RESERVE_RTC /* boards without native USB drop the RTC ticket and the rescue selector */
#if CONFIG_BOOTLOADER_SKIP_VALIDATE_IN_DEEP_SLEEP
#error "Deep-sleep fast boot bypasses the independent rescue selector"
#endif
static int sc_recovery_select_partition(const bootloader_state_t *bs);
#define bootloader_utility_get_selected_boot_partition sc_recovery_select_partition
#endif
#include SC_IDF_BOOTLOADER_START
#if !CONFIG_SC_BOARD_EMULATED && CONFIG_BOOTLOADER_CUSTOM_RESERVE_RTC /* boards without native USB drop the RTC ticket and the rescue selector */
#undef bootloader_utility_get_selected_boot_partition

static int sc_recovery_select_partition(const bootloader_state_t *bs) {
    _Static_assert(CONFIG_BOOTLOADER_CUSTOM_RESERVE_RTC_SIZE >= sizeof(sc_recovery_ticket), "RTC recovery reservation");
    sc_recovery_ticket *ticket = (sc_recovery_ticket *)bootloader_common_get_rtc_retain_mem()->custom;
    const bool launch = sc_recovery_take_launch(ticket,
        esp_rom_get_reset_reason(0) == RESET_REASON_CPU0_SW);
    if (!launch) {
        ESP_LOGI("sc_rescue", "Booting independent USB rescue");
        return bs->factory.offset ? FACTORY_INDEX : INVALID_INDEX;
    }
    /* Deliberately do not process otadata during a rescue boot. Otherwise the
     * rescue detour would abort a pending application before its first trial. */
    const int selected = bootloader_utility_get_selected_boot_partition(bs);
    ESP_LOGI("sc_rescue", "Consumed launch ticket; OTA selection %d", selected);
    return selected;
}
#endif
