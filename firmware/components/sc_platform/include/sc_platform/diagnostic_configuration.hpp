#pragma once

// Keep diagnostic provisioning unavailable to ordinary or machine-enabled images.
#if defined(CONFIG_SC_DIAG_PROVISION_LOCAL_CONFIGURATION) && CONFIG_SC_DIAG_PROVISION_LOCAL_CONFIGURATION
#if !CONFIG_IDF_TARGET_ESP32S3 || !CONFIG_SC_PROFILE_CONFIRMED || CONFIG_SC_MACHINE_ENABLED || \
    CONFIG_SC_BOARD_EMULATED || CONFIG_SC_BOARD_WS_ORIGINAL_TOUCH || \
    !(CONFIG_SC_BOARD_WS_349_BAR || CONFIG_SC_BOARD_WS_241_AMOLED || CONFIG_SC_BOARD_CROWPANEL_ADVANCE_50) || \
    !(CONFIG_SC_DEBUG_USB || CONFIG_SC_DEBUG_UART)
#error "Diagnostic provisioning requires a confirmed supported nonoriginal S3 profile, debug, and disabled machine support"
#endif
#endif

#if defined(CONFIG_SC_DIAG_USB_SD_ONLY) && CONFIG_SC_DIAG_USB_SD_ONLY
#if !CONFIG_IDF_TARGET_ESP32S3 || !CONFIG_SC_PROFILE_CONFIRMED || CONFIG_SC_MACHINE_ENABLED || \
    !CONFIG_SC_USB_COMPOSITE || !CONFIG_SC_DEBUG_USB || CONFIG_SC_BOARD_EMULATED || \
    !(CONFIG_SC_BOARD_WS_ORIGINAL_TOUCH || CONFIG_SC_BOARD_WS_349_BAR || CONFIG_SC_BOARD_WS_241_AMOLED || CONFIG_SC_BOARD_CROWPANEL_ADVANCE_50)
#error "SD-only diagnostics require a confirmed physical S3 profile, composite debug, and disabled machine support"
#endif
#endif
