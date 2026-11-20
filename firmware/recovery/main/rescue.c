#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include "sdkconfig.h"
#include "sc_recovery_policy.h"
#include "bootloader_common.h"
#include "driver/usb_serial_jtag.h"
#include "esp_private/usb_phy.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "mbedtls/sha256.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "hal/wdt_hal.h"

static nvs_handle_t settings;
static bool settings_ready, held, uploading;
static uint32_t attempts, expected, received;
static int64_t last_data;
static esp_ota_handle_t upload;
static const esp_partition_t *destination;
static mbedtls_sha256_context hash;
static unsigned char expected_hash[32];

static void reply(const char *text) {
    usb_serial_jtag_write_bytes(text, strlen(text), pdMS_TO_TICKS(100));
    usb_serial_jtag_write_bytes("\n", 1, pdMS_TO_TICKS(100));
}
static void error(const char *reason) {
    char text[160];
    snprintf(text, sizeof(text), "{\"ok\":false,\"error\":\"%s\"}", reason);
    reply(text);
}
static bool save(const char *key, uint32_t value) {
    return settings_ready && nvs_set_u32(settings, key, value) == ESP_OK && nvs_commit(settings) == ESP_OK;
}
static bool hold(void) {
    held = true;
    return save("hold", 1);
}
static const esp_partition_t *selected_app(void) {
    const esp_partition_t *partition = esp_ota_get_boot_partition();
    if (partition && partition->subtype >= ESP_PARTITION_SUBTYPE_APP_OTA_0 &&
        partition->subtype <= ESP_PARTITION_SUBTYPE_APP_OTA_15) return partition;
    return NULL;
}
static void status(void) {
    char text[384];
    const esp_partition_t *app = selected_app();
    snprintf(text, sizeof(text),
        "{\"ok\":true,\"protocol\":\"sc-rescue-1\",\"held\":%s,\"attempts\":%"PRIu32
        ",\"settings_ready\":%s,\"boot\":\"%s\",\"uploading\":%s,\"received\":%"PRIu32"}",
        held ? "true" : "false", attempts, settings_ready ? "true" : "false",
        app ? app->label : "none", uploading ? "true" : "false", received);
    reply(text);
}
static int hex_digit(char c) {
    if (c >= '0' && c <= '9') return c-'0';
    if (c >= 'a' && c <= 'f') return c-'a'+10;
    return -1;
}
static bool unhex(const char *text, unsigned char *bytes, size_t size) {
    if (strlen(text) != size*2) return false;
    for (size_t i=0; i<size; ++i) {
        int high=hex_digit(text[i*2]), low=hex_digit(text[i*2+1]);
        if (high<0 || low<0) return false;
        bytes[i]=(unsigned char)((high<<4)|low);
    }
    return true;
}
static bool decimal(const char *text, uint32_t *value) {
    if (!*text) return false;
    uint64_t result=0;
    for (; *text; ++text) {
        if (*text<'0' || *text>'9') return false;
        result=result*10+(unsigned)(*text-'0');
        if (result>UINT32_MAX) return false;
    }
    *value=(uint32_t)result;
    return true;
}
static void abort_upload(void) {
    if (uploading) { esp_ota_abort(upload); mbedtls_sha256_free(&hash); }
    uploading=false;
}
static void launch(bool supervised) {
    if (!settings_ready || uploading || !selected_app()) { error("boot_unavailable"); return; }
    uint32_t next_attempt;
    if (!sc_recovery_next_attempt(attempts, &next_attempt)) { error("settings_invalid"); return; }
    if (!save("attempts", next_attempt) || !save("lease", supervised) || !save("hold", supervised)) { error("settings_write_failed"); return; }
    reply("{\"ok\":true,\"launching\":true}");
    usb_serial_jtag_wait_tx_done(pdMS_TO_TICKS(300));
    sc_recovery_arm((sc_recovery_ticket *)bootloader_common_get_rtc_retain_mem()->custom);
    esp_restart();
}
static void command(char *line) {
    char *saveptr=NULL;
    char *prefix=strtok_r(line, " ", &saveptr), *op=strtok_r(NULL, " ", &saveptr);
    if (!prefix || strcmp(prefix,"SC_RESCUE") || !op) { error("command_invalid"); return; }
    if (!strcmp(op,"status")) { status(); return; }
    if (!strcmp(op,"hold")) { if (!hold()) error("settings_write_failed"); else status(); return; }
    if (!strcmp(op,"abort")) { abort_upload(); status(); return; }
    if (!strcmp(op,"boot")) {
        char *mode=strtok_r(NULL," ",&saveptr);
        if ((mode && strcmp(mode,"supervised")) || strtok_r(NULL," ",&saveptr)) { error("boot_invalid"); return; }
        launch(mode!=NULL); return;
    }
    if (!strcmp(op,"begin")) {
        char *size=strtok_r(NULL," ",&saveptr), *digest=strtok_r(NULL," ",&saveptr);
        uint32_t count=0;
        if (uploading || !size || !digest || strtok_r(NULL," ",&saveptr) || !decimal(size,&count) ||
            count<32 || !unhex(digest,expected_hash,32)) { error("begin_invalid"); return; }
        const esp_partition_t *active=selected_app();
        const esp_partition_subtype_t subtype=active && active->subtype==ESP_PARTITION_SUBTYPE_APP_OTA_0
            ? ESP_PARTITION_SUBTYPE_APP_OTA_1 : ESP_PARTITION_SUBTYPE_APP_OTA_0;
        destination=esp_partition_find_first(ESP_PARTITION_TYPE_APP,subtype,NULL);
        /* No host-supplied address or partition name ever reaches flash I/O. */
        if (!destination || destination==active || count>destination->size ||
            destination->address!=(subtype==ESP_PARTITION_SUBTYPE_APP_OTA_0 ? 0x20000 : 0x620000) ||
            destination->address+destination->size>0xb20000) { error("slot_bounds"); return; }
        if (!hold()) { error("settings_write_failed"); return; }
        if (esp_ota_begin(destination,count,&upload)!=ESP_OK) { error("ota_begin_failed"); return; }
        mbedtls_sha256_init(&hash);
        if (mbedtls_sha256_starts(&hash,0)!=0) { esp_ota_abort(upload); mbedtls_sha256_free(&hash); error("hash_start_failed"); return; }
        expected=count; received=0; uploading=true; last_data=esp_timer_get_time(); status(); return;
    }
    if (!strcmp(op,"data")) {
        char *offset=strtok_r(NULL," ",&saveptr), *text=strtok_r(NULL," ",&saveptr);
        uint32_t position=0;
        unsigned char bytes[192];
        size_t count=text ? strlen(text)/2 : 0;
        if (!uploading || !offset || !text || strtok_r(NULL," ",&saveptr) || !decimal(offset,&position) ||
            position!=received || !count || count>sizeof(bytes) || count>expected-received || !unhex(text,bytes,count)) {
            error("data_invalid"); return;
        }
        if (esp_ota_write(upload,bytes,count)!=ESP_OK || mbedtls_sha256_update(&hash,bytes,count)!=0) {
            abort_upload(); error("ota_write_failed"); return;
        }
        received+=(uint32_t)count; last_data=esp_timer_get_time(); status(); return;
    }
    if (!strcmp(op,"finish")) {
        if (!uploading || received!=expected) { error("upload_incomplete"); return; }
        unsigned char digest[32];
        int result=mbedtls_sha256_finish(&hash,digest);
        if (result || memcmp(digest,expected_hash,32)) { abort_upload(); error("hash_mismatch"); return; }
        mbedtls_sha256_free(&hash);
        /* esp_ota_end checks ESP image/chip/checksum/appended digest and consumes
         * the handle even on failure. Selection changes only after validation. */
        uploading=false;
        if (esp_ota_end(upload)!=ESP_OK) { error("image_invalid"); return; }
        if (esp_ota_set_boot_partition(destination)!=ESP_OK) { error("selection_failed"); return; }
        if (!save("attempts",0)) { error("settings_write_failed"); return; }
        attempts=0;
        status(); return;
    }
    error("command_unknown");
}
void app_main(void) {
    esp_task_wdt_config_t watchdog={.timeout_ms=30000,.idle_core_mask=0,.trigger_panic=true};
    if (esp_task_wdt_status(NULL)==ESP_ERR_INVALID_STATE) ESP_ERROR_CHECK(esp_task_wdt_init(&watchdog));
    else ESP_ERROR_CHECK(esp_task_wdt_reconfigure(&watchdog));
    ESP_ERROR_CHECK(esp_task_wdt_add(NULL));
    wdt_hal_context_t rtc_watchdog=RWDT_HAL_CONTEXT_DEFAULT();
    wdt_hal_write_protect_disable(&rtc_watchdog);
    wdt_hal_disable(&rtc_watchdog);
    wdt_hal_write_protect_enable(&rtc_watchdog);
    usb_phy_handle_t phy=NULL;
    usb_phy_config_t config={.controller=USB_PHY_CTRL_SERIAL_JTAG,.target=USB_PHY_TARGET_INT};
    ESP_ERROR_CHECK(usb_new_phy(&config,&phy));
    usb_serial_jtag_driver_config_t serial={.tx_buffer_size=2048,.rx_buffer_size=2048};
    ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&serial));
    // Recovery records occupy previously unused flash, independently of the
    // application's NVS. Only our private disposable records may be repaired.
    esp_err_t state=nvs_flash_init_partition("rescue_state");
    bool repaired=false;
    if (state==ESP_ERR_NVS_NO_FREE_PAGES || state==ESP_ERR_NVS_NEW_VERSION_FOUND) {
        repaired=true;
        if (nvs_flash_erase_partition("rescue_state")==ESP_OK)
            state=nvs_flash_init_partition("rescue_state");
    }
    settings_ready=state==ESP_OK && nvs_open_from_partition("rescue_state","sc_rescue",NVS_READWRITE,&settings)==ESP_OK;
    uint32_t hold_value=0;
    if (settings_ready) { nvs_get_u32(settings,"hold",&hold_value); nvs_get_u32(settings,"attempts",&attempts); }
    held=!settings_ready || repaired || hold_value || attempts>=3;
    if (repaired && settings_ready) save("hold",1);
    status();
    int64_t started=esp_timer_get_time();
    char line[512]; size_t used=0; bool discard=false;
    for (;;) {
        esp_task_wdt_reset();
        unsigned char byte;
        if (usb_serial_jtag_read_bytes(&byte,1,pdMS_TO_TICKS(10))==1) {
            if (byte=='\n') {
                if (!discard) { line[used]=0; command(line); }
                else error("line_too_long");
                used=0; discard=false;
            } else if (byte!='\r') {
                if (used<sizeof(line)-1 && !discard) line[used++]=(char)byte;
                else discard=true;
            }
        }
        if (uploading && esp_timer_get_time()-last_data>15000000) { abort_upload(); error("upload_timeout"); }
        if (!held && !uploading && esp_timer_get_time()-started>=10000000) {
            if (sc_recovery_may_launch(attempts,held,selected_app()!=NULL)) launch(false);
            else { held=true; status(); }
        }
    }
}
